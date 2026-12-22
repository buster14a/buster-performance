# Results in memory aligned above 16 bytes: compile time (buster#6043)

`buster-wf-cc` at `d4e2c42` (head) against `f28430d` (base, its merge base), on the 9700X under its lock, 2026-12-22.
The change aligns the caller's temporary for a result in memory whose type asks for more than 16 bytes. The question here is
whether the lowering of every other call got slower.

**Result: no difference.** Head over base is 0.9999 over seven corpora and eight placements; no corpus's mean is above 1.0008.

`sweep.txt` (`scripts/sweep.py`): `wf_bench --pair --copies 4 --reps 9`, cold processes, after-itself ratios of the
copies' means, at the guide's eight placements. Single cells range from 0.9927 to 1.0068; base's own four copies differ by up to
0.55% (Lua) to 3.30% (SQLite) at one placement. One cell is outside its corpus's spread, Lua's 1.0062 at 528; its mean is 1.0002.

`counts.txt` (`scripts/counts.sh`): user instructions, mispredicts and cycles, `perf stat -r 15`, placement 0, one file an arm, and
the first 16 digits of the objects' SHA-256.

| | instructions, head over base | objects |
| --- | --- | --- |
| `sqlite3.c` | +0.009% | the same |
| `shell.c` | +0.026% | the same |
| `radbin_main.c` | +0.059% | differ |
| `lnk.c` | +0.064% | differ |
| Lua, 33 units | +0.002% | the same |
| musl | +0.004% | the same |
| `raddbg_main.c` | +0.048% | differ |

RAD's objects differ because its AVX2 and AVX-512 string functions return `__m256i` and `__m512i` by value: 13 functions of
each unit change size, 851 bytes of `.text` in all. (`lnk.c` also contains `__TIME__`.)

**Placements.** `wf_bench --check-placements` (`build.log`) passes for each arm: 8 distinct addresses for all 7 functions. It
exits 1 for the pair, because the two warm functions `wf_handle_directive` and `wf_warp_inactive_if` are 352 bytes further on in
head (more cold code before them). The five hot functions are at the same addresses in both arms.

`scripts/build.sh` builds both arms with the staged Clang 23.1.4 and each tree's own `drivers.flags`; `sums` has the drivers'
SHA-256. `pairs/` has every sample.
