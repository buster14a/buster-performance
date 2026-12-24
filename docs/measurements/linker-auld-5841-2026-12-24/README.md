# auld against buster-ld (buster#5841), 2026-12-24

[auld](https://github.com/MaskRay/auld) is an ELF linker made from lld's source, whose output its author gives as byte-identical to lld's. This times it
beside `buster-ld`, wild 0.10.0, mold 3.0.0 and LLD 23.1.1 on the Ryzen 7 9700X, every run under `exclusive.sh`.

## Result

- **One thread: buster-ld is ahead on all nine inputs,** 1.11x to 2.61x, geometric mean 1.78x.
- **Default threads: ahead on eight of nine,** 1.10x to 2.06x, geometric mean 1.36x over all nine. #5841 asks for 2x over the fastest other linker, and
  only the smallest input reaches it.
- **The one it loses: 128 C++ objects `-O2`.** auld takes 0.86x of our time over the last output, and 1.03x with no output there (interval 0.95 to 1.07).
- **Threads help auld more than us** on eight of the nine inputs. That C++ link gets 3.4 times as fast with auld and 2.7 times with ours.
- **Other linkers:** auld is ahead of wild on seven inputs at default threads, level on its own objects, and behind on 128 C++ objects `-g`. bald wasn't timed.

Median ms over the linker's own last output, both holds together (`tables-warm.txt` has every linker, `tables-fresh.txt` links without an output there):

| Input | buster, 1 thread | auld, 1 thread | auld/buster [95%] | buster, default | auld, default | auld/buster [95%] |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| hello, PIE | 0.661 | 1.345 | 2.03x [1.94, 2.30] | 1.015 | 2.095 | 2.06x [1.94, 2.21] |
| hello, static | 1.808 | 3.301 | 1.83x [1.77, 1.92] | 2.185 | 3.004 | 1.38x [1.33, 1.42] |
| SQLite `-O2` | 1.431 | 2.687 | 1.88x [1.82, 1.95] | 1.798 | 2.987 | 1.66x [1.59, 1.77] |
| SQLite `-O2 -g` | 2.108 | 4.453 | 2.11x [2.07, 2.19] | 2.214 | 3.519 | 1.59x [1.55, 1.66] |
| auld's own 71 objects | 3.615 | 5.243 | 1.45x [1.42, 1.47] | 3.599 | 3.955 | 1.10x [1.07, 1.13] |
| 513 C objects `-O2` | 44.125 | 68.942 | 1.56x [1.54, 1.58] | 16.303 | 18.379 | 1.13x [1.07, 1.17] |
| 513 C objects `-O2 -g` | 67.244 | 124.299 | 1.85x [1.84, 1.86] | 25.580 | 29.322 | 1.15x [1.13, 1.16] |
| 129 C++ objects `-O2` | 28.565 | 31.828 | 1.11x [1.11, 1.12] | 10.742 | 9.239 | **0.86x** [0.83, 0.92] |
| 129 C++ objects `-O2 -g` | 144.277 | 377.193 | 2.61x [2.59, 2.64] | 52.771 | 91.899 | 1.74x [1.72, 1.76] |

## Why the C++ link is lost

- **Not the number of lanes.** With 6, 7, 8, 12 and 15 lanes ours takes 10.27, 9.90, 9.68, 9.66 and 10.08 ms, auld 10.16, 9.69, 9.53, 9.22 and 9.25
  (`results/lanes/`). With 4 it's 14.21 against 12.36.
- **Our slow runs.** In the first hold auld's middle 80% of runs lie in 8.90 to 9.53 ms, ours in 10.47 to 14.92 (one copy) and 9.57 to 12.78 (the
  other); in the second auld's in 8.90 to 9.57, ours in 9.24 to 12.12 and 9.37 to 11.60. Our fastest runs are about as fast as auld's median.
- **One such run, by `--time`:** 11.63 ms where the ones around it took 8.85 to 9.30. `relocations` took 1.60 ms instead of 0.50 to 0.61 and `copies`
  0.88 instead of 0.01.
- **A guess that nothing here proves:** `lane_sync` waits for every lane, so a lane that is late holds up all of them. auld changed that on December 23: its
  main thread no longer waits for workers that haven't joined a job (auld's `2fb8218`, 5% on a clang link with one CPU busy, by its author).

## What was measured

- **auld** `7bef9212c` (2026-12-23), clang 23.1.8, its CMake `Release` flags (`-O3 -DNDEBUG`), not adapted to Zen 5. SHA-256 `bef0f4a79a758fd5...`.
- **buster-ld** `c43eb09ba`, Release for znver5, each hold with two of four copies whose code and constants lie 0, 16, 32 and 48 bytes further on. A row is the mean of
  the two copies in each round. Default options, which merge strings and pool CIEs as the others do.
- **Inputs:** the generators and sizes of `linker-comparison-2026-12-06`, compiled again with clang 23.1.8, since the earlier files were gone; so the times can't be
  compared with earlier records'. RAD Debugger's unit and buster's own objects are left out. SQLite is 3.53.2.
- **Runs:** each round has all 14 configurations in a shuffled order, one round after another in a hold, 11 to 21 rounds an input and hold, two holds over the last output and one
  without. 5,600 timed links, none failed.
- **Checks:** every linked program runs and prints the same with all five linkers, and buster's and auld's outputs are the same bytes on one thread and on many
  (`results/check.*.tsv`).
- **Work after the exit:** the last column of the `.tsv` files is how long processes that a linker left behind went on. On one thread it's up to 8.5 ms for ours and
  10.8 for auld, on the large C++ input. On default threads auld's takes 10.8 ms there and under 0.1 ms elsewhere; ours shows next to nothing, because a link on several
  lanes leaves its memory to a worker of the kernel, which this doesn't see. auld with `--no-fork` takes up to 10% longer.

## Files

`scripts/`: `lists.py` writes the link lines, `linkbench.c` times them, `group.sh` and `queue2.sh` run the holds, `lanes.sh` the thread counts, `tab.py` makes the tables.
