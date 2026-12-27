# Compiling with B1 self tail recursion elimination

[Buster #6538](https://github.com/buster14a/buster/issues/6538) covers two kinds of tail call. This run measures the compile-time cost of adding direct self-recursion elimination to `buster-opt -O2`. Sibling calls are outside this change. Generated-program execution time is outside this measurement.

The merge base is [`c4efa31fbafa`](https://github.com/buster14a/buster/commit/c4efa31fbafa80f047b41b40a0d2695668488332). The measured compiler is [`a458bc71ef14`](https://github.com/buster14a/buster/commit/a458bc71ef148634e1543ca4f7bfef6e2a61b96c). The tests, documentation and module list added afterwards leave the driver's source unchanged. See [revisions](revisions) for the commits and trees.

## Result

All 64 head/main compile-time ratios passed the 1% gate on the first run. The largest was **1.0058** for SQLite at p1056 (+0.58%). The eight corpus means ranged from 0.9995 to 1.0032. No cell needed a retest. The PR is [buster#6559](https://github.com/buster14a/buster/pull/6559) at [`5a032a78ce6e`](https://github.com/buster14a/buster/commit/5a032a78ce6eda714eb8416e9ec6ebf12dc5e1b5).

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 1.0008 (15 rounds) | 1.0034 (15 rounds) | 1.0058 (19 rounds) | 1.0041 (17 rounds) | 1.0041 (15 rounds) | 0.9987 (13 rounds) | 1.0045 (17 rounds) | 1.0042 (15 rounds) | **1.0032** | 1.0058 | 1.0002 | 0.65% |
| shell | 1.0011 (15 rounds) | 1.0037 (17 rounds) | 1.0015 (15 rounds) | 1.0047 (19 rounds) | 0.9997 (15 rounds) | 0.9991 (15 rounds) | 1.0042 (19 rounds) | 1.0029 (17 rounds) | **1.0021** | 1.0047 | 0.9994 | 1.00% |
| lua33 | 1.0018 (15 rounds) | 1.0005 (15 rounds) | 1.0017 (15 rounds) | 1.0055 (17 rounds) | 1.0012 (15 rounds) | 0.9996 (15 rounds) | 1.0023 (15 rounds) | 1.0016 (15 rounds) | **1.0018** | 1.0055 | 1.0001 | 0.47% |
| musl1336 | 0.9972 (17 rounds) | 0.9991 (17 rounds) | 1.0018 (17 rounds) | 1.0001 (17 rounds) | 0.9956 (17 rounds) | 0.9970 (17 rounds) | 0.9996 (17 rounds) | 1.0053 (21 rounds) | **0.9995** | 1.0053 | 1.0006 | 1.60% |
| ctest220 | 1.0021 (17 rounds) | 1.0024 (19 rounds) | 1.0001 (19 rounds) | 1.0035 (19 rounds) | 0.9988 (17 rounds) | 0.9989 (19 rounds) | 0.9979 (19 rounds) | 1.0052 (21 rounds) | **1.0011** | 1.0052 | 1.0009 | 1.46% |
| raddbg | 0.9976 (15 rounds) | 1.0000 (15 rounds) | 1.0034 (15 rounds) | 0.9975 (15 rounds) | 1.0002 (15 rounds) | 0.9973 (15 rounds) | 1.0015 (15 rounds) | 1.0024 (15 rounds) | **1.0000** | 1.0034 | 1.0009 | 1.28% |
| radbin | 0.9987 (19 rounds) | 0.9959 (19 rounds) | 1.0016 (15 rounds) | 1.0026 (19 rounds) | 1.0015 (15 rounds) | 0.9938 (17 rounds) | 1.0015 (15 rounds) | 1.0028 (17 rounds) | **0.9998** | 1.0028 | 1.0003 | 0.50% |
| lnk | 0.9977 (15 rounds) | 0.9975 (15 rounds) | 1.0020 (15 rounds) | 0.9990 (15 rounds) | 1.0011 (15 rounds) | 0.9977 (15 rounds) | 1.0018 (15 rounds) | 1.0025 (15 rounds) | **0.9999** | 1.0025 | 0.9999 | 1.83% |

## Method

The standard `wf_bench --sweep` run uses Clang 23.1.4 and each revision's `buster-opt` driver flags for the Zen 5 host. On benchpress, a Ryzen 7 9700X, the controller uses CPU 2 under `exclusive.sh`. Each pad has a separate baseline and change. A round runs main, head, head and main with two copies per arm. The gate uses the slowest head/main ratio. A first pass over 1.01 is retested with eight copies per build. The [timing guide](https://github.com/buster14a/buster/blob/a458bc71ef148634e1543ca4f7bfef6e2a61b96c/docs/commands/wavefront-timing.md) describes the early finish bounds and controls.

```sh
clang -O2 src/buster/tools/ci/fetch-pinned.c -o build/fetch-pinned
build/fetch-pinned wavefront /tmp/wf-inputs
clang -O2 src/buster/tools/dev/bench.c -o build/wf_bench -lm
BUSTER_SWEEP_DRIVER=buster-opt BUSTER_SWEEP_BASE=c4efa31fbafa80f047b41b40a0d2695668488332 \
  BUSTER_SWEEP_CORPORA=sqlite3,shell,lua33,musl1336,ctest220,raddbg,radbin,lnk \
  build/wf_bench --sweep build build/sweep-6538 /tmp/wf-inputs a458bc71ef148634e1543ca4f7bfef6e2a61b96c
build/wf_bench --sweep send build/sweep-6538 OWNER "Wavefront Opt self tail recursion" https://github.com/buster14a/buster/issues/6538
build/wf_bench --sweep report build/sweep-6538
```

Choose a fresh `OWNER` for a new run. The [manifest](manifest) hashes the drivers, tool and inputs. The [placement log](placements.txt), [samples](raw/), [run log](run.log) and [report](report.txt) cover all eight corpora at eight placements each.

The run log omits other sessions’ lock-holder descriptions. The samples and report are unchanged.
