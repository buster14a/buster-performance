# Nested callee typing before a fallthrough (#1844)

Before a fallthrough, the checker's fallthrough analysis types each call's callee expression. It read a leaf of the expression (a cast, a call, a generic selection) whole with the cached evaluator. A leaf that holds further calls through callee expressions was read again for each enclosing call, quadratic in the nesting depth. The change records what one reading gives of each node inside its leaf and serves the inner calls' leaves from it. It also takes a statement's calls last first. [Issue 1844](https://github.com/buster14a/buster/issues/1844) · [compiler branch `claude/jolly-noether-k1j5vh`](https://github.com/buster14a/buster/tree/claude/jolly-noether-k1j5vh)

## Timing on the 9700X

`-fsyntax-only` of `typedef void *(*V)(void); V h; int f(int x){ switch (x) { case 1: ((void (*)(void))E())(); __attribute__((fallthrough)); case 2: return 0; } return 0; }`. `E` nests a shape N times, starting from `h`:
- comma: `(0, (V)E())`;
- generic: `_Generic(0, int: (V)E())`;
- stmt: `({ (V)E(); })`;
- proof: `(__builtin_constant_p(x), (V)E())`.

The `-nofall` files leave out the fallthrough. Milliseconds, median of 5 runs, pinned to CPU 2 (`timing/time2.log`):

| File | main | change |
| --- | ---: | ---: |
| comma-500 | 36.2 | 2.9 |
| comma-1000 | 141.5 | 5.2 |
| comma-2000 | 571.1 | 13.0 |
| comma-4000 | 2173.0 | 39.4 |
| comma-4000-nofall | 51.6 | 43.6 |
| generic-500 | 45.4 | 1.9 |
| generic-1000 | 182.9 | 2.8 |
| generic-2000 | 717.5 | 4.6 |
| generic-4000 | 2920.6 | 8.2 |
| generic-4000-nofall | 5.9 | 5.7 |
| stmt-500 | 13.8 | 1.9 |
| stmt-1000 | 48.5 | 2.3 |
| stmt-2000 | 188.5 | 3.9 |
| stmt-4000 | 748.4 | 6.6 |
| stmt-4000-nofall | 5.3 | 5.2 |
| proof-500 | 61.1 | 4.0 |
| proof-1000 | 218.3 | 4.6 |
| proof-2000 | 848.1 | 8.0 |
| proof-4000 | 3440.6 | 14.1 |

Every file's output (stdout and stderr) and exit code are the same for both executables. The comma and proof files print one `-Wunused-value` warning a level.
- **main** is `f60fbe4cc` (buster main after #3786).
- **change** is `cd3b5c85` on the branch (`f60fbe4cc` with its two commits applied).

The first commit, `235cd3450`, recorded nothing from a reading that held a `__builtin_constant_p`. `timing/time.log` is its run, without the proof files: the same shape of results, comma-4000 2226.3 → 46.6 ms. The second commit records the nodes outside the call's argument, which made the proof files linear.

Both trees were built by `timing/build.sh` (`BUSTER_HOST_ARCH=znver5 BUSTER_DEBUG_INFO=0 ./build.sh --config Release`), each under the lock. `timing/time.sh` ran under one hold. `timing/gen.py N SHAPE [nofall]` writes the comma, generic and stmt files, and `timing/gen2.py N '__builtin_constant_p(x)'` writes the proof files.

As the first run's lock was taken, `exclusive.sh` listed one other busy process: a `perf` and its `addr2line` (user david, CPUs 8 and 9, 0 s old). They were a previous run's report and were gone by that run's end. The second run listed none. Both ran on CPU 2.

Every reading of the cached evaluator now passes through the reading that can record nodes. To check that the evaluator's other readings didn't slow down, `timing/sqlite.sh` alternated the two executables on `-fsyntax-only` of the frozen corpus's `sqlite3.c` (corpus `preprocessor-391e729af658`), 11 runs each on CPU 2, under one hold:

| Run | main fastest | main median | change fastest | change median |
| --- | ---: | ---: | ---: | ---: |
| `sqlite.log` (`235cd3450`) | 168.9 ms | 185.2 ms | 172.9 ms | 178.3 ms |
| `sqlite2.log` (`cd3b5c85`) | 114.5 ms | 128.1 ms | 105.2 ms | 130.1 ms |

The differences are within each run's spread, and the output is the same. The two holds differ from each other by more than the executables do.

## Output sweep

The sweep checked 6,169 programs that hold a fallthrough, each with `-fsyntax-only` under `-std=gnu17` and `-std=c23`:
- 148 fixtures that `sweep/extract.py` takes from the string literals of buster's `src/buster/compiler/*test*.c` at `f60fbe4cc`, those holding `fallthrough` and a `{`;
- the 21 files under `tests/` that hold `fallthrough`;
- 6,000 programs of random callee expressions before a fallthrough: `sweep/gen.py gen 3000 1`, `sweep/gen.py gen23 1500 2` and `sweep/genp.py genp 1500 3`. They combine conditionals, commas, casts, calls, subscripts, `*`, `&`, `__extension__`, statement expressions, `_Generic`, `va_arg`, noreturn objects, members and functions, and erroneous operands in 40% of the programs. `genp.py` adds `__builtin_constant_p` around operands. The fallthrough is placed directly before a label, before further statements, or dead before the call. 1,789 of the 12,338 compiles are accepted.

`sweep/run.sh` records each compile's stdout, stderr and exit code. `main.sha256` and `change.sha256` hash the concatenation of every record in name order. They are equal: the change alters no output.

A third build, `change` with a temporary `-DBUSTER_FALLTHROUGH_CROSS_CHECK` block (not committed), read each leaf that the statement's recorded nodes answered for alone again and compared:
- whether the leaf reads;
- every field of its value.

It aborted on any difference. Over the sweep it compared 2,598 typed answers and 491 failed ones, with no difference. Its outputs hash the same (`cross-check.sha256`). On the timing files at 500 levels it compared 998 typed and 497 failed answers, and 998 typed ones at 1,000 proof levels, also with no difference.

## Checks

These ran in a 4-CPU cloud container on `cd3b5c85`'s Release build, against clang 23.1.4:
- `test-checker-driver --label-attributes-only`: 2,597 checks, 0 failures (also with the cross-check build);
- `test-checker-driver --part 1/2` and `--part 2/2`: 119,676 and 141,182 checks, 0 failures;
- `test-checker --seed 133`: 840,039 checks, 0 failures;
- `test-checker-deferred`, `test-check-lanes` and `test-check-units`: 2,767, 8,844 and 2,361 checks, 0 failures.

`235cd3450` passed the same suites, with 8,810 lane checks.
