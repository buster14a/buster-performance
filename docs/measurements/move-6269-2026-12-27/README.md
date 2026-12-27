# Mod 2's move, on the version that merges

December 27, 2026, for [buster#6543](https://github.com/buster14a/buster/pull/6543), Mod 2 of [buster#6269](https://github.com/buster14a/buster/issues/6269).

| | |
| --- | --- |
| Base | `26024aa7ff434c8013c06b9e750b89f694c0c2c9` |
| The candidate's tree | `eb5b8a3b545f670b59199ae527c2a2f4c2eac2d0` |
| The renamed parent | The base with `receipt/names.patch`, which `scripts/names.sh` makes by rule: the programs' new names in 20 lines of five files |

`receipt/` has the reports and `receipt.txt`, which `receipt check` reads. `check.txt` is what it said.

| Evidence | Result |
| --- | --- |
| Machine code of the five programs, against the renamed parent | The same, with no exception |
| Hot functions, against the base | 29 stay. 2 of `buster-cc` start 16 bytes earlier: `wf_handle_directive` and `wf_warp_inactive_if` |
| Objects of the eight corpora, at `-O0` and `-O2` | The same |
| Linked files, ten inputs in three ways | The same 30 |
| C++'s tokens and declarations | The same 38 |
| The module check | 0 problems, and no new circle or hook. It compares programs by name, so the parent's table got the three new names first (`receipt/parents-modules-renamed.txt`). A circle and a hook that were taken out of that table are found |
| `buster-cc`'s eight corpora on the 9700X | All within 1% at each of eight placements, the slowest at +0.55% |
| Build times on the 9700X | All six pass. The wall time of the clean Release build stays open after 15 rounds, so its CPU time decides, as the rule says |

**The build times,** with 95% intervals of the change:

| Build | By the clock: before, s | after, s | Change | CPU time: change | Rounds |
| --- | ---: | ---: | ---: | ---: | ---: |
| Clean, Release | 24.05 | 24.10 | +0.27% (-1.71 to +2.24) | +0.24% (-0.11 to +0.58) | 15 |
| Clean, Develop | 19.64 | 19.54 | -0.53% (-1.45 to +0.39) | -1.29% (-1.58 to -1.01) | 10 |
| A declaration in the shared header | 18.73 | 18.76 | +0.19% (-0.22 to +0.60) | +0.09% (-0.05 to +0.24) | 5 |
| A declaration beside the arena's | 4.67 | 4.30 | -7.81% (-8.04 to -7.57) | -7.30% (-7.39 to -7.20) | 5 |
| A function of the linker | 3.90 | 3.62 | -7.18% (-7.60 to -6.75) | -23.68% (-23.85 to -23.51) | 5 |
| A function of the C compiler | 18.59 | 18.61 | +0.10% (-0.14 to +0.34) | +0.02% (-0.11 to +0.14) | 5 |

## Three rounds

Each round is a version of its own, and none of its numbers counts for another. All of them have the same base.

**The first,** tree `d69f1f326069a2f46a5d1c5c37f1faef5c22cdde`, failed (`first-round/`): four of six builds were slower. A clean Develop build took 36% more CPU time. Two rules of the build know files by a part of their name:

- `presplit.c` compiles the tests' functions without the optimizer in Develop, and knew them by `_test` in the file's name. The moved tests don't have that any more, so all of them were optimized. Now a file in `src/tests/` is a test.
- `BUSTER_DEVELOP_ON_DEMAND` lists the benchmark units that Develop leaves out. The move's map had put a directory in front of two names, so both units were built.

**The second,** tree `a6d701aa81e20faee256ee17cea10363328f9ac2`, was stopped after its first samples (`second-round/`). The CPU time was back, but by the clock an edit of `import.c` took 5.2 s instead of 3.9 s, and one beside the arena 5.5 s instead of 4.7 s. `presplit` begins a file's functions in the part that the hash of its path says, and the new paths put several heavy files into one part. An edit's build waits for its largest part.

**The third** mixes a number into that hash, `--deal 90`. `scripts/deal/` has the trial: the largest part of the executable unit costs 59,978 before the move, 92,715 after it and 59,665 with 90. Over 240 numbers the best is 57,899, the median 78,019 and the worst 143,164.

**What no other check had shown:** the tests, the gates, CI and all comparisons of code passed on the first version. Only the build times found it.

## Scripts

They ran in one container, with its paths. `final.sh` makes the version from a commit of `main` (`redo.sh` with `restructure.c`, `restructure.map` and the `hand*.py`, then `commits.sh`), and builds the comparisons. `proofs.sh`, `all3.sh`, `regress.sh` and `queue2.sh` are the checks that need no 9700X. `nine.sh` uploads the comparisons, `line.sh` takes the holds there, one job in the line at a time, and `record.sh` puts all of this together.

One test of `correctness.tests` fails in that container, on the base too: `test-foreign-corpus`, with 8 of 751 checks about files that its `mold` 2.30 wrote. "Link the compiler and buster-ld with buster's own linker" runs the same test. Hosted CI passes both.
