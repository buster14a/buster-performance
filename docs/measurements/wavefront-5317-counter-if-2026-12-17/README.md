# Wavefront #5317: `__COUNTER__` read by `#if`/`#elif`, main against head (PR #5334)

**Current: `res3/`**, after main moved and PR #5334 merged it: base is main at
`c07003779a302241f9c9fcbe91c4a0f2a1d65919` (the PR's merge base), head is `0a81f20d597928d17143616eb4e0f0e7584f67ca`
(`scripts/all3.sh`, resumed as `all3b.sh`). Main now refuses a missing `#include` (#5325), so `raddbg_main.c`
takes `headers/gui/freetype2` and `headers/gui/libpng16` too (`scripts/corp.sh`); its first `res3` raddbg pair at
placement 0 failed on that and was run again. The sections below the `res3` table are the first series, against
`972214c8`.

| input | base ms after itself (p0 / p1040 / p2096) | head ms | head/base | `instructions:u` base / head | `cycles:u` mean, base / head |
|---|---|---|---|---|---|
| `sqlite3.c` | 8.334 / 8.354 / 8.359 | 8.323 / 8.354 / 8.363 | 0.9987 / 0.9999 / 1.0005 | 97,187,450 / 97,136,298 (-0.053%) | 42.773 M / 42.784 M (+0.03%) |
| `raddbg_main.c` | 34.559 / 34.579 / 34.579 | 34.505 / 34.587 / 34.600 | 0.9984 / 1.0002 / 1.0006 | 493,681,892 / 493,662,476 (-0.004%) | 162.004 M / 162.319 M (+0.19%) |
| Lua batch | 7.829 / 7.824 / 7.855 | 7.805 / 7.814 / 7.843 | 0.9969 / 0.9988 / 0.9985 | 93,955,726 / 93,939,054 (-0.018%) | 39.353 M / 39.234 M (-0.30%) |
| musl batch | 25.391 / 25.168 / 25.279 | 25.376 / 25.338 / 25.298 | 0.9994 / 1.0068 / 1.0008 | 301,651,819 / 301,847,905 (+0.065%) | 112.964 M / 113.277 M (+0.28%) |

`--perf-stages`: PP instructions equal (`sqlite3.c` 10.145 M, `raddbg_main.c` 72.466 M). `wf_gates` at `0a81f20d`: 9 of 9
(`res3/gates_0a81f20d.log`). Objects at placement 0, base against head: 1,371 of 1,371 byte-identical (`res3/objs.log`).
Each ratio lies inside its input's own placement spread or within 0.1 point of it (musl 1.0068 against a 0.88% spread;
the same placement read 1.0015 in the first series); user cycles move both ways across inputs and series.

## First series, against `972214c8`

Recorded for [buster14a/buster#5317](https://github.com/buster14a/buster/issues/5317), PR
[#5334](https://github.com/buster14a/buster/pull/5334). Ryzen 7 9700X (`benchpress`), every run under
`exclusive.sh` with one hold per run, CPU 2, CI's clang 23.1.4 (`-O3 -g -march=znver5`), static `buster-wf-cc`,
`wf_pad.c` placements 0, 1040 and 2096 per arm (`scripts/build_one.sh`).

- **base**: main at `972214c823a577a34f2f395fe4cd633c82a9c16e` (the PR's merge base).
- **head**: `c0f9f07b06f4d78974cb42055cd1e1f1d8cbe0ed` (files under `res/`). `res1/` holds the same runs at the
  PR's first commit `186fa15b`, before the second commit took the check off the path of directives that don't read the
  counter.
- **lay** (`res/ucount3_musl.log`, `res/layout.log`): base plus only the two new `WfEngine` bools, to separate layout
  from logic.

Scripts: `scripts/all.sh` (builds and the series), `pair.sh` (`wf_bench --pair`, after-itself ratio, 15 `perf stat`
runs each arm), `stages.sh` (`buster-wf --perf-stages 7`), `ucount.sh` (`instructions:u`/`cycles:u`, 15 runs),
`corp.sh` (inputs), `gates_and_objects.sh` (`wf_gates` on both trees with `--keep-tmp`, objects compared).

## Wall time, after-itself medians (ms), head at `c0f9f07`

| input | placement | base | head | head/base |
|---|---|---|---|---|
| `sqlite3.c` | 0 / 1040 / 2096 | 8.342 / 8.362 / 8.307 | 8.301 / 8.354 / 8.298 | 0.9951 / 0.9991 / 0.9988 |
| `raddbg_main.c` | 0 / 1040 / 2096 | 34.674 / 34.392 / 34.403 | 34.566 / 34.418 / 34.514 | 0.9969 / 1.0008 / 1.0032 |
| Lua, 33-unit batch | 0 / 1040 / 2096 | 7.867 / 7.843 / 7.886 | 7.826 / 7.849 / 7.854 | 0.9948 / 1.0007 / 0.9959 |
| musl, 1,336-unit batch | 0 / 1040 / 2096 | 25.304 / 25.124 / 25.072 | 25.162 / 25.162 / 25.146 | 0.9944 / 1.0015 / 1.0029 |

Every ratio lies inside base's own placement spread (sqlite 0.66%, raddbg 0.82%, Lua 0.55%, musl 0.93%), so the
counters decide.

## Counters, head at `c0f9f07`

User instructions are the same at every placement within a few hundred; cycles are the mean of the three placements.

| input | `instructions:u` base | head | change | `cycles:u` base | head | change |
|---|---|---|---|---|---|---|
| `sqlite3.c` | 97,057,635 | 97,006,483 | -0.053% | 42.669 M | 42.536 M | -0.31% |
| `raddbg_main.c` | 492,387,038 | 492,367,531 | -0.004% | 161.307 M | 160.993 M | -0.19% |
| Lua batch | 94,170,054 | 94,153,382 | -0.018% | 39.392 M | 39.203 M | -0.48% |
| musl batch | 301,610,013 | 301,806,203 | +0.065% | 112.515 M | 112.452 M | -0.06% |

`--perf-stages` (one placement): PP instructions are equal (`sqlite3.c` 10.145 M, `raddbg_main.c` 72.174 M); PP cycles
5.011 to 4.953 M and 22.625 to 22.279 M; LEX instructions 18.785 to 18.739 M and 66.325 to 66.296 M.

musl's +196 K user instructions (about 146 a unit) are the added checks themselves, a load and a branch per lex call,
per general `#if` evaluation, per evaluated `#elif` and per skipped group: `lay` (layout alone) counts what base does
(301,611,408 against 301,611,517 at placement 2096). At the first commit they were +233 K on musl and +28.6 K on Lua
(`res/ucount_*.log`); moving the check into `wf_pp_eval_if_cold` and out of the per-line loop took Lua, sqlite and
raddbg below base.

## Gates and objects

- `wf_gates` at `c0f9f07`: 9 of 9 pass (`res/gates_c0f9f07.log`); at `2158feb2` and at base too (`res1/`).
- At `2158feb2` against base, the gated corpora's 2,077 objects from both `--keep-tmp` trees are byte-identical
  except `wf_cc.o` (the driver) and RAD `radlink`, whose wavefront and clang objects differ only in `__TIME__`.
- At `c0f9f07` against base, placement 0: `sqlite3.c`, `raddbg_main.c`, Lua's 33 and musl's 1,336 units give
  1,371 byte-identical objects (`res/objs_c0f9f07.log`, `scripts/objs.sh`).
