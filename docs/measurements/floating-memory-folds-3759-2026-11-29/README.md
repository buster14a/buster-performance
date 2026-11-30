# Floating memory operands on the BURS selector (buster#2829, PR #3759)

Main `3c81242b` (base) against PR #3759's head `afd64b81` (head) on benchpress, the Ryzen 7 9700X, CPU 2, each run under the 9700X lock. `base.sha`, `head.sha` and `compilers.sha256` identify the trees and the Release compilers built from them. `progress.txt` is the runs' log.

## Summary

- **x86-64:** the packed fold removes a `movaps` per vector from saxpy and matmul. saxpy runs 5–47% fewer ns per element at every placement (10–16% unrolled), at or below clang -O2's median. matmul runs 0–6% faster. Unrolled, it varies from 33% faster to 5% slower, and is faster at least half the time. The other 23 kernels are byte-identical.
- **znver5:** folding the load into a 512-bit `vcvtdq2ps` made `i32_to_f32` slower. Unrolled it was 0.7–4.0% slower at all 12 placements measured. The rolled loop ranged from 11% faster to 28% slower. The PR therefore keeps the 512-bit conversion's separate load (commit `8e80323d3`), and znver5's 25 kernels are main's code again.
- **Programs:** speedtest1 is unchanged within ±0.8% at both targets, with 0.024% fewer instructions. Lua's five scripts are within each script's layout sensitivity at both targets. That sensitivity is several percent, as the `ltable.o` placement test below shows.
- Every kernel build matched clang's digest on all 25 kernels. Every speedtest1 run gave SQLite's verification hash, and every Lua script's output matched clang -O0's.

## What the change does to the programs' code

`program-function-diff.txt` lists every function that differs, with instruction addresses, relocation addends and `int3` padding normalized away. `scripts/function-diff.py` produces it. `programs/objects.sha256` holds the object hashes.

- speedtest1 (the frozen sqlite3.c with speedtest1.c, one unit): 30 of 1,420 functions change at each target, from 16,159 to 16,113 instructions (16,163 to 16,117 at x86-64). Every changed function is shorter or the same length. `sqlite3VdbeExec` is unchanged.
- Lua 5.4.8: 6 functions change. In `lvm.o`, `luaV_execute` loses 3 instructions and `luaV_equalobj` 1. In `ltable.o`, `luaH_get`, `luaH_getstr` and `luaH_next` lose 1 each. In `lstrlib.o`, `str_unpack` is the same length (a frame load folded into `cvtss2sd`, with its `xorps`).
- The folds that change them are floating comparisons reading memory (`vucomisd (mem)`) and precision changes reading memory.

## speedtest1

speedtest1 is linked with clang behind 0, 16, 32 and 48 bytes of padding, the same way for both builds. Each of the 16 executables gave the verification hash `1248168 a7fa3957840af6d608d53fcdd57a125b35385b9d1e813739` (`programs/speedtest1-verification.txt`). `time-runs` then ran 8 interleaved runs of each executable after a warm-up.

| Target | Base user cycles | Head user cycles | Paired change, mean over placements [95% t] | Instructions |
| --- | ---: | ---: | ---: | ---: |
| znver5 | 716.39 M | 716.69 M | −0.02% [−0.78%, +0.74%] | −0.024% |
| x86-64 | 716.18 M | 717.26 M | +0.03% [−0.52%, +0.59%] | −0.024% |

## Lua

Lua's 33 objects are linked by clang in twelve recorded orders, the same for both builds: the Makefile's, then 11 shuffles chosen before any timing (`scripts/lua-orders.txt`, `scripts/lua-orders-more.txt`). Every executable's output for each of the five scripts matched clang -O0's. `time-runs` ran 12 interleaved runs of each executable after a warm-up (`programs/time12-*.txt`; the first four orders' 16-run pass is `programs/time-*.txt`). The table gives the mean over the twelve orders of the paired log ratio, with a 95% t interval over the orders (`scripts/summarize-programs.py`, `programs/summary.txt`).

| Script | znver5 | x86-64 |
| --- | ---: | ---: |
| arithmetic | +0.11% [−0.49%, +0.71%] | −0.61% [−1.41%, +0.20%] |
| calls | +0.94% [+0.21%, +1.67%] | +0.52% [−0.54%, +1.60%] |
| closures | −0.42% [−1.74%, +0.91%] | −0.80% [−2.17%, +0.60%] |
| strings | +1.09% [−0.08%, +2.27%] | +0.01% [−0.99%, +1.02%] |
| tables | −0.30% [−0.87%, +0.28%] | −0.63% [−1.35%, +0.10%] |

Retired instructions are within ±0.035% on every script. The changed float paths barely run in these scripts.

Only znver5's `calls` has an interval that excludes zero. Two follow-up experiments tested whether that is the code or its layout, by linking one object from the other build (`scripts/phase6.sh`, `scripts/phase7.sh`; `programs/time-mix*-calls-znver5.txt`). All four builds in each retire exactly 514.489 M instructions.

| calls.lua at znver5, against base over 12 orders | Paired change [95% t] | Lower in |
| --- | ---: | ---: |
| head | +1.13% [+0.18%, +2.09%] | 3/12 |
| head with base's `lvm.o` | +1.12% [−0.48%, +2.75%] | 4/12 |
| base with head's `lvm.o` | +0.56% [−0.43%, +1.56%] | 6/12 |
| head (second run) | +0.62% [−0.01%, +1.25%] | 4/12 |
| head with base's `ltable.o` | +4.30% [+3.51%, +5.10%] | 0/12 |
| base with head's `ltable.o` | +4.86% [+3.47%, +6.25%] | 0/12 |

The difference doesn't follow `lvm.o`. Combining one build's `ltable.o` with the other build's remaining objects costs `calls.lua` 4–5% at every order, with the same instructions and the same code in each object. This program's time moves several percent with the relative placement of its objects alone. The head's +0.6% to +1.1% on this one script is within that sensitivity, not a cost of the folded instructions.

## #2743's 25 kernels

`src/` is #2743's harness and kernels (buster-performance `8d4254292`, `tier1-vectorize-default-2743-2026-11-23/src`). `scripts/build-kernels.sh` builds them by clang -O2 and by each compiler's `--tier1 --tier1-strict --verify -O2 -ffp-contract=on`, with the default passes and with `--tier1-passes=+unroll`, at `znver5` and `x86-64`. It links each build behind 0, 16, 32 and 48 bytes of padding. `scripts/run-one.sh` times every kernel with the harness's calibrated repetitions (about 40 ms, the best of 7) and counts the first round's user cycles. Three rounds per placement alternate the builds' order (`scripts/phase3.sh`, then `scripts/phase3b.sh` with one hold per placement and round once the lock's queue grew to nine). `kernels/results-*.txt` are the raw lines, `kernels/summary.txt` the table (`scripts/summarize-kernels.py`), and `kernels/objects.sha256` the objects. There were no failed runs and no digest mismatches.

Where the code changed (median ns per element over placements; the range is head/base per placement):

| Target | Kernel | clang -O2 | base | head | head/base | base +unroll | head +unroll | head/base +unroll |
| --- | --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| x86-64 | saxpy_f32 | 0.0559 | 0.0579 | 0.0523 | 0.527–0.953 | 0.0553 | 0.0471 | 0.837–0.898 |
| x86-64 | matmul_f32 | 0.0814 | 0.1347 | 0.1281 | 0.940–1.000 | 0.1278 | 0.1183 | 0.675–1.047 |
| znver5 | i32_to_f32 (folded, since reverted) | 0.0131 | 0.0142 | 0.0140 | 0.926–1.211 | 0.0137 | 0.0138 | 0.993–1.038 |

The kernels whose code didn't change spread as widely: at x86-64 unrolled, `stencil3_u8` 0.836–1.197 and `i32_to_f32` 0.912–1.006; at znver5, `stencil3_u8` 0.760–1.303 and `max_i32` 0.992–1.122. A kernel after a changed one moves within the object, and #2743's design (`docs/tier1-loop-vectorization.md`, "Code placement") records such outliers as unexplained.

### i32_to_f32 at znver5, at eight placements

Because the folded loop ran 28% slower at one of phase 3's placements, `scripts/phase8.sh` timed `i32_to_f32` alone at eight placements 8 bytes apart. It used copies of the objects whose `.text` alignment `objcopy` lowered to 8, since 16 would round each odd step up. The table shows cycles per element (user cycles of the calibrated repetitions over their elements, the median of three rounds; `kernels/i32_to_f32-placements.txt`, and the loops' addresses in `kernels/i32_to_f32-loops.txt`).

| Padding | base | head | head/base | base +unroll | head +unroll | head/base +unroll |
| ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| 0 | 0.0832 | 0.0739 | 0.888 | 0.0741 | 0.0754 | 1.017 |
| 8 | 0.0780 | 0.0738 | 0.946 | 0.0708 | 0.0732 | 1.033 |
| 16 | 0.0754 | 0.0950 | 1.260 | 0.0708 | 0.0733 | 1.037 |
| 24 | 0.0763 | 0.0975 | 1.277 | 0.0744 | 0.0759 | 1.019 |
| 32 | 0.0764 | 0.0764 | 1.001 | 0.0743 | 0.0757 | 1.019 |
| 40 | 0.0764 | 0.0758 | 0.993 | 0.0724 | 0.0729 | 1.007 |
| 48 | 0.0751 | 0.0758 | 1.009 | 0.0742 | 0.0760 | 1.024 |
| 56 | 0.0827 | 0.0734 | 0.888 | 0.0746 | 0.0765 | 1.025 |

The folded rolled loop (`vcvtdq2ps (mem)`, `vmulps`, store, `add`, `cmp`, `jb`: 27 bytes) is slow where it crosses a 64-byte line 13 or 21 bytes in (paddings 16 and 24). Main's 33-byte loop has milder slow placements (paddings 0 and 56). Unrolled, the folded loop was slower at all eight placements, and at phase 3's four (1.2–4.0%). clang folds the same load, but it unrolls by four with the conversions grouped and aligns the loop to 16 bytes, and runs 0.068. So folding is not inherently slower; with Tier 1's loop shapes, though, it was. PR #3759 therefore keeps the separate load for 64-byte conversions, and folds 16- and 32-byte ones.

## The issue's instruction-level targets

#2829 asked for `i32_to_f32` near 0.58 cycles per element and saxpy's unrolled body near 1.008. Those are the scalar loops, before #2743's vectorizer became the default. #3120's `cvtsi2ss` from memory and #3122's FMA fold give those forms, and the standalone bodies measured 0.5002 and 1.0084 on this machine (`floating-memory-folds-2829-2026-11-28/bodies`). Today both kernels are vectorized. Per element at padding 0: `i32_to_f32` runs 0.073–0.075 cycles at znver5 against clang's 0.068, and 0.273 at x86-64 against clang's 0.269. saxpy runs 0.086–0.091 at znver5 against 0.082, and at x86-64 head's 0.306 (0.269 unrolled) is below clang's 0.310.
