# Memory under a mask (buster#6125, S1's sixth pull request), 2026-12-24

The pull request ([buster#6406](https://github.com/buster14a/buster/pull/6406)) lets a mask say which lanes of a load, a store, a gather or a scatter take part in
the optimizer, `buster-wf-opt`, and adds compress and expand. No C source makes one of these operations yet, so programs get neither faster nor
slower, and what had to be measured is what the new code costs functions without them. The objects of SQLite, Lua and RAD (`radbin`, `raddbg`,
`lnk`) are byte for byte `main`'s, and so is `buster-wf-cc`.

## Compile time

`buster-wf-opt -O2`, head `10e82f0f7` over its base `9c22dcb85` on the Ryzen 7 9700X (`wf_bench --sweep`, `sweep/manifest`). **Not complete yet:**
six of the 32 cells are there, from 0.9966 to 1.0018, and the others wait for the machine. The table and the samples come with the next commit.

| | `sqlite3.c` | Lua, 33 files | `radbin_main.c` | `lnk.c` |
| --- | --- | --- | --- | --- |
| p0 | 1.0018 | 0.9972 | 0.9966 | 0.9987 |
| p528 | 0.9989 | 0.9979 | | |

The pull request's changes to the compiler are line for line those of the timed head. `main` has had other fixes since, which both sides have
then.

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
