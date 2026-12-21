# Wavefront body: the replay bound on `main` at `611c174` (buster#4961)

Measured on the 9700X (`benchpress`, Linux 6.18.50-2-lts) on 2026-12-21, every build and run under the shared lock,
one hold a run. It repeats section 2 of the
[body-shapes record](../wavefront-4961-body-shapes-2026-12-14/README.md) ("the second run costs 0.52 of the first") on
current `main`, with more runs a unit and the timer's own cost measured.

- **Engine:** buster `main` at `611c17495aafbdc0ec5219985fb8a48e609147db`, with `patch/replay-census-on-611c174.patch`
  (an experiment: nothing of it is for `main`).
- **Builds:** CI's clang 23.1.4, `-O3 -g -march=znver5 -fno-strict-aliasing -Wall -Wextra -Werror`, `buster-wf` twice
  from one tree: stock, and with `-DBUSTER_WF_REPLAY_CENSUS=1` (`scripts/build.sh`).
- **Runs:** CPU 2, its SMT sibling offline, `performance` governor, inputs in the page cache, objects to `/dev/shm`
  (`scripts/census.sh`, `scripts/corp.sh`). No other busy process was listed at any of the lock's grants
  (`9700x/queue1.log`, `9700x/queue2.log`).
- **Check:** every census run's object is the stock driver's, byte for byte (24 of 24 `cmp_*.txt`: 17 in the six-run
  series, 7 in the three-run one), and no replayed unit wrote different micro-ops in a later run (`diff` is 0 in
  every row).

## Result

| a replayed unit's run over its first | `sqlite3.c` | `shell.c` | `raddbg_main.c` | `radbin_main.c` | `lnk.c` |
| --- | ---: | ---: | ---: | ---: | ---: |
| second (what the 14 December record measured: 0.52) | 0.625 | 0.661 | 0.644 | 0.658 | 0.643 |
| third | 0.540 | 0.585 | 0.572 | 0.590 | 0.572 |
| fourth | 0.451 | 0.512 | 0.506 | 0.526 | 0.491 |
| fifth | 0.424 | 0.492 | 0.488 | 0.524 | 0.474 |
| sixth | 0.416 | 0.484 | 0.479 | 0.506 | 0.465 |
| second, the timer's cost taken out | 0.570 | 0.634 | 0.618 | 0.633 | 0.606 |
| sixth, the timer's cost taken out | 0.318 | 0.410 | 0.413 | 0.453 | 0.384 |

Means of the passes with no extra timer reading (three on `sqlite3.c`, two on the others); `analysis/table.txt`.

- **Like for like, the ratio rose from 0.52 to 0.63.** On `sqlite3.c` a replayed token's first run fell from 25.5 TSC
  ticks to 20.8 since 14 December and its second run from 13.3 to 13.0: the engine's changes since then removed tax,
  not work.
- **The second run is not the floor.** The ratio falls for four more runs and levels off between the fifth and the
  sixth, at 0.42 on `sqlite3.c` and 0.47 to 0.51 on the others. The predictor needs the same unit several times before
  it has it.
- **With the timer taken out the sixth run is 0.32 of the first on `sqlite3.c`** and 0.38 to 0.45 on the others
  ("The timer" below; the raw rows are upper bounds and these rows lower bounds).

In cycles (1.439 cycles a TSC tick, `9700x/six-runs/tsc.txt`):

| | `sqlite3.c` | `shell.c` | `raddbg_main.c` | `radbin_main.c` | `lnk.c` |
| --- | ---: | ---: | ---: | ---: | ---: |
| cycles a replayed token: first run | 29.9 | 29.1 | 30.9 | 30.9 | 31.8 |
| second run | 18.7 | 19.2 | 19.9 | 20.4 | 20.4 |
| sixth run | 12.4 | 14.1 | 14.8 | 15.6 | 14.8 |
| sixth run, the timer's cost taken out | 9.1 | 11.6 | 12.3 | 13.5 | 11.8 |
| stock `FUNC_BODY`, M cycles (`--perf-stages 5`) | 21.317 | 6.100 | 53.372 | 11.934 | 21.291 |
| stock `FUNC_BODY`, cycles and mispredicts a body token | 39.3, 0.678 | 40.8, 0.614 | 36.9, 0.400 | 38.5, 0.459 | 44.4, 0.589 |
| stock warm compile, M cycles | 44.738 | 15.139 | 150.717 | 42.298 | 54.824 |
| the stage's tax if the replayed units stand for it, M cycles | 12.4 to 14.5 | 3.2 to 3.6 | 27.8 to 31.3 | 5.9 to 6.5 | 11.4 to 13.1 |
| the same, share of the warm compile | 28% to 32% | 21% to 24% | 18% to 21% | 14% to 15% | 21% to 24% |

- **The body's own work is 9 to 12 cycles a token on `sqlite3.c`**, which agrees with the 9.7 the 14 December record
  measured on predictable input, and 12 to 16 on the others.
- **The tax is the rest of the first run:** 58% to 68% of it on `sqlite3.c`. Over the stage's 367.8 K mispredicts,
  12.4 to 14.5 M cycles are 34 to 40 cycles a mispredict, which is the range the stage rows of the
  [#5221 record](../wavefront-5221-lex-intern-9700x-2026-12-20/README.md) fit (30 to 41).
- The last two rows multiply the whole stage by the replayed units' ratio. That is an extrapolation: see "What was
  replayed".

## Method

The census hooks the statement loop of `wf_lower_function_body_impl` at its outermost level. A unit is one turn of
that loop. Before a unit it records the token position, the micro-op and label counts, the control state and 48
counters of everything else a unit can append to or advance (`wf_rp_fill`). After the unit, if only micro-ops, labels
and the unit's own control frame changed, it sets those back and runs the unit again, up to six times in all
(`BUSTER_WF_RP_RUNS`), timing each run with `rdtsc`. A later run must write the same micro-ops, labels and control
state, or the unit counts under `diff` and is not replayed further. Runs over 60,000 ticks drop the unit as an
outlier (none did).

Only units that start an expression statement, an `if`, a `while`, a `return`, a unary expression or a parenthesis
are replayed, as on 14 December. The 14 December patch compared 17 counters; this one compares 48, since the engine
has grown raw and TLS relocations, lazy prototypes, kept-back functions and inline storage since.

`9700x/three-runs/` is the first series, with three runs a unit: its second and third ratios (0.632 to 0.636, 0.544
to 0.548) are the six-run series' within 1%.

## The timer

Two `rdtsc` readings in a row are 26 ticks apart on this machine (37 cycles), and a replayed unit's later runs take
80 to 112 ticks, so the timer is a large part of what it measures. `WF_RP_EXTRA=1` reads the timer once more inside
every timed run; the sums' rise is what a reading costs where it stands:

| ticks a replayed unit, `sqlite3.c` | run 1 | 2 | 3 | 4 | 5 | 6 |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| measured | 192.0 | 120.0 | 103.7 | 86.7 | 81.4 | 80.0 |
| one more reading adds | 8.1 | 15.2 | 16.7 | 18.7 | 20.3 | 21.5 |

A reading costs 8 ticks in a first run, where it overlaps the mispredicts' recoveries, and 21.5 in a sixth. The
"timer's cost taken out" rows subtract one such reading from each run. In the three-run series a second extra reading
(`WF_RP_EXTRA=2`, `three-runs/sqlite/replay_e2_1.txt`) added more than the first (0.407 M ticks against 0.324 M in run
1, 0.673 against 0.476 in run 2, 0.734 against 0.597 in run 3), so a run's own reading costs at most what the first
extra one does: the corrected rows are lower bounds of the ratio and the raw rows upper bounds.

## What was replayed

| | `sqlite3.c` | `shell.c` | `raddbg_main.c` | `radbin_main.c` | `lnk.c` |
| --- | ---: | ---: | ---: | ---: | ---: |
| body tokens | 542,731 | 149,328 | 1,444,566 | 309,591 | 479,842 |
| replayed units | 35,458 | 6,577 | 27,523 | 8,788 | 13,608 |
| replayed tokens | 327,753 | 75,239 | 294,984 | 82,142 | 139,714 |
| share of the body's tokens | 60.4% | 50.4% | 20.4% | 26.5% | 29.1% |
| units of a replayed class that moved other state | 3,711 | 2,037 | 12,187 | 3,206 | 5,079 |

- Declarations, `for`, `switch`, `case`, braces and jumps are never replayed, nor is a function's last unit or
  anything outside the statement loop (prologues, parameters, the flush).
- On RAD a fifth to three tenths of the body's tokens were replayed, so its last two rows of the cycles table rest on
  a small sample.
- A later run also finds the first run's data in the first-level cache and the engine's own caches filled (the member
  cache). The tax here is prediction, code fetch and cold data together: an upper bound of the prediction tax alone.
- By class on `sqlite3.c` the sixth run is 0.39 of the first for expression statements, 0.43 for `if`, 0.35 for
  `while` and 0.44 for `return`; by length 0.35 to 0.51 for units of three tokens or more
  (`9700x/six-runs/sqlite/replay_e0_1.txt`).
- `radbin_main.c`'s two passes differ by more than the others' (sixth run 0.532 and 0.479).

## Files

- `patch/replay-census-on-611c174.patch`: the census (`c_wavefront_replay_census.h`, the hooks in
  `c_wavefront_lower.c`, the report's call in `wf_sys_exit`).
- `scripts/`: what ran on the 9700X. `lock.sh` takes the lock for one command; `queue1.sh` (three runs a unit) and
  `queue2.sh` (six) take it once a step.
- `9700x/six-runs/CORPUS/`: `replay_e0_N.txt` (no extra reading), `replay_e1_1.txt` (one), `cmp_*.txt` (the objects'
  SHA-256 and `SAME`), `stages.txt` (the stock driver's stage counters), `before_*.txt` and `after_*.txt` (load and
  busiest processes); `tsc.txt`.
- `9700x/three-runs/sqlite/`: the first series, with `e0`, `e1` and `e2` passes.
- `9700x/provenance.txt`: host, compiler, the binaries' and inputs' SHA-256. The RAD inputs are raddebugger at
  `5b0d5f6`, copied from `~/buster-fast-bench/5673-claude/inputs`, with that directory's flags.
- `analysis/table.py` prints `analysis/table.txt` from the receipts.

---
Agent session: [private session](https://claude.ai/code/session_01TiDLnwjM63khfSb9y9Fx8c)
Model: Anthropic / claude-mythos-5-2
