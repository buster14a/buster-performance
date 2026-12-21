# Wavefront #5287 step 1: aggregate zeroing through xmm15, copies through r11 (2026-12-21)

[buster#5287](https://github.com/buster14a/buster/issues/5287), step 1 of the plan in its comments (baseline x86-64, no
ISA flag). Base: buster `e5323c4bbd6ec59f2962a53df7563e0db8234e18` (main). Head: `0ee38ff53d37290f7f890c7c774f56a0fdf8e8d4`
(the measured tree; `variants/final.diff`), before the PR branch merged later main.

Every timing is from benchpress (Ryzen 7 9700X), CPU 2, its SMT sibling offline, each `wf_bench` or `perf` run in its own
`exclusive.sh` grant. Compilers built there with CI's clang (`scripts/build.sh`, hot-section pads 0, 16 and 1040).

## What changed

- **Zeroing** of 16 to 504 bytes (`wf_emit_zero_slot_cold`): `xorps xmm15, xmm15` and one `movups` store per 16 bytes, the
  last ending at the slot's end, in place of `xor eax, eax` and an 8-byte store per 8 bytes. `WF_MOP_MOVUPS_STORE`
  (the dead `WF_MOP_STORE_RIP` slot) in the encoder's `0F_DS` format.
- **Copies** of 9 to 64 bytes that the 12/16/24/32-byte path left to `rep movsb` (other sizes, and `[rsp+disp]` operands,
  i.e. stack arguments): 8-byte moves through r11, an overlapping 8-byte move for a remainder other than 4 bytes; the
  rsp side as raw SIB bytes. The 12/16/24/32-byte path is unchanged.

## The first design regressed generated code by 16%

The issue's step 1 also copied 16 to 64 bytes through xmm15 (`variants/movups-copies.diff`): `movups` load/store pairs
for every 16-byte assignment, initializer, argument spill, `__int128` and `long double`, and 16..64-byte copies. It cut
5.6% of raddbg's mops and 5.3% of its `.text` (`raw/mops-text.txt`), was compile-time neutral (`raw/pair-movups-copies`),
and passed `wf_gates` 9/9. But a RAD program it built ran **16.4% slower**:

| radbin --rdi raddbg, 1 thread (`raw/rt-movups-copies`) | after itself median | to main |
| --- | ---: | ---: |
| main | 637.5 ms | 1 |
| movups copies | 741.8 ms | 1.1636 |
| main again | 637.7 ms | 1.0002 |

`ls_bad_status2.stli_other` (store-to-load forwarding that cannot happen) rose from 53.0 M to 136.7 M
(`raw/stlf-counts.txt`): the engine writes aggregates field by field with 8-byte stores, and a 16-byte load spanning two
of them waits for both to commit. Stores are fine: an 8-byte load inside a 16-byte store forwards.

## Variants (`raw/rt-variants`, `variants/p1.diff` .. `p3.diff`)

| radbin --rdi raddbg, 1 thread | after itself median | to main |
| --- | ---: | ---: |
| main | 640.4 ms | 1 |
| p1: movups zeroing only | 625.9 ms | 0.9775 |
| p2: p1 + movups copies of 33..64 B (were rep movsb) | 609.4 ms | 0.9517 |
| p3: p1 + 8-byte copies of 33..64 B | 603.9 ms | 0.9430 |
| main again | 636.9 ms | 0.9945 |

The final design is p3 extended to every 9..64-byte size the old fast path left to `rep movsb`, including stack
arguments. Its `.rdi` output is byte-identical to main's (`raw/rtvar7.log`, `raw/rt-build.log`).

| radbin --rdi raddbg, 1 thread | to main (after itself) | main again |
| --- | ---: | ---: |
| final (`raw/rt-final-1`) | 0.9548 | 0.9997 |
| p3 / final in one run (`raw/rt-p3-vs-final`) | 0.9460 / 0.9512 | 0.9993 |
| final, rebuilt from the last tree (`raw/rt-final-2`) | 0.9619 | 0.9998 |

The final and p3 differ by 0.5% with the same instruction count; branch misses differ by 7.6% (`raw/stlf-counts.txt`),
a placement difference of the generated radbin.

## Compile side

Mops and `.text` (`raw/mops-text.txt`): raddbg -0.65% mops, -0.24% `.text`; lnk -0.70%, +0.16%; radbin -0.32%, +0.35%;
musl's batch -1.21%, -0.95%; sqlite3 and Lua unchanged. 40..64-byte copies as 8-byte moves are longer than the
`rep movsb` sequence, so `.text` grows a little in metagen (+1.8%) and raddbg_server (+1.5%).

User-mode instructions (`raw/cnt-final`, `perf stat -r 11`, exact): raddbg 476,818,326 -> 476,764,608 (-0.011%),
radbin 129,970,251 -> 129,980,194 (+0.008%), lnk 159,562,206 -> 159,559,312 (-0.002%). Two earlier heads with the
same objects did 0.04-0.13% more (`raw/cnt-first-gp`; `raw/stages-raw-per-insn-head` puts raddbg's +0.34 M in
`FUNC_BODY`): the rsp-side stores went through `wf_emit_raw_cold` per instruction; the final writes their two raw
mops inline (`raw/stages-final`). `raw/cnt-zero-vs-copy` splits
an earlier head: zeroing alone saved 169 k instructions on raddbg.

Wall time, `wf_bench --pair` after-itself ratios to main, main-again the A/A control (`raw/pair-final.summary`):

| corpus | pad 0 head / again | pad 16 head / again | pad 1040 head / again |
| --- | --- | --- | --- |
| raddbg_main.c | 0.9976 / 0.9988 | 1.0004 / 0.9996 | 0.9925 / 0.9986 |
| radbin_main.c | 1.0057 / 1.0024 | 1.0078 / 1.0045 | 1.0014 / 1.0023 |
| lnk.c | 1.0030 / 1.0022 | 1.0049 / 1.0027 | 0.9983 / 1.0026 |
| sqlite3.c | 1.0019 / 1.0012 | 1.0013 / 1.0023 | 1.0010 / 1.0003 |

Head minus main-again is -0.61% to +0.33%, mean about 0: neutral.

## Correctness

`wf_gates --arch vector` 9/9 PASS in a cloud container on the final tree (`raw/gates-final.txt`), including the new value
fixture `tests/wavefront/values/agg_copy.c` (copies of 8..72 bytes at every copy site, zeroing of 8..504 bytes, guard
bytes around each destination, against clang); three planted mutations of the tail offsets each made it fail.

## Files

- `scripts/`: `build.sh` (compilers at pads), `pair.sh` (compile pairs; run as `pair2.sh` there), `rt-build.sh`,
  `rt-var.sh`, `rt-pair.sh`, `rt-pair4.sh` (runtime A/B), `cnt-u.sh`, `cnt-arms.sh`, `cnt.sh` (perf stat counts),
  `stages.sh` (`buster-wf --perf-stages`), `radmops.sh` (mops and `.text`), `lock.sh`.
- `variants/`: the measured diffs against base.
- `raw/`: `wf_bench` outputs (`.txt`, `.raw`, `.err` with the lock lines), perf CSVs, logs.
