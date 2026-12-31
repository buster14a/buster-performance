# The linker as modules, in one build (#6269, Mod 4b)

December 30, 2026. Mod 4b of [the structure](https://github.com/buster14a/buster/blob/main/docs/structure.md) turns the linker and its tests
into modules that each compile alone, and builds `buster-ld` from one file that includes them.

## Earlier qualification for [buster#7014](https://github.com/buster14a/buster/pull/7014)

The [next record](../linker-modules-6269-2026-12-31/README.md) covers the workflow fix and the new base after buster#7210 and buster#7209.
The receipt below applies only to the earlier queue candidate.

The [receipt](receipt.txt) covers base `9459439deaad18ab904ef396ead54a6827fd42f2` and tree `d32d3bc7c8c0fbd5f106a53bcfeccb5929c390a0`.
The measured head is [`1c26f11e4`](https://github.com/buster14a/buster/commit/1c26f11e4ba99680e87c7e38dbb6e081fc8174a1). Replaying the staged move on that base and applying the hand edits over `4a3ee5c3d` produced the same tree.
The earlier timing run stopped when buster#7205 landed. All samples below come from the new comparison `2e64526becff1e9c` on the Ryzen 7 9700X.

All seven scenarios passed the 1% gate, with no open wall times. The highest upper confidence bound was +0.86% for the shared-header edit. Clean Release needed ten rounds and the other six scenarios needed five each.

| Build | Wall base (s) | Head (s) | Wall change (95% CI) | CPU base (s) | Head (s) | CPU change (95% CI) | Rounds | Verdict |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | --- |
| Clean, Release | 29.18 | 28.62 | -1.86% (-3.89 to +0.17) | 182.6 | 140.9 | -22.81% (-23.14 to -22.49) | 10 | passes |
| Clean, Develop | 26.80 | 26.40 | -1.49% (-2.92 to -0.07) | 100.3 | 83.1 | -17.20% (-17.65 to -16.75) | 5 | passes |
| A declaration in the shared header | 26.03 | 26.10 | +0.26% (-0.33 to +0.86) | 64.9 | 64.2 | -1.02% (-1.10 to -0.94) | 5 | passes |
| A declaration beside the system's headers | 25.98 | 0.77 | -97.04% (-97.07 to -97.02) | 64.9 | 4.7 | -92.70% (-92.74 to -92.66) | 5 | passes |
| A declaration beside the arena's | 1.95 | 0.58 | -70.29% (-70.42 to -70.16) | 5.7 | 4.2 | -26.71% (-27.03 to -26.40) | 5 | passes |
| A function of the linker | 4.01 | 0.87 | -78.29% (-78.37 to -78.22) | 11.0 | 0.9 | -91.71% (-91.73 to -91.70) | 5 | passes |
| A function of the C compiler | 25.80 | 25.90 | +0.38% (+0.13 to +0.62) | 58.0 | 58.0 | +0.03% (-0.11 to +0.18) | 5 | passes |

[The harness report](times.report) gives wall and CPU means in seconds and the 95% intervals for the change relative to the base.
[Build inputs and samples](build-times/) include the manifest, revisions, host, log and each raw timing file. To reproduce the comparison, follow
[Comparing build times](https://github.com/buster14a/buster/blob/1c26f11e4ba99680e87c7e38dbb6e081fc8174a1/docs/commands/build.md#comparing-build-times)
with the revisions above and `BUSTER_TIMES_BASE=9459439deaad18ab904ef396ead54a6827fd42f2`.

[The receipt check](finish/checks/receipt-check.txt) covers all 131 results. The seven other reports in this directory record the following checks.

- [Move](move.report) and [second application](again.report) found nothing left to move.
- [Strict comparison](code.report) found identical machine code and unchanged function addresses in five programs. Four files were identical. The file hash of `buster-ld` changed. All [33 hot functions](hot.report) kept their addresses.
- All [16 object comparisons](objects.report) passed with both driver pairs from the same `same-code` build. The inventory contained 1,927 units at each of `-O0` and `-O2`. The [C++ comparison](cxx.report) matched 38 results.
- All [30 linked files](linked.report) matched across ten inputs and three invocation modes. The daemon comparison ran with local Unix sockets available.

[Local checks](finish/checks/local.txt) account for 7,363 definitions and include the [221 files](finish/checks/standalone-files.txt) checked individually.
Develop and Release each passed 19 groups on `9c50c6112`. AddressSanitizer, ThreadSanitizer and MemorySanitizer each passed all 18 applicable groups, with the own-linker group skipped by the inventory.
After buster#7205, all five build configurations had zero files to compile. The SHA-256 hashes of all ten tested executables stayed the same.
[Six open branches](finish/checks/open.txt) gave the two previously known exceptions described below for buster#6915 and buster#6684.

## Earlier measurements

- **Trees:** `main` at `9a3377c2f`, which has the tool (buster#7011), against `2f5cf7611`, where the move is `618145391`. `ee44327da` came
  after that, for the sanitizer builds alone: `same-code --strict` finds the same code for it too (in the container).
- **Tools:** the pinned clang 23.1.4, on the 9700X (glibc 2.44, 8 cores, under its lock) and in a container with 4 CPUs (glibc 2.39).
- **Once more on `main` at `2b3f55126`,** which has #7003 and #6990, a change of the linker. The list that buster#7011 had brought covers it, and the
  move made with it is `4a3ee5c3d`, the head `1872dea53`. Checked again for this pair, in the container: the code of all five programs (the same), the
  account (7,363 definitions, 0 differences), each of the 221 files alone, all tests in Develop and Release, the 30 linked files, and the open branches (seven of nine, and the same two).
- **Handoff on December 31.** [The two scripts](finish/) reproduce the move and the local reports. The earlier trial on `121f20e2c` is separate from the receipt above.

## The code

| Question | Answer |
| --- | --- |
| Is it the same machine code? | All five programs, by `same-code --strict`, on the 9700X for the first pair and in the container for the second (`same-code.txt` has this one). No function has another address. Four are the same files. `buster-ld`'s file differs in names that no code reads |
| Is every definition there again? | `restructure account`: 7,352 definitions, 4,321 texts, 0 differences. 17 of them were changed by hand, each with its reason in `restructure.linker.names`. One of these ships: `foreign_open_input`, whose `#if` for the daemon has gone |
| Can the move be repeated? | `restructure apply --staged` on its parent gives the same tree, and a second time it changes nothing |
| Does the list still fit? | Made anew on this `main` (`relist.sh` of [its record](../linker-names-6269-2026-12-30/README.md)), it is the committed one |
| Does each file compile alone? | 221 files, with `-Wall -Werror -Wmissing-prototypes`, for the headers of glibc 2.39, 2.43 (CI) and 2.44 (the 9700X) |

**The six benchmarks** (`benchmarks.txt`): four have the same code. The other two differ, but not in what they time:

- `benchmark-foreign` has the question for the daemon now, once for each input file: 14 instructions of the 16,016 of its lane function.
- `benchmark-floors` no longer holds the tests of its input, so one helper has a single caller and is inlined. The rest of its code differs in registers alone.

**They also measure the same** (`benchmarks-timed.txt`, on the 9700X, asked for in the review of buster#7014): both were run from `main`'s build and from 4b's in turn (`pair.sh`:
base, head, head, base), and `pairs.py` compares each figure.

| Benchmark | Figures | 4b over `main`, mean | `main` against itself, median |
| --- | ---: | ---: | ---: |
| `benchmark-foreign`, 3 rounds | 54 | 1.003 | 0.8% |
| `benchmark-floors`: files | 18 | 1.000 | 0.6% |
| threads | 60 | 1.000 | 0.9% |
| memory | 18 | 1.002 | 0.4% |
| calls | 8 | 0.998 | 0.0% |
| teardown | 6 | 0.972 | 2.4% |

The smallest program of `foreign` takes 113.9 us and not 111.9, all of it where the archives' indices are mapped. In the teardown, the two figures for 64 MB are 8% lower for 4b, where `main`'s own runs
differ by 5% and 18%. The other four are within 0.6%.

## The build

| Question | Answer |
| --- | --- |
| `-O1` or `-O3` for Develop? | `-O1`. On the 9700X all 19 groups of tests take 76.3 s and 156.4 s of CPU time at `-O1`, and 76.3 s and 157.2 s at `-O3`, each in a fresh tree. A second run takes 57.6 s at both, with 99.1 s and 99.3 s of CPU time (`tests4b.sh`) |
| And for the sanitizers? | In the container `-O1` builds in 16, 9 and 20 s (ASan, TSan, MSan) and not in 30, 14 and 41 s. The tests need 227, 339 and 230 s of CPU time and not 269, 347 and 286 s. All pass. CI follows in Mod 4c |
| Does the build notice what it should? | Ten faults planted in it, one at a time, and each is found (`mutate4b.sh`): missing dependencies, a precompiled header that isn't one, tests that are optimized, a text written anew each time, `--unity` ignored under a sanitizer, a test file left out or doubled |
| Does an editor read the files? | clangd 18.1.3 on 232 files: no error, but for a CPU feature in two tests that it doesn't know. The jump from `driver.c` to `foreign_arguments` ends in `resolve.c` (`jump.py`) |

**The jump needed a line in `.clangd`.** At first it ended at the declaration. clangd's index had `buster-ld`'s one file too, where each function is
`internal_linkage`, and so another function than the one that the header declares. `src/buster/unity/` isn't indexed any more.

## The tests

`correctness.tests` in full, on the 9700X (`g4b.sh`):

| Build | Result |
| --- | --- |
| Develop, Release | 19 of 19 groups pass, in 76 s and 58 s |
| MSan | 18 pass. One is skipped there, as in CI: Buster's own linker isn't built with a sanitizer. CI's last step finds no report |
| ASan with UBSan, TSan | All but `exit_helper_pages`, which fails on `main` as well (`main-asan.sh`). No report |

**`exit_helper_pages`** asks whether a read of a page that a huge page maps takes fewer than 128 ticks. The function that takes the time was instrumented:
it first read the sanitizer's shadow of the page, which faulted, and that took 608 to 3,344 ticks. `ee44327da` keeps the sanitizers out of it, and
then the test passes three times of three with each sanitizer. CI doesn't see the failure: "the kernel refused to collapse it", says its log about the test's file.

In the container all 18 groups pass with each of the three sanitizers.

**One fault passed all of this and failed in CI:** `check-call-graph` needs Develop's precompiled headers, and with only Release built nothing made them. In each of the trees above
Develop had been built too. buster's `e169d7cc0` fixes the rule and has the build's regressions ask for it. The whole row passes in a fresh tree with Release alone since then (9700X).

**Each suite has as many checks as on `main`** (`checks.txt`, Release on the 9700X on both sides, `main-row.sh`), but for `test-lanes`: 240 and not 263. The 20
checks that compared `build/compiler`'s four units with each other are gone with the units, and so are the three about its start page.

`wf_gates --only build,self` passes there too, with the new `buster-ld` as linker.

## Branches over the move

`open.sh` brings each open pull request that touches these files over in two ways, which have to give the same tree (`open.txt`). Nine of eleven do,
or have exactly the conflicts that they have with `main` already. The other two:

- buster#6915 gets one conflict more, in `modules.txt`.
- buster#6684 includes a new file of tests, `tests/linker/options.c`, in a unit that has gone. Whoever brings it over says where it belongs.

