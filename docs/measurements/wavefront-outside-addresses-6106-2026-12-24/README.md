# Addresses of functions and weak symbols from outside a unit (buster#6106), 2026-12-24

Both wavefront compilers now load the address of a function or weak symbol that the unit doesn't define from the global offset table, so that
their objects link into a PIE with GNU `ld` ([buster#6402](https://github.com/buster14a/buster/pull/6402)). These are the pull request's
compile times on the Ryzen 7 9700X, each a whole `wf_bench --sweep` against the merge base with `main`.

## The final compilers

`a96425c4c`; the commit behind it changes tests only.

`buster-wf-cc`, head `a96425c4c` over its base `6453e1db8` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `5a96ed1ae3fd4fdf`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 1.0009 | 1.0005 | 0.9999 | 0.9992 | 0.9954 | 0.9992 | 0.9994 | 1.0036 | **0.9998** | 1.0036 | 1.0000 | 0.60% |
| shell | 1.0038 | 0.9985 | 0.9996 | 1.0040 | 1.0015 | 0.9995 | 0.9995 | 0.9978 | **1.0005** | 1.0040 | 1.0033 | 2.23% |

Within the 1% gate: the slowest placement reads 1.0040.

`buster-wf-opt -O2`, head `a96425c4c` over its base `6453e1db8` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `ff177c0e0eef58d4`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 1.0034 | 1.0083 | 1.0012 | 1.0042 | 1.0032 | 1.0066 | 0.9988 | 1.0049 | **1.0038** | 1.0083 | 1.0002 | 0.69% |
| shell | 1.0020 | 1.0031 | 1.0024 | 1.0012 | 0.9960 | 1.0026 | 0.9984 | 1.0007 | **1.0008** | 1.0031 | 0.9996 | 0.94% |

Within the 1% gate: the slowest placement reads 1.0083.

## The first version of the optimizer's part

`buster-wf-opt -O2`, head `29660e4db` over its base `ee9bb872c` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `4eeadf8431aff120`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 1.0097 | 1.0021 | 0.9981 | 1.0051 | 1.0088 | 1.0038 | 1.0090 | 1.0095 | **1.0058** | 1.0097 | 1.0001 | 0.37% |
| shell | 1.0087 | 1.0001 | 1.0013 | 1.0020 | 1.0048 | 1.0023 | 1.0070 | 1.0053 | **1.0039** | 1.0087 | 0.9991 | 0.63% |

Within the 1% gate: the slowest placement reads 1.0097.

That was within the gate too, but slower than the change is worth. K-Emit searched every finished operation of a function for an operand that
names such a symbol, in every function of a unit that has taken a function's address. K-Match now doesn't fold such a symbol into an operand
in the first place, which costs one test for each symbol that it folds.

User-space counts of one compile at `-O2` (`count.sh`, `perf stat -r 12`, twice each, placement `p0`; `count.txt`). Each version stands over its
own base:

| unit | version | instructions, base | head | change | mispredicted branches |
| --- | --- | ---: | ---: | ---: | ---: |
| `sqlite3.c` | first, `29660e4db` | 421,078,098 | 423,081,594 | +0.48% | +0.8% |
| `sqlite3.c` | final, `a96425c4c` | 416,585,371 | 416,893,981 | +0.07% | +0.8% |
| `shell.c` | first | 124,040,241 | 124,455,223 | +0.33% | +0.6% |
| `shell.c` | final | 122,996,879 | 122,932,222 | -0.05% | +0.1% |

So the search was most of the extra work. What is left of SQLite's 0.38% in the final sweep isn't instructions, and I haven't looked for its cause.

## The first head of `buster-wf-cc`

`buster-wf-cc`, head `5f9c703b7` over its base `ce8d26ea8` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `a9de58df6f3174cc`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 0.9993 | 0.9990 | 0.9992 | 1.0005 | 1.0015 | 1.0000 | 1.0008 | 0.9989 | **0.9999** | 1.0015 | 1.0013 | 0.82% |
| shell | 0.9941 | 1.0024 | 0.9988 | 1.0030 | 1.0020 | 1.0013 | 0.9997 | 1.0024 | **1.0005** | 1.0030 | 1.0005 | 2.78% |

Within the 1% gate: the slowest placement reads 1.0030.

## Files

`first-cc`, `second-opt`, `final-cc` and `final-opt` have each sweep's `table.md`, `manifest` (revisions, hashes of the drivers and inputs) and
`run.log`. Their samples, `raw/`, are in `ARCHIVED.tsv`.
