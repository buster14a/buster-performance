# Reading volatile objects whose value nobody uses (buster#6230, PR buster#6393)

`wf_bench --sweep` of three versions of the change on the AMD Ryzen 7 9700X. Each directory has the raw samples, the binaries' hashes, the
machine's state and `table.md`; the samples of `first/` and `second/` are archived (`ARCHIVED.tsv` says how to get them). `ratios.py RAW_DIR` makes the tables of `first/` and `second/`, whose four sweeps were stopped early, both of
`buster-wf-cc` while they timed slow cells again. On a finished sweep its cells and means are those of `wf_bench --sweep report`.

## `final/`: `32393ce2d` over `a66fc54d3`

`buster-wf-cc`, head `32393ce2d` over its base `a66fc54d3` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `c079b9e1f61c20b9`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 1.0018 | 1.0026 | 1.0055 | 0.9963 | 1.0041 | 0.9980 | 1.0009 | 1.0004 | **1.0012** | 1.0055 | 1.0013 | 1.60% |
| shell | 0.9990 | 1.0059 | 1.0036 | 1.0008 | 1.0003 | 0.9958 | 0.9985 | 1.0009 | **1.0006** | 1.0059 | 1.0012 | 1.41% |
| lua33 | 1.0092 | 1.0077 | 1.0040 | 0.9946 | 0.9967 | 0.9931 | 0.9958 | 1.0024 | **1.0004** | 1.0092 | 1.0007 | 0.74% |
| raddbg | 1.0051 | 1.0026 | 1.0039 | 1.0031 | 1.0064 | 1.0036 | 1.0006 | 0.9981 | **1.0029** | 1.0064 | 1.0000 | 0.39% |

Within the 1% gate: the slowest placement reads 1.0092.

`buster-wf-opt -O2`, head `32393ce2d` over its base `a66fc54d3` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `c51ac8e41939a288`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 0.9991 | 0.9984 | 0.9996 | 0.9975 | 1.0007 | 1.0050 | 0.9995 | 1.0011 | **1.0001** | 1.0050 | 0.9997 | 0.47% |
| shell | 0.9990 | 0.9975 | 0.9996 | 0.9972 | 1.0030 | 0.9999 | 1.0003 | 0.9993 | **0.9995** | 1.0030 | 1.0021 | 0.64% |
| lua33 | 1.0010 | 1.0008 | 1.0022 | 1.0025 | 1.0020 | 0.9991 | 1.0003 | 1.0001 | **1.0010** | 1.0025 | 0.9997 | 0.65% |
| raddbg | 1.0024 | 0.9984 | 1.0013 | 0.9985 | 1.0029 | 1.0027 | 1.0028 | 1.0009 | **1.0012** | 1.0029 | 1.0005 | 0.70% |

Within the 1% gate: the slowest placement reads 1.0050.

## `second/`: `9f50c9321` over `f9a9778c4`

One vector look at the tokens answers for a plain assignment or call that nobody uses. `buster-wf-cc`, one cell of `lua33` over 1%:

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again, furthest | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 1.0052 | 1.0024 | 1.0001 | 1.0024 | 1.0001 | 1.0028 | 1.0068 | 1.0013 | **1.0026** | 1.0068 | 0.9965 | 0.73% |
| shell | 1.0015 | 1.0021 | 1.0039 | 1.0021 | 1.0036 | 1.0053 | 1.0095 | 1.0097 | **1.0047** | 1.0097 | 1.0080 | 1.60% |
| lua33 | 1.0007 | 1.0052 | 0.9996 | 1.0009 | 1.0131 | 1.0087 | 1.0088 | 1.0037 | **1.0051** | 1.0131 | 1.0082 | 1.51% |
| raddbg | 1.0057 | 1.0020 | 1.0056 | 1.0096 | 1.0041 | 1.0056 | 1.0059 | 1.0039 | **1.0053** | 1.0096 | 0.9955 | 1.25% |

`buster-wf-opt -O2`, stopped after two placements, since a newer version was ready:

| corpus | p0 | p528 | mean | slowest | main again, furthest | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 0.9996 | 1.0002 | **0.9999** | 1.0002 | 0.9959 | 0.65% |
| shell | 1.0031 | 1.0023 | **1.0027** | 1.0031 | 1.0012 | 0.35% |
| lua33 | 1.0067 | 0.9996 | **1.0031** | 1.0067 | 0.9966 | 0.62% |
| raddbg | 1.0019 | 0.9993 | **1.0006** | 1.0019 | 0.9991 | 0.37% |

## `first/`: the full question for every such place

`buster-wf-cc`, `a7ef75a` over `ce8d26e`: over the gate on `raddbg`, whose compile asked the typer about 5,800 places. The sweep was stopped
while it timed the slow cells again.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again, furthest | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 1.0024 | 1.0011 | 1.0009 | 1.0044 | 0.9961 | 1.0120 | 1.0070 | 1.0037 | **1.0034** | 1.0120 | 1.0046 | 0.91% |
| shell | 1.0049 | 1.0016 | 0.9994 | 1.0024 | 1.0054 | 1.0058 | 0.9998 | 1.0053 | **1.0031** | 1.0058 | 1.0057 | 0.90% |
| lua33 | 1.0039 | 1.0070 | 0.9954 | 0.9990 | 1.0098 | 1.0100 | 1.0044 | 1.0058 | **1.0044** | 1.0100 | 1.0062 | 0.81% |
| raddbg | 1.0094 | 1.0083 | 1.0083 | 1.0111 | 1.0070 | 1.0073 | 1.0129 | 1.0091 | **1.0092** | 1.0129 | 0.9976 | 0.48% |

`buster-wf-opt -O2`, `430838911` over `4250b4c7c`, stopped after four placements:

| corpus | p0 | p528 | p1056 | p1584 | mean | slowest | main again, furthest | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 1.0025 | 1.0084 | 0.9959 | 1.0015 | **1.0020** | 1.0084 | 1.0022 | 0.52% |
| shell | 1.0006 | 1.0079 | 0.9966 | 1.0019 | **1.0017** | 1.0079 | 1.0037 | 0.74% |
