# Nested callee typing before a fallthrough (#1844)

Before a fallthrough, the checker's fallthrough analysis types each call's callee expression. It read a leaf of the expression (a cast, a call, a generic selection) whole with the cached evaluator. A leaf that holds further calls through callee expressions was read again for each enclosing call, quadratic in the nesting depth. The change records what one reading gives of each node inside its leaf and serves the inner calls' leaves from it. It also takes a statement's calls last first. [Issue 1844](https://github.com/buster14a/buster/issues/1844) · [compiler branch `claude/jolly-noether-k1j5vh`](https://github.com/buster14a/buster/tree/claude/jolly-noether-k1j5vh)

## Timing on the 9700X

`-fsyntax-only` of `typedef void *(*V)(void); V h; int f(int x){ switch (x) { case 1: ((void (*)(void))E())(); __attribute__((fallthrough)); case 2: return 0; } return 0; }`. `E` nests a shape N times, starting from `h`:
- comma: `(0, (V)E())`;
- generic: `_Generic(0, int: (V)E())`;
- stmt: `({ (V)E(); })`.

The `-nofall` files leave out the fallthrough. Milliseconds, median of 5 runs, pinned to CPU 2:

| File | main | change |
| --- | ---: | ---: |
| comma-500 | 55.7 | 7.7 |
| comma-1000 | 165.9 | 7.1 |
| comma-2000 | 578.5 | 27.1 |
| comma-4000 | 2226.3 | 46.6 |
| comma-4000-nofall | 44.1 | 37.4 |
| generic-500 | 45.6 | 2.1 |
| generic-1000 | 179.3 | 2.7 |
| generic-2000 | 745.7 | 5.2 |
| generic-4000 | 2867.8 | 8.1 |
| generic-4000-nofall | 5.9 | 5.8 |
| stmt-500 | 13.9 | 1.9 |
| stmt-1000 | 48.5 | 2.5 |
| stmt-2000 | 189.4 | 4.0 |
| stmt-4000 | 748.4 | 6.4 |
| stmt-4000-nofall | 5.1 | 5.1 |

Every file's output (stdout and stderr) and exit code are the same for both executables. The comma files print one `-Wunused-value` warning a level.
- **main** is `f60fbe4cc` (buster main after #3786).
- **change** is `235cd3450803e1a20ac7571f24789a13772ccb5d`, `f60fbe4cc` with the change applied.

Both were built by `timing/build.sh` (`BUSTER_HOST_ARCH=znver5 BUSTER_DEBUG_INFO=0 ./build.sh --config Release`), each under the lock. `timing/time.sh` ran under one hold of the lock; `timing/time.log` is its output, and `timing/gen.py N SHAPE [nofall]` writes the files.

As the lock was taken, `exclusive.sh` listed one other busy process: a `perf` and its `addr2line` (user david, CPUs 8 and 9, 0 s old). They were a previous run's report and were gone by the end. The measurement ran on CPU 2.

Every reading of the cached evaluator now passes through the reading that can record nodes. As a check that the evaluator's other readings didn't slow down, `timing/sqlite.sh` alternated the two executables on `-fsyntax-only` of the frozen corpus's `sqlite3.c` (corpus `preprocessor-391e729af658`), 11 runs each on CPU 2, under one hold (`timing/sqlite.log`):

| Executable | Fastest | Median |
| --- | ---: | ---: |
| main | 168.9 ms | 185.2 ms |
| change | 172.9 ms | 178.3 ms |

The difference is within the runs' spread, and the output is the same.

## Output sweep

The sweep checked 4,669 programs that hold a fallthrough, each with `-fsyntax-only` under `-std=gnu17` and `-std=c23`:
- 148 fixtures that `sweep/extract.py` takes from the string literals of buster's `src/buster/compiler/*test*.c` at `f60fbe4cc`, those holding `fallthrough` and a `{`;
- the 21 files under `tests/` that hold `fallthrough`;
- 4,500 programs of random callee expressions before a fallthrough: `sweep/gen.py gen 3000 1` and `sweep/gen.py gen23 1500 2`. They combine conditionals, commas, casts, calls, subscripts, `*`, `&`, `__extension__`, statement expressions, `_Generic`, `va_arg`, noreturn objects, members and functions, and erroneous operands in 40% of the programs. The fallthrough is placed directly before a label, before further statements, or dead before the call. 1,375 of the 9,338 compiles are accepted.

`sweep/run.sh` records each compile's stdout, stderr and exit code. `main.sha256` and `change.sha256` hash the concatenation of every record in name order. They are equal: the change alters no output.

A third build, `change` with a temporary `-DBUSTER_FALLTHROUGH_CROSS_CHECK` block (not committed), read each leaf that the statement's recorded nodes answered for alone again and compared:
- whether the leaf reads;
- every field of its value.

It aborted on any difference. Over the sweep it compared 1,948 typed answers and 374 failed ones, with no difference. Its outputs hash the same (`cross-check.sha256`). On the timing files at 500 levels it compared 998 typed and 497 failed answers, also with no difference.

## Checks

These ran in a 4-CPU cloud container on the change's Release build, against clang 23.1.4:
- `test-checker-driver --label-attributes-only`: 2,597 checks, 0 failures (also with the cross-check build);
- `test-checker --seed 133`: 840,039 checks, 0 failures;
- `test-checker-driver --part 1/2` and `--part 2/2`: 119,676 and 141,182 checks, 0 failures;
- `test-checker-deferred`, `test-check-lanes` and `test-check-units`: 2,767, 8,810 and 2,361 checks, 0 failures.
