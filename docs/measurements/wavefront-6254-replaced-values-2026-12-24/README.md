# Replaced initializer values found by where they lie (buster#6254)

`6254c*` are the final sweeps, with buster#6285 merged in, `6254b*` the same change before that merge, `6254*` the first ones, whose relocation index cleared a 2 MiB page in `buster-wf-opt` on `shell.c`.
`gen.py` and `time.sh` time arrays whose elements are set again; `fuzz*.py` compares generated initializers with clang.
The scripts name the session's scratch directory.

## Final (6254c)

`buster-wf-cc`, head `a20ecbda1` over its base `a7d0d0296` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `d4ccca166db5e939`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 0.9990 | 1.0014 | 0.9946 | 1.0005 | 0.9952 | 1.0016 | 1.0003 | 0.9988 | **0.9989** | 1.0016 | 1.0001 | 1.43% |
| shell | 0.9970 | 0.9977 | 0.9973 | 1.0025 | 0.9972 | 0.9994 | 1.0038 | 0.9985 | **0.9992** | 1.0038 | 1.0005 | 1.68% |

Within the 1% gate: the slowest placement reads 1.0038.

`buster-wf-opt -O2`, head `a20ecbda1` over its base `a7d0d0296` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `ca5172e6f1687e11`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 1.0023 | 0.9993 | 0.9946 | 0.9958 | 0.9982 | 1.0004 | 0.9974 | 0.9980 | **0.9983** | 1.0023 | 1.0001 | 1.03% |
| shell | 1.0037 | 0.9998 | 0.9982 | 0.9931 | 0.9996 | 0.9993 | 0.9944 | 0.9990 | **0.9984** | 1.0037 | 0.9998 | 0.71% |

Within the 1% gate: the slowest placement reads 1.0037.

## Before the merge (6254b)

`buster-wf-cc`, head `9a7326b4a` over its base `5e70e5afd` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `26b9acfa6ce4f32b`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 0.9977 | 0.9969 | 1.0007 | 1.0002 | 0.9957 | 0.9969 | 0.9984 | 1.0003 | **0.9984** | 1.0007 | 1.0031 | 1.90% |
| shell | 1.0016 | 0.9998 | 0.9967 | 1.0016 | 0.9975 | 0.9995 | 1.0017 | 1.0010 | **0.9999** | 1.0017 | 1.0013 | 0.64% |

Within the 1% gate: the slowest placement reads 1.0017.
`buster-wf-opt -O2`, head `9a7326b4a` over its base `5e70e5afd` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `ad22d49a6ef2b2d6`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 0.9992 | 1.0034 | 0.9943 | 0.9951 | 0.9959 | 1.0005 | 0.9993 | 0.9965 | **0.9980** | 1.0034 | 1.0009 | 1.49% |
| shell | 0.9994 | 0.9992 | 0.9988 | 0.9973 | 0.9969 | 0.9991 | 0.9949 | 1.0010 | **0.9983** | 1.0010 | 1.0001 | 0.60% |

Within the 1% gate: the slowest placement reads 1.0034.

## First

`buster-wf-cc`, head `8cf55b91e` over its base `b1cd5177b` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `af790f60c4f8f11d`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 1.0054 | 0.9986 | 0.9992 | 1.0008 | 0.9990 | 0.9985 | 0.9989 | 0.9983 | **0.9998** | 1.0054 | 0.9998 | 0.80% |
| shell | 1.0058 | 1.0000 | 1.0003 | 1.0026 | 1.0019 | 0.9951 | 1.0001 | 1.0020 | **1.0010** | 1.0058 | 1.0020 | 0.62% |

Within the 1% gate: the slowest placement reads 1.0058.
`buster-wf-opt -O2`, head `8cf55b91e` over its base `b1cd5177b` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `a849ec32d5ab3e79`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 1.0043 | 1.0024 | 1.0056 | 1.0008 | 1.0011 | 0.9998 | 1.0028 | 1.0015 | **1.0023** | 1.0056 | 0.9993 | 0.84% |
| shell | 1.0088 | 1.0101 (first 1.0105) | 1.0095 (first 1.0104) | 1.0058 | 1.0092 | 1.0052 | 1.0081 | 1.0070 | **1.0080** | 1.0101 | 0.9997 | 0.38% |

Timed again with twice the copies:

| cell | ratio | main again | main copies' spread |
| --- | --- | --- | --- |
| shell at p528 | 1.0101 | 1.0026 | 0.61% |
| shell at p1056 | 1.0095 | 0.9974 | 1.10% |

**Over the 1% gate**: the slowest placement reads 1.0101.

