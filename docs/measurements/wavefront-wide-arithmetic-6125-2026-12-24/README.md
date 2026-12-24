# Arithmetic on vectors of 32 and 64 bytes (buster#6125, S1's fourth pull request), 2026-12-24

The pull request ([buster#6324](https://github.com/buster14a/buster/pull/6324)) gives the optimizer, `buster-wf-opt`, 38 vector operations with forms of 32
and 64 bytes, and constants of these sizes. No C source makes such a value yet, so programs get neither faster nor slower, and what had
to be measured is what the new code costs functions without them. The objects of SQLite, Lua and RAD (`radbin`, `raddbg`, `lnk`) are byte
for byte `main`'s, and so is `buster-wf-cc`.

## Compile time

`buster-wf-opt -O2`, head `2029dc934` over its base `a59a7fe77` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `44b4be678173b889`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 0.9964 | 1.0021 | 0.9973 | 0.9999 | 1.0037 | 1.0019 | 0.9996 | 1.0067 | **1.0010** | 1.0067 | 1.0008 | 0.84% |
| lua33 | 0.9985 | 1.0005 | 0.9993 | 0.9997 | 0.9976 | 1.0008 | 1.0001 | 0.9996 | **0.9995** | 1.0008 | 1.0004 | 0.53% |
| radbin | 0.9985 | 1.0006 | 0.9993 | 1.0026 | 0.9964 | 1.0027 | 1.0022 | 1.0016 | **1.0005** | 1.0027 | 0.9999 | 0.40% |
| lnk | 0.9975 | 0.9996 | 1.0028 | 1.0012 | 0.9981 | 1.0007 | 1.0009 | 1.0051 | **1.0007** | 1.0051 | 1.0001 | 0.63% |

Within the 1% gate: the slowest placement reads 1.0067.

`ratios.txt` has the 32 ratios without rounding, from the samples by `ratios.py`. The highest is 1.006714, `sqlite3.c` at `p3696`.

The pull request was timed as two commits, `19f04c039` and `2029dc934`, over the `main` that they were written on. What came after them doesn't
change the comparison: a merge of `main`, whose one change to the compiler is in the preprocessor and so in both, and a test.

## Planted mistakes

`mistakes/`: 119 mistakes in the new code, one at a time (`changes.py`), and the test that finds each (`results.tsv`, by rounds). 99 were
found at once and 16 after a test for each had been added. Four are left, and do no harm:

| Mistake | Why |
| --- | --- |
| `verify-from-wide`, `dying-last-op` | the condition means the same without the changed part, or guards against a block that doesn't end with a jump |
| `checker-tie-never` | the checker lets an operation pass that doesn't write over its first operand, and the emitter refuses it |
| `cost-all-constants` | the allocator picks other values to spill at most, and in none of 38 units, which are SQLite, its `speedtest1`, Lua's 33 files, `radbin` and two fixtures |

The last three of round 4 are in the inliner's copy of a constant. The review of the pull request asked for their test, since another open
pull request rewrites that routine.

`ARCHIVED.tsv` says how to get the sweep's samples.
