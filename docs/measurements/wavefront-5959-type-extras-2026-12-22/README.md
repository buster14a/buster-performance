# Wavefront: type extras by pointer level (buster#5959)

`_Generic` lost qualifiers behind a pointer and `signed char` and `long long` there. buster PR #6007 widens a name's type
extras from 8 to 16 bits, with a `const` and a `volatile` bit for each pointer level, and gives parameters theirs. This is
on the declaration paths every compile takes, so it was swept for time.

## Time

Ryzen 7 9700X, clang 23.1.4, base buster `ea3d7a22` (main), head `d00a0569`. Cold `buster-wf-cc` processes, `wf_bench --pair
--copies 4 --reps 9` at the guide's eight placements (`BUSTER_WF_HOT_PAD_BYTES` and `wf_pad.o` alike), head over base after
a run of the same file; `wf_bench --check-placements` found eight distinct ones an arm. Table: `sweep.txt`. Mean 0.9962; the
slowest of the 56 cells is 1.0010 (`radbin`, pad 528). The raw samples are in `pad_N.tar.xz`; `scripts/tab.py PAD...` makes
the table from them.

The PR's later commits up to `fa4fbb79` leave `buster-wf-cc` byte-identical.

`main` then changed `floor` and `ceil` in the engine. The merged head `4c87360c` against that `main` (`f0232f88`) at pads 0 and
1056: `merged.txt`, `pad_0m.tar.xz`, `pad_1056m.tar.xz`; mean 0.9957, slowest cell 1.0007 (`lnk`, pad 0).

## Correctness

`scripts/gen.py SEED N` writes a C file that crosses 50 ways to declare or compute a value with random qualified types and
asks `_Generic` for the type and its near neighbours. `scripts/run.sh "DRIVER" "1 2 3" 1500` compares it with clang:

| driver | checks | wrong, base | wrong, head |
| --- | ---: | ---: | ---: |
| `buster-wf-cc` | 31,997 | 18,081 | 84 |
| `buster-wf-opt --wf-opt -O2` | 31,997 | 18,215 | 0 |

The 84 are block-scope `T (x) = 0;` (buster#5835).
