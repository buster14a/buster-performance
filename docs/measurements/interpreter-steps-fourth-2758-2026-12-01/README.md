# The interpreters' steps, fourth part (buster#2758), 2026-12-01

These are measurements for buster branch `claude/sweet-goodall-e6i0gk` at `24a35dbe` (the change rebased onto main `ee4b60cd`, with no interpreter file changed between). The pull request says "Part of #2758". Timings were taken with the change on main `6b4138cd`, which already had #3852 (the third part, [`interpreter-decoded-steps-2758-2026-11-30`](../interpreter-decoded-steps-2758-2026-11-30)).

The question of #2758 is whether c-testsuite's `00040.c` (8 queens, 3.48 billion interpreter steps in its three forms) still sets the wall time of "Compare c-testsuite's typed streams, SSA and strict Tier 1 programs" in a sanitizer row.

## Contents

| Path | What |
|---|---|
| `scripts/final3.sh` | The final timing rounds: `00040.c` alone and CI's command, main and the branch alternating, each command's output timestamped line by line, then the interpreters' tests under each build. |
| `scripts/final2.sh` | The same for an earlier state (v5), with CI's command also run with `--first 00040.c` (a start-order option tried and not kept). |
| `scripts/forms.sh`, `scripts/interp-tests.sh`, `scripts/tscmd.sh` | Each form's CPU, the interpreters' commands of `tools/ci/correctness.tests`, and one timestamped command. |
| `runs/final/` | The final rounds: `summary.txt` in run order, each command's timestamped output (`cmd-*.txt`), each `00040.c` run's output and GNU time. |
| `explore/forms-by-state.txt` | Each form's CPU at each state of the branch. |
| `explore/r2v5-and-first/` | The v5 rounds, with and without `--first`. |
| `tests/` | `interp-tests.sh` with the final code under MSan, ASan, TSan and plain (and plain again after the rebase). |

## Setup

- **Host:** a 4-CPU cloud container (Intel Xeon @ 2.10 GHz, AVX-512) with CI's toolchain (clang 23.1.4).
- **Builds:** `BUSTER_HOST_ARCH=vector [BUSTER_SANITIZER=address|memory|thread] ./build.sh --config Release`. Main's builds come from a clean worktree of `6b4138cd`.
- **Conditions:** nothing else ran beside a timed run.

The container's speed drifted by several percent over hours, so only alternating runs are compared.

Every run gave the same results:
- `00040.c`: steps 1,350,907,667 / 1,086,721,021 / 1,044,385,698.
- The 220 programs: 220 passed, with the same totals (steps 1,358,276,690 / 1,093,063,222 / 1,050,173,007), and 220 of 220 native programs passed.

## Wall time

Medians of three runs (TSan: mean of two), main → branch:

| Build | `00040.c` alone | CI's command | `00040.c` ended, main | `00040.c` ended, branch |
|---|---:|---:|---:|---:|
| ASan | 29.52 → 24.62 s (−17%) | 35.24 → 32.53 s (−8%) | 31.23 of 35.24 s | 27.83 of 32.53 s |
| TSan | 51.53 → 44.20 s (−14%) | 65.08 → 58.72 s (−10%) | ~55.8 of ~65.1 s | ~48.0 of ~58.7 s |
| MSan | 38.06 → 37.70 s (−1%) | 55.04 → 54.70 s (−1%) | 44.14 of 55.04 s | 43.76 of 54.70 s |
| none | 17.71 → 18.10 s | 18.84 → 19.86 s | — | — |

In every sanitizer row, `00040.c` ends 4.7 to 11 s before the command, and the command is bound by its CPU over its 4 CPUs. Main already had it end before the command in each row here, by about 4 s under ASan.

Without a sanitizer, `00040.c` is nearly all of the command: the other 219 programs take a few CPU-seconds. Its typed form sets that row's wall time. Three alternating per-form runs give it 19.6 s against 19.7 s (`explore/forms-by-state.txt`), so the plain wall time is unchanged; the wall-time difference above is within the container's drift.

## What was tried and not kept

- **The stored value's mask computed from the decoded width**, instead of loaded from `interpreter_value_masks[type]`: the IR forms became 14% slower under MSan, from the shift and select shadow arithmetic at every step and the type's shadow no longer checked early (v5 in `explore/`). The PR loads the type's row at the step's top and masks inline.
- **`interpreter_load_value` and `interpreter_store_value` always inlined:** the typed form became slower under ASan (v2).
- **`test-ssa-source --first FILE`**, starting `00040.c`'s part before the 39 programs ahead of it: it ended `00040.c` 0.3 to 5 s earlier but changed no row's command wall time (ASan 32.57 against 31.38 s, MSan 63.2 against 59.7 s, TSan 61.9 against 61.2 s, medians/means in `explore/r2v5-and-first/summary.txt`), since the command is CPU-bound. It is not in the PR.
