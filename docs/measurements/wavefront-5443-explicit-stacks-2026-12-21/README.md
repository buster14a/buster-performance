# buster#5443 on the 9700X: the lowerer's recursion as explicit stacks, families 6 and 5

[buster#5443](https://github.com/buster14a/buster/issues/5443) rewrites the wavefront lowerer's recursion as loops
with explicit stacks, one family of cycles per pull request. This record holds the G2 gate of the first two:

- **inline** (family 6), branch `claude/vigilant-franklin-gchlur-5443-inline` at `1b2494f`: the deferred-inline
  flush cycle (`wf_flush_queued_fns` → `wf_defer_static_inline_cold` → `wf_flush_queued_fns`) is cut by splitting the
  store part out (`wf_defer_static_inline_store_cold`); the flush inside the flush loop could never run.
- **g5** (family 5), branch `claude/vigilant-franklin-gchlur-5443-global-init`: static compound literals
  (`(T){...}`, `&(T){...}`) initialized from an explicit level stack (`wf_init_global_run_cold`) instead of
  `wf_init_global_step_cold` → `wf_eval_global_scalar_cold` → `wf_init_global_mem_cold` → step. First series at
  `a409214`, second at `0e5e41b` (levels cleared without their frames), which the branch then reverted
  (`e841d87`): its code is `a409214`'s.

Both against `main` `52cba96`. Session: [private session](https://claude.ai/code/session_01TiDLnuZhrbEzhBsdGRHFgw)
(Anthropic / claude-opus-5-5).

## Correctness

`wf_gates` 9 of 9 on base, inline and g5, in a cloud container (AVX-512, `--arch vector`, the inputs of
`tools/ci/fetch-wavefront.sh`, RAD against the host's headers) ([`gates/`](gates/)). With `--keep-tmp`, every object
the gates compile, 2,010 of them across the corpora and fixtures, was compared with base's: all byte-identical but
the two drivers' own objects (`wf_cc.o`, `wf_opt_cc.o`) and RAD's `radlink` unit, whose objects differ only in
`__TIME__` (`12:42:50` against `12:46:36`).

g5 was also checked on inputs the corpora barely reach, objects identical to main's and, where clang accepts the
program, the same output when linked: three-level `&(struct){... &(struct){...} ...}` chains, `&(T){...}.member[i]`,
GNU ranges whose value is a literal, literals in a local static, 120 nested `(int*[]){...}` levels, and a 2.9 MB
streamed initializer (60,000 elements past several tiles) with literals in every third element. Two differences from
clang that main already has turned up and are filed: buster#5758 (the first literal of an unsized static array
overlaps the array) and buster#5760 (a GNU range gives each element its own literal).

## Paired runs (first series)

`wf_bench --pair` on CPU 2, main, inline, g5 and main again (the A/A control) interleaved, two runs of each arm per
round, one lock grant per run, at hot-section pads 0, 16, 32, 48 and 1040 for `sqlite3.c` and 0, 16 and 1040 for the
rest; `--check-placements` passes for all three builds ([`scripts/`](scripts/), [`pair1/`](pair1/)). After-itself
median ratios to main, inline / g5 (A/A):

| corpus | p0 | p16 | p32 | p48 | p1040 | mean net of A/A, inline / g5 |
| --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 1.0010 / 1.0007 (1.0023) | 1.0032 / 1.0039 (1.0024) | 1.0110 / 1.0011 (1.0014) | 1.0033 / 1.0031 (1.0014) | 1.0023 / 1.0034 (1.0009) | +0.25% / +0.08% |
| lua33 | 1.0018 / 0.9991 (1.0004) | 0.9988 / 1.0040 (0.9982) | | | 1.0113 / 1.0032 (1.0003) | +0.43% / +0.25% |
| musl1268 | 1.0013 / 0.9968 (0.9990) | 1.0099 / 1.0087 (1.0009) | | | 1.0142 / 0.9985 (1.0053) | +0.67% / -0.04% |
| ctest220 | 1.0030 / 1.0036 (1.0039) | 1.0016 / 1.0074 (1.0015) | | | 1.0087 / 1.0052 (1.0024) | +0.18% / +0.28% |
| raddbg | 0.9976 / 1.0038 (0.9988) | 0.9987 / 1.0010 (0.9988) | | | 0.9997 / 1.0013 (1.0003) | -0.06% / +0.27% |
| radbin | 1.0049 / 1.0063 (1.0049) | 1.0067 / 1.0095 (1.0032) | | | 1.0051 / 1.0050 (1.0039) | +0.16% / +0.29% |
| lnk | 1.0038 / 1.0085 (1.0018) | 1.0036 / 1.0034 (1.0010) | | | 1.0020 / 1.0014 (1.0008) | +0.19% / +0.32% |

musl is the 1,268 units main compiles: the copied script's 1,336 included `src/complex`, which main refuses, so
those three runs failed at once (`pair1/musl1336-*.err`) and `musl.sh` ran the rest after the series.

The cells move with placement by more than either change could cost, so the counters decide
([`perf1.log`](perf1.log): `perf stat -r 10` on CPU 2, pad 0, the arms alternated twice):

| counter | main | inline | g5 (`a409214`) |
| --- | --- | --- | --- |
| sqlite3 instructions:u | 102,810,419 / 102,810,571 | 102,810,511 (+92) | 102,872,949 (+0.06%) |
| sqlite3 cycles:u | 45.21 M / 45.13 M | 45.13 M / 45.15 M | 45.10 M / 45.09 M |
| musl1268 instructions:u | 296,361,815 / 296,364,354 | 296,382,999 (+0.007%) | 296,503,270 (+0.05%) |
| musl1268 cycles:u | 108.33 M / 108.49 M | 108.64 M / 108.43 M | 107.86 M / 107.83 M |
| lua33 instructions:u | 94,599,424 / 94,599,494 | 94,599,402 (-22) | 94,630,023 (+0.03%) |
| lua33 cycles:u | 38.51 M / 38.21 M | 38.20 M / 38.24 M | 38.20 M / 38.20 M |

inline does the same work as main (it adds one call per static inline definition a declaration defers), and its
cycles match main's. g5 retires 0.03% to 0.06% more instructions, the driver's loop and the level push around each
static initializer, with no more cycles.

## Second series and the revert

`0e5e41b` stopped clearing each level's 512 bytes of frames. It retired exactly as many instructions as `a409214`
(sqlite3 102,872,950, musl 296,503,271, lua 94,630,022; [`perf2.log`](perf2.log)), but read more user cycles on
`sqlite3.c` at pad 0, 45.43 M and 45.65 M against main's 45.12 M and 45.20 M (+0.85%), where `a409214` read level,
and 45.53 M / 45.51 M against 45.28 M / 45.06 M in [`kperf2.log`](kperf2.log). The code moved and nothing was
saved, so the branch reverted it. The paired runs of this series ([`pair2/`](pair2/)), inline / g5 at `0e5e41b`
(A/A), net of A/A and averaged over placements: sqlite3 +0.37% / +0.32%, lua33 +0.45% / +0.58%, musl1268 +0.43% /
+0.49%, ctest220 +0.11% / +0.28%, raddbg -0.05% / +0.11%, radbin +0.02% / +0.41%, lnk +0.11% / +0.43%.

The inline head reads slower in both series' wall-clock cells while doing the same work. The kernel counters
(`kperf2.log`, `perf stat -r 20`, pad 0, the arms alternated twice) show no kernel or fault cost either:

| | main | inline | g5 (`0e5e41b`) |
| --- | --- | --- | --- |
| sqlite3 task-clock | 8.74 / 8.68 ms | 8.71 / 8.71 ms | 8.78 / 8.78 ms |
| sqlite3 cycles:k | 3.15 M / 3.02 M | 3.02 M / 3.05 M | 3.05 M / 3.04 M |
| sqlite3 page faults | 292 / 293 | 292 / 292 | 293 / 293 |
| musl1268 task-clock | 24.22 / 24.16 ms | 24.08 / 24.20 ms | 24.30 / 24.20 ms |
| musl1268 cycles:k | 24.95 M / 24.64 M | 24.55 M / 25.13 M | 24.98 M / 24.72 M |
| musl1268 page faults | 668 / 667 | 668 / 667 | 669 / 669 |

So inline's paired cells are placement and the order of the arms, not its code.
