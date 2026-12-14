# Tier 1: the two-arm select fold's loop on the 9700X (#2932), 2026-11-29

Evidence for [buster14a/buster#2932](https://github.com/buster14a/buster/issues/2932), the one acceptance item its
pull requests left open: "the loop above runs with one operation on its accumulator's chain on the 9700X". By Claude
in David's directed session ([the session](https://claude.ai/code/session_01TiDLnvDGKBzdc1uPcmesd6)). It reuses
[#2922's record](../tier1-float-equality-select-2922-2026-11-17/README.md)'s harness and data.

## Revisions

| Role | Commit | What |
| --- | --- | --- |
| main | `7b0a94fe02c7f0683cf85b7393d3c68c4e2bb316` | after #3174 (the fold, `2ee221af7`) and #3628 (its end-to-end regression) |
| before | #2922's final tree, `f7bf49f9be6fff3397b919a9a3fc85cb6ea35323` | the loop as its record's `k_final.s` has it, before the fold |

Main's compiler is a vector Release build (`BUSTER_HOST_ARCH=vector ./build.sh --config Release`), made in a cloud
container and copied stripped to the 9700X (sha256 in `9700x/kernels/identities.txt`). The host that builds the
compiler doesn't change the code it emits for these kernels, whose target is the default one.

## The loop

`long k_equal(const double* p, int n, double t) { long c = 0; for (int i = 0; i < n; i++) { if (p[i] == t) c += 5; else c += 1; } return c; }`,
by `--tier1 --tier1-strict -c` (`9700x/kernels/k_main.s`):

```
movsd  (%rdi,%rcx,8),%xmm1
mov    $0x5,%edx
mov    $0x1,%r8d
ucomisd %xmm0,%xmm1
cmovne %r8,%rdx
cmovp  %r8,%rdx
add    %rdx,%rax        # the accumulator's chain: this add alone
add    $0x1,%ecx
cmp    %esi,%ecx
jl     ...
```

Before the fold it was `lea 0x5(%rax),%r8; add $0x1,%rax; ...; cmovne %r8,%rax`, with the `add` and the `cmov` both
on `c`'s chain.

## 1. Kernels (`scripts/measure.sh`, `9700x/kernels/`)

#2922's method with main's tree only: `kernels.c` and `bench.c` unchanged, compiled by main's `--tier1 --tier1-strict
-c` and by clang -O2 -fno-vectorize, every build's output checked equal first (`build.log`), 5 rounds, each one hold of
the lock, the builds' order rotated, each run after an untimed one, pinned to CPU 2 under `perf stat -e
cycles:u,instructions:u,branch-misses:u` (`results.tsv`, every status 0). Loops: 80 passes over 2^20 doubles (83.9 M
elements); the call kernels 50 M calls.

Medians in Mcycles, with the five rounds' range:

| kernel | main | clang -O2 | main / -O2 | instructions M, main / -O2 |
| --- | ---: | ---: | ---: | ---: |
| null (`x ^ y`, the driver loop) | 571.4 (568.9–571.8) | 570.5 (568.6–571.0) | 1.002 | 2016 / 2016 |
| `b = p[i] == t ? i : b` | 176.1 (176.0–176.1) | 176.0 (176.0–176.1) | 1.000 | 695 / 422 |
| **`if (p[i] == t) c += 5; else c += 1;`** | **140.5 (140.4–152.2)** | 113.2 (113.1–113.4) | 1.241 | 863 / 527 |
| `s += p[i] == t ? x : y` | 176.1 (176.1–176.1) | 112.6 (112.3–112.9) | 1.564 | 779 / 506 |
| `a < b ? x : y` | 578.2 (576.1–581.9) | 577.0 (575.8–577.9) | 1.002 | 2066 / 2066 |
| `a == b ? x : y` | 576.0 (574.7–576.8) | 574.7 (574.2–577.6) | 1.002 | 2066 / 2066 |
| `a != b ? x : y` | 578.3 (576.6–579.9) | 579.1 (578.2–579.9) | 0.998 | 2216 / 2216 |

The `c += 5 or 1` loop ran 217.1 Mcycles before the fold in #2922's record (its kernels' round 2, the same harness and
host), and 260.0 by two `cmov`s.

## 2. The loop by placement (`scripts/diag/`, `9700x/diag/`)

#2922's diag method: each form of the loop assembled at offsets 0x00, 0x10, 0x20 and 0x30 of a 64-byte line
(`loops.s`; `diag.s` has the linked code), called by a clang -O2 driver over the same 2^20 doubles 80 times, every
variant's sum checked equal; 5 rounds, each one hold, the order rotated, CPU 2, `perf stat -e
cycles:u,instructions:u` (`diag.tsv`, every status 0). Medians in Mcycles with the rounds' range:

| loop (instructions M) | 0x00 | 0x10 | 0x20 | 0x30 |
| --- | ---: | ---: | ---: | ---: |
| before the fold (1198) | 259.9 (259.9–260.0) | 343.8 (343.8–343.8) | 217.0 (217.0–217.1) | 217.0 (217.0–217.2) |
| main, after the fold (863) | 140.4 (140.3–140.5) | 140.3 (140.3–143.0) | 140.4 (140.3–156.1) | 140.6 (140.3–156.0) |

- **One operation on the chain.** 140.4 Mcycles over 83.9 M elements is 1.67 cycles an element at every placement.
  A chain of two dependent operations (the `add` and a `cmov`, as before) could not run faster than 2 cycles an
  element (167.8 M), so the measured loop carries `c` through one operation. Before the fold the same loop ran 2.59
  to 4.10 cycles an element, by placement.
- **Placement no longer matters.** The fold's loop is within 0.2% at all four offsets (medians), where the earlier form
  spread from 217.0 to 343.8.
- **What remains to clang -O2** (113.2, 1.35 cycles an element) is throughput, not the chain: clang unrolls by four
  and computes the increment as `cmpeqsd; movq; and $1; lea (,%rsi,4)`, 527 M instructions against 863 M (10.3 an
  element at 6.1 a cycle). That is the "setcc scaled by an lea" choice #2932 left as its own issue.

## The `s += p[i] == t ? x : y` row

Its code is #2922's final fused form (`ucomisd; mov; cmovne; cmovp; add`), unchanged by the fold. It reads 176.1
here against 127.2 in #2922's kernels because the shorter `k_equal` moves `k_sum` from 0x80 to 0x70 of the object
(`symbols.txt`), linked at 0x1520 of `bench_main`: offset 0x20 of a 64-byte line. #2922's record measured this code
at 176.1 at both of those places (its `always` build, which had `k_sum` at 0x70, and its diag's offset 0x20), against
126.9 to 132.4 at the other offsets. That sensitivity belongs to #2922's fused `==` select, not to this fold.

## Identities

`9700x/kernels/identities.txt`: Linux 6.18.50-2-lts, clang 23.1.1, perf 7.2.9, CPU 2's governor and EPP
`performance`, the compiler's, kernels' and benchmarks' sha256. Holds: `holds.txt` (one per round; the first build
waited for another session's hold), load and top processes before each round in `busy.txt`.
