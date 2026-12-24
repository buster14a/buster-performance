# Returning a small structure reads each of its bytes once (buster#6257)

[buster#6382](https://github.com/buster14a/buster/pull/6382) changes how `-O0`'s lowering loads a structure that a function
returns in `rax`, or in `rax` and `rdx`. `buster-wf-opt` compiles that code, too, for the functions that it leaves to `-O0`. These
are the 1% gate's sweeps of both drivers. The objects of `sqlite3.c` and `shell.c` are the same bytes with both compilers, so
the ratios show the compiler's own speed.

`buster-wf-cc`, head `80ff3c36b` over its base `9c22dcb85` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `6b35d382cf4d5ff6`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 0.9982 | 0.9969 | 1.0002 | 0.9994 | 0.9993 | 1.0009 | 0.9999 | 1.0011 | **0.9995** | 1.0011 | 0.9997 | 0.57% |
| shell | 0.9995 | 0.9976 | 0.9993 | 0.9993 | 0.9980 | 0.9983 | 0.9994 | 0.9981 | **0.9987** | 0.9995 | 1.0017 | 1.04% |

Within the 1% gate: the slowest placement reads 1.0011.

`buster-wf-opt -O2`, head `80ff3c36b` over its base `9c22dcb85` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `9b48efaa828905d5`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 1.0035 | 0.9995 | 0.9989 | 0.9997 | 1.0049 | 1.0026 | 0.9963 | 0.9994 | **1.0006** | 1.0049 | 0.9990 | 0.71% |
| shell | 1.0017 | 1.0003 | 0.9998 | 1.0013 | 1.0056 | 1.0037 | 0.9994 | 1.0002 | **1.0015** | 1.0056 | 0.9986 | 0.93% |

Within the 1% gate: the slowest placement reads 1.0056.

`cc/` and `opt/` each have the sweep's `manifest`, with both revisions and the hashes of the drivers and inputs, and `raw.tar.xz`, with
every sample. `wf_bench --sweep` of the pull request made them:

```sh
build/wf_bench --sweep build build/sweep-6257 /tmp/wf-inputs 80ff3c36b
BUSTER_SWEEP_DRIVER=buster-wf-opt build/wf_bench --sweep build build/sweep-6257-opt /tmp/wf-inputs 80ff3c36b
```
