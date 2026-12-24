# Memory under a mask (buster#6125, S1's sixth pull request), 2026-12-24

The pull request ([buster#6406](https://github.com/buster14a/buster/pull/6406)) lets a mask say which lanes of a load, a store, a gather or a scatter take part in
the optimizer, `buster-wf-opt`, and adds compress and expand. No C source makes one of these operations yet, so programs get neither faster nor
slower, and what had to be measured is what the new code costs functions without them. The objects of SQLite, Lua and RAD (`radbin`, `raddbg`,
`lnk`) are byte for byte `main`'s, and so is `buster-wf-cc`.

## Compile time

`buster-wf-opt -O2`, head `10e82f0f7` over its base `9c22dcb85` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `3ad1dbda3130c593`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 1.0018 | 0.9989 | 0.9922 | 0.9964 | 0.9986 | 1.0003 | 0.9945 | 0.9998 | **0.9978** | 1.0018 | 0.9997 | 0.73% |
| lua33 | 0.9972 | 0.9979 | 1.0036 | 0.9961 | 1.0032 | 1.0032 | 1.0049 | 1.0037 | **1.0012** | 1.0049 | 0.9996 | 0.87% |
| radbin | 0.9966 | 1.0008 | 0.9956 | 0.9999 | 0.9991 | 0.9957 | 0.9977 | 1.0019 | **0.9984** | 1.0019 | 1.0001 | 0.65% |
| lnk | 0.9987 | 1.0000 | 0.9930 | 0.9982 | 1.0010 | 0.9982 | 0.9983 | 0.9992 | **0.9983** | 1.0010 | 1.0008 | 0.38% |

Within the 1% gate: the slowest placement reads 1.0049.

`ratios.txt` has the 32 ratios without rounding, from the samples by `ratios.py`. The highest is 1.004927, Lua at `p3168`.

The pull request's changes to the compiler are line for line those of the timed head. What it has beyond them is in the tests, in the reader of
the IR's text, which only tests have, and in the version of a dump. `buster-wf-opt` is the same file with and without that. `main` has had
other fixes since, which both sides have then.

## Planted mistakes

`mistakes/`: 125 mistakes in the new code, one at a time (`changes.py`), and the test that finds each (`results.tsv`, by rounds; the third
plants some of the second again, after new tests). 98 were found at once and 12 after a test or a fault for each had been added. 15 are left:

| Mistake | Why |
| --- | --- |
| `access_any_lanes` | a mask always has a mask's type, and no lanes have none, so the condition only says it more plainly |
| `t3_without_load`, `_store`, `_gather`, `_scatter`, `t3_first_list` | T3 has two lists, and either refuses such a loop. Without the row in both, a loop with a gather is taken for a scan, and the test says so |
| `lane_mask_whole_slot`, `lane_mask_moved_whole`, `pack_mask_of_8_bytes` | bits above a mask's last lane don't count, so moving more of them is right |
| `lane_constant_low_word` | a gather or a scatter has at most 16 lanes |
| `access_width_of_data` | a target with masks has the AVX-512 for every width |
| `lanes_of_whole_function` | a scatter's two rows are in one block, which the IR's verifier checks before |
| `use_of_address_stays`, `lane_constant_not_left_out` | an address that was folded isn't made even if it still counts as used, and neither is a constant mask that nothing reads |
| `frame_slot_is_an_address` | the machine interpreter has no address for a spill slot, and refuses an access to it as one to `NULL` |

Three finds were worth more than the rest:

- Nothing noticed an access to the frame that forgot the registers which the function saves below `%rbp`. No generated function with such an
  access needed one. 16 do now, and the random ones.
- A call's result that lands in its variable before a gather has read that was refused for the wrong reason: the planted mistake didn't mark the
  store as folded, as K-Match does. So nothing tested the list that the rule is about.
- The same for a gather or a scatter without its move to `k7`: the checker missed the operation, not the mask.

## The test's time in CI

`wf_opt_b2_test --exec` ran out of its 120 s in CI with the new functions, while it takes 26 s in the container. In the second run that failed,
every other part took 12 s at most, and the mistakes planted in native code didn't finish in 100. Some of these crash a function on purpose,
more of them with gathers and scatters, and GitHub's runners hand all 800 MB of such a process to a program that saves core dumps. With dumps
going to a file in the container:

| `--exec` | no dumps | with dumps |
| --- | --- | --- |
| `main`, whose mistakes crash eight functions | 23.2 s | 23.7 s |
| The pull request at first | 26.5 s | 34.1 s |
| With `prctl(PR_SET_DUMPABLE, 0)` in the child, and on all four CPUs | 14.2 s | 14.9 s |

The `opt` gate took 76 s in CI after that, and over 156 s right before. Four of the day's pull requests without the new functions needed 96 to
110.
