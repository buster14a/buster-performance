# Masks in registers (buster#6125, S1's fifth pull request), 2026-12-24

The pull request ([buster#6351](https://github.com/buster14a/buster/pull/6351)) makes masks values like all others in the optimizer, `buster-wf-opt`: comparisons that give one, blends
by one, logic, and registers for them. No C source makes a mask yet, so programs get neither faster nor slower, and what had to be measured is
what the new code costs functions without masks. The objects of SQLite, Lua and RAD (`radbin`, `raddbg`, `lnk`) are byte for byte `main`'s,
and so is `buster-wf-cc`.

## Compile time

`buster-wf-opt -O2`, head `b36dc0e41` over its base `717997137` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `9effe9ca0faad5aa`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 0.9991 | 1.0004 | 1.0002 | 1.0011 | 0.9987 | 0.9998 | 1.0010 | 1.0033 | **1.0004** | 1.0033 | 1.0011 | 0.64% |
| lua33 | 1.0033 | 1.0041 | 1.0021 | 1.0041 | 1.0015 | 0.9971 | 0.9980 | 0.9996 | **1.0012** | 1.0041 | 1.0003 | 0.42% |
| radbin | 0.9969 | 0.9979 | 1.0007 | 1.0036 | 0.9936 | 0.9998 | 1.0050 | 1.0035 | **1.0001** | 1.0050 | 0.9997 | 0.43% |
| lnk | 0.9978 | 0.9980 | 1.0022 | 1.0023 | 0.9971 | 0.9984 | 1.0029 | 1.0021 | **1.0001** | 1.0029 | 1.0004 | 0.69% |

Within the 1% gate: the slowest placement reads 1.0050.

`ratios.txt` has the 32 ratios without rounding, from the samples by `ratios.py`. The highest is 1.004964, `radbin_main.c` at `p3168`.

The pull request was timed as `b36dc0e41`, before its commits moved onto a newer `main`. What came after changes tests, texts and the linker.
`buster-wf-opt` and `buster-wf-cc` of its last commit, `1c50b9bec`, are the same files as the timed revision's, byte for byte (`tools/ci/same-code.c`).

## Planted mistakes

`mistakes/`: 98 mistakes in the new code, one at a time (`changes.py`), and the test that finds each (`results.tsv`, by rounds). 79 were
found at once and 12 after a test or a fault for each had been added. Seven are left:

| Mistake | Why |
| --- | --- |
| `cmp-any-active`, `checker-k0-anywhere`, `widen-at-width` | the condition wasn't needed, and is gone from the pull request |
| `fold-with-a-use` | a constant without a row of its own is made at each use, which is right and slower |
| `edge-saves-mask` | a free register does what `k0` does |
| `size-at-from` | every instruction that writes a mask register clears the bits above, so a move of either size is right |
| `verify-op-of-another` | the types refuse every other operation in a `vec.cmp` row |

The first start of round 2 ran from a tree whose harness failed by itself. Of that start only what another check had caught is in the table, and the
rest ran again.

`ARCHIVED.tsv` says how to get the sweep's samples.
