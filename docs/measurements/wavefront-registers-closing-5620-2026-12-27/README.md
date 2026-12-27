# The register design's steps together

For [buster#5620](https://github.com/buster14a/buster/issues/5620), 27 December 2026. The [design](https://github.com/buster14a/buster/blob/main/docs/wavefront-registers.md) promises to time `main` against the same `main` without its steps, once
the last one is in.

- **With:** `045c85cb75d188cb2ddffb9374ada9a1042a6361`, `main` as #6536 made it.
- **Without:** the same commit after `git revert -m 1` of itself, which is [#6536](https://github.com/buster14a/buster/pull/6536) (step 2 and its saving for small files), and of `f85c1a247`, which is [#6485](https://github.com/buster14a/buster/pull/6485)
  (step 4). All of `src` came out without a conflict. In `tools/wavefront/wf_opt_b2_test.c` the list of tests did not: it kept those that are still there. The commit was never pushed (`aaff18e114f5a7ce848f5c72cf14ceca5aeeeaec`, tree `864336efa718a74435140c1b32a9574bca8c8570`). It passes `wf_gates --only build,opt`.
- **On both sides:** step 1, [#6448](https://github.com/buster14a/buster/pull/6448), since later changes build on it. Its own pair says 2.0% of the time that `sqlite3.c -O2` takes to compile.

## Run time

Ryzen 7 9700X, CPU 2, under the lock, four holds. Twelve builds of each kind, six runs each, arms in turn. All 2,304 runs ended with 0. The outputs are the same but for the order in which RAD's linker prints its
"File ... written" lines, and so are the files that `radlink` and `radbin` write. The scripts are those of
[step 2's record](../wavefront-opt-6075-tested-joins-2026-12-26/scripts), started by [vball4.sh](scripts/vball4.sh).

"Seeded" builds differ in placement and number of stores ([samples](raw/seeded.txt)):

| User cycles, 12 seeds | Without, M | With steps 4 and 2 |
| --- | ---: | ---: |
| arithmetic | 213 | -7.3 ±0.4 |
| calls | 129 | -4.7 ±1.2 |
| closures | 391 | -5.9 ±0.4 |
| strings | 254 | -1.6 ±0.4 |
| tables | 300 | -3.0 ±0.3 |
| **Lua, all five** | 1286 | -4.5 ±0.2 |
| **speedtest1** | 1572 | -5.0 ±0.1 |
| `radbin` | 216 | -1.5 ±0.3 |
| `radlink` | 2315 | -0.3 ±0.2 |

"Plain" builds differ only in placement ([samples](raw/plain.txt)):

| User cycles, 12 seeds | Without, M | With steps 4 and 2 |
| --- | ---: | ---: |
| arithmetic | 212 | -7.5 ±0.3 |
| calls | 120 | -1.6 ±0.3 |
| closures | 381 | -5.6 ±0.3 |
| strings | 253 | -0.4 ±0.7 |
| tables | 297 | -3.7 ±0.3 |
| **Lua, all five** | 1263 | -4.1 ±0.2 |
| **speedtest1** | 1557 | -4.9 ±0.2 |
| `radbin` | 215 | -2.2 ±0.2 |
| `radlink` | 2292 | -0.6 ±0.2 |

Instructions: Lua -5.7%, speedtest1 -5.2% and -5.3%, `radbin` -2.8% and -2.9%, `radlink` -2.4%.

**Close to the single steps' sum.** Step 4 read -5.6% and -4.8% on speedtest1 and step 2 -0.4% and -0.5%, over their own bases. For Lua they read -0.7% and +0.2%, and -3.2% and -4.1%.

## Compile time

`wf_bench --sweep`, `buster-wf-opt -O2`, eight placements, four fresh copies a build, 25 rounds, in three parts ([sweep.sh](scripts/sweep.sh), [samples, manifests and reports](sweep)). A ratio below 1 means that `main` with the steps compiles faster:

| Corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | Mean | Slowest | Base again | Copies of the base apart |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| lua33 | 0.9823 | 0.9863 | 0.9899 | 0.9884 | 0.9870 | 0.9867 | 0.9824 | 0.9828 | **0.9857** | 0.9899 | 1.0016 | 0.53% |
| ctest220 | 0.9609 | 0.9547 | 0.9707 | 0.9690 | 0.9639 | 0.9729 | 0.9619 | 0.9659 | **0.9650** | 0.9729 | 1.0047 | 2.84% |
| musl1336 | 0.9847 | 0.9825 | 0.9920 | 0.9927 | 0.9844 | 0.9901 | 0.9869 | 0.9933 | **0.9883** | 0.9933 | 0.9999 | 1.47% |
| sqlite3 | 0.9931 | 0.9957 | 0.9946 | 0.9931 | 0.9984 | 0.9946 | 0.9961 | 0.9966 | **0.9953** | 0.9984 | 0.9996 | 0.66% |
| shell | 0.9828 | 0.9868 | 0.9866 | 0.9846 | 0.9900 | 0.9891 | 0.9857 | 0.9869 | **0.9866** | 0.9900 | 1.0001 | 0.74% |
| radbin | 0.9820 | 0.9918 | 0.9884 | 0.9822 | 0.9845 | 0.9907 | 0.9843 | 0.9829 | **0.9859** | 0.9918 | 0.9999 | 0.67% |
| raddbg | 0.9948 | 1.0008 | 0.9976 | 0.9955 | 0.9978 | 0.9973 | 0.9960 | 0.9974 | **0.9972** | 1.0008 | 0.9992 | 0.55% |
| lnk | 0.9894 | 0.9952 | 0.9949 | 0.9866 | 0.9933 | 0.9955 | 0.9889 | 0.9881 | **0.9915** | 0.9955 | 1.0003 | 0.77% |

**Every corpus compiles faster with the steps,** and only one of the 64 readings is above 1 (`raddbg` at p528, 1.0008). In the sweep's manifests the head is `39fb45c46`, a local commit with exactly the files of `045c85cb7` whose parent is
the copy without the steps, so that `wf_bench` takes the two as a pair. #6536's saving for the declarations of headers is part of the difference.
