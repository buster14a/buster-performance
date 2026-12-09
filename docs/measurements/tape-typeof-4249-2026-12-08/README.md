# typeof and `__auto_type` on the tape path: G2 and step 0's floors (buster#4249, PR #4565)

Raw evidence for [buster#4565](https://github.com/buster14a/buster/pull/4565), part of #4243 (#3817's step 2, list 1).

## G2: the plain `-c` of `sqlite3.c`

On the 9700X (benchpress), under the lock. Release builds with `BUSTER_DEBUG_INFO=0` and the 9700X job's own toolchain.
The base is main `24439e29`. `scripts/measure.sh` holds the lock once per run. It does 2 warm-ups each, then 21 pairs
in alternating order, pinned to CPU 2, counted by `perf stat` (`instructions:u`, `cycles:u`, `task-clock`). The options
are CI's SQLite row: the frozen corpus's pinned predefines and headers, `-DSQLITE_OMIT_LOAD_EXTENSION
-DSQLITE_THREADSAFE=0 -DSQLITE_ENABLE_MEMSYS5 -DSQLITE_ENABLE_RTREE`. Every compile in every run took the tape path
(the bail log was empty: column 8, `tape`). Both builds wrote the same object (`results/objects.txt`).

| head | base instructions | head instructions | change | file |
| --- | ---: | ---: | ---: | --- |
| `56c44738` (first version) | 174.340 M | 175.219 M | +0.878 M (+0.50%) | `results/results-56c44738.tsv` |
| `b3d4e06e` (helpers `noinline, cold`) | 174.342 M | 174.831 M | +0.489 M (+0.28%) | `results/results-b3d4e06e.tsv` |
| `3563a164` (read ahead where the specifiers leave) | 174.341 M | 174.353 M | **+0.012 M (+0.007%)** | `results/results-3563a164.tsv` |

The diff from `3563a164` to the PR's head changes only a document and one source comment.

- **`56c44738` → `b3d4e06e`:** clang inlined the specifier reader's `typeof` case into `tape_cc_spec_token`, so every
  call of it pushed 5 registers, where main's pushes 3. Disassembly of the local builds showed it.
- **`b3d4e06e` → `3563a164`:** `scripts/bisect.sh` built head with each group of hooks taken out, five counts each
  (`results/bisect.tsv`). With the statement-level hooks out (v2), head read 174.375 M (+0.035 M). Those hooks looked
  ahead of every declaration that starts with a storage class or a qualifier, some 9,000 in `sqlite3.c`. (v1's build
  failed: its 163,598 is a failed run, not a count. v3 was not run.) `3563a164` replaced the hooks with a test of one
  bail reason where the specifiers take the slow reader.

`scripts/prof.sh` (sampled `instructions:u` per symbol) was run once at `b3d4e06e`. Its attribution was too noisy to
use (gains in front functions the change doesn't touch). Its output isn't kept.

`results/context.log` has the busiest processes and the load around each run. `results/lock*.log` has the lock's wait
lines. `results/inputs.sha256` has the binaries of the last run and the inputs.

## Step 0's floors

`test-tape --differential --tape-ceiling 0`, with the frozen corpus's options, on 4 cores in a cloud session (counts
don't depend on the host). Both lists cover the same `tests/` tree (the PR's, 5,756 files):

- main `24439e29`'s build: 725 written (`results/verdicts-tests-main-24439e29.txt`);
- head `3563a164`'s build: 765 written, 0 differ, `--tape-pipe` the default compile for all 765
  (`results/verdicts-tests-head-3563a164.txt`, `results/differential-tests-head.txt`).

`results/taken-units.txt` lists the 40 units that moved from `leaves` to `writes`: 36 the inventory counted, and the
PR's 4 fixtures under `tests/tape/typeof/`. No unit moved the other way. c-testsuite stays at 197. The `-S` row
(`--assembly`) goes from 724 to 764.

## G2 again after main `a29a5e5a` (#4599, #4600)

The same `scripts/measure.sh`, base main `a29a5e5a`, head `fa08494c` (the PR merged with it; `results/main-a29a5e5a/`):
174.341 M became 171.662 M on main with #4599; head reads 171.696 M, **+0.034 M (+0.020%)**, the same object, every
compile by the tape path, cycles 73.02 M and 72.95 M. Step 0's gate on the merged tree: `tests/` 766 written (main's
own new files took the one more), 0 differ; c-testsuite 197; `-S` 765.

## G2 again after main `acc51cac` (#4573's variable length arrays)

Base main `acc51cac`, head `a5455feb` (the PR merged with it, which also makes a `typeof` operand of a variably
modified type leave; `results/main-acc51cac/`): 171.674 M and 171.740 M, **+0.066 M (+0.039%)**, the same object,
every compile by the tape path, cycles 73.06 M and 73.03 M. Step 0's gate on the merged tree: `tests/` 783 written
(741 on main), 0 differ; c-testsuite 198; `-S` 782.
