# Tape parity, attributes (#4245): G2 on the 9700X

buster#4245 (#4243, #3817's step 2, list 1). Two pull requests:

- buster#4561, `ef07c8a8`: `weakref`, and a static object's alias of another.
- buster#4571, `b639c3b6` (stacked on #4561): `musttail` returns as jumps.

Base for both: main `24439e29`.

## How

On benchpress (Ryzen 7 9700X), Release builds (`BUSTER_DEBUG_INFO=0 ./build.sh --config Release`), each built under
the lock (`scripts/build.sh`, `scripts/run2.sh`). The workload is a plain `-c` of the frozen corpus's `sqlite3.c`
with CI's SQLite options, the pinned predefines and the corpus headers (`scripts/measure.sh`). Each comparison runs as
one hold of the lock: 2 warm-ups each, then 21 alternating pairs pinned to CPU 2, counted with
`perf stat -e task-clock,cycles:u,instructions:u`. Every compile took the tape path (`BUSTER_TEST_TAPE_BAILS` empty)
and exited 0. Base and head wrote the same object (`results/objects*.txt`). Hashes of the binaries and the input
are in `results/inputs*.sha256`, and `results/context*.log` has the load before and after each hold.

## Results (medians of 21)

| comparison | user instructions | min to max | cycles |
| --- | ---: | --- | ---: |
| base `24439e29` | 174,341,133 | 174,341,119 to 174,341,152 | 74,650,099 |
| #4561 head `ef07c8a8` | 174,360,371 (**+0.011%**) | 174,360,345 to 174,360,394 | 75,007,298 (+0.48%) |
| base `24439e29` (second hold) | 174,341,177 | 174,341,150 to 174,342,003 | 75,658,773 |
| #4571 head `b639c3b6` | 174,341,427 (**+0.0001%**) | 174,341,406 to 174,341,453 | 75,056,618 (−0.80%) |

The cycles move by under 1% either way between holds of one base, so they are noise at this size. #4561's +19 K
instructions are on paths `sqlite3.c` reaches: a global declaration's weakref test and the attribute switch's new
arm. #4571, which contains #4561 and adds the common call's test of `cc->musttail`, is within 250 instructions of the
base, so code layout accounts for #4561's difference. The hosted count (`tools/ci/compile-count.sh check`, profile
counters) is 24,363,860 for base and both heads.

`results/lock.log` and `results/lock2.log` show the queue for the lock (other sessions' builds and an
`antigravity-perf` hold before each measurement). No other process was listed as busy when the lock was taken.
