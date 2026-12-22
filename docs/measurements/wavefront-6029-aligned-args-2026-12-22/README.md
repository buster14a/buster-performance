# Stack arguments aligned above 16 bytes: compile time (buster#6029)

`buster-wf-cc` at `6871623` (head) against `33c9b2e` (base, its merge base), on the 9700X under its lock, 2026-12-22.
The change aligns the argument area of a call that passes a type aligned to more than 16 bytes. The question here is whether the
lowering of every other call got slower.

**Result: no difference.** Head over base is 0.9994 over seven corpora and eight placements; no corpus's mean is above 1.0003.

`sweep.txt` (`scripts/sweep.py`): `wf_bench --pair --copies 4 --reps 9`, cold processes, after-itself ratios of the
copies' means, at the guide's eight placements. Single cells reach 1.0042, inside the 0.7% to 2.4% by which base's own
four copies differ at one placement.

`counts.txt` (`scripts/counts.sh`): user instructions, mispredicts and cycles, `perf stat -r 15`, placement 0, one file an arm, and
the first 16 digits of the objects' SHA-256. Instructions grow by 0.001% (Lua) to 0.026% (`lnk.c`).

| | instructions, head over base | objects |
| --- | --- | --- |
| `sqlite3.c` | +0.004% | the same |
| `shell.c` | +0.010% | the same |
| `radbin_main.c` | +0.020% | differ |
| `lnk.c` | +0.026% | differ |
| Lua, 33 units | +0.001% | the same |
| musl, 1,336 units | +0.007% | the same |
| `raddbg_main.c` | +0.013% | differ |

RAD's objects differ because its AVX2 and AVX-512 string functions pass `__m256i` and `__m512i` by value: their calls now align
the area. (`lnk.c` also contains `__TIME__`.)

**Placements.** `wf_bench --check-placements` (`build.log`) passes for each arm: 8 distinct addresses for all 7 functions. It
exits 1 for the pair, because the two warm functions `wf_handle_directive` and `wf_warp_inactive_if` are 448 bytes further on
in head at each pad (more cold code before them). The five hot functions are at the same addresses in both arms.

`scripts/build.sh` builds both arms with the staged Clang 23.1.4 and each tree's own `drivers.flags`; `sums` has the drivers'
SHA-256. `pairs/` has every sample.
