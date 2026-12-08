# The identifier table's growth in place on the 9700X (buster#4371)

buster#4517 grew the tape path's identifier table in place (`tape_idents_grow`, `c_tape_base.c`); its own numbers were
from a cloud VM. These are the 9700X's, for three trees that differ only by #4517 and the fix that followed it:

- **before** `9a0f4667a`: main just before #4517 (with #4498's hash of names past 32 bytes).
- **after** `6cecb35aa`: #4517's merge.
- **fix** `8ab45a484`: `6cecb35aa` with `544bfe684` (branch `claude/ident-grow-branchless-4371`) picked on it.

Each tree built with `./build.sh --config Release` (the host's staged Clang 23.1.4) under the lock. Each unit: 11 rounds
of the three compilers in turn, `perf stat -e cycles:u,cycles:k,instructions:u` pinned to CPU 2 (`taskset -c 2`), one
hold of the lock a unit (`scripts/inner.sh`, `scripts/measure.sh`, `scripts/run2.sh`). Medians, in millions. Every
unit's objects are the same bytes from all three, and every unit was written by the tape path (`run2/objects.log`).
Synthetic units are the issue's shapes (`scripts/measure-run1.sh` makes them; `run2.sh` edits `measure.sh` to that run's form); the RAD Debugger's five units are the snapshot
in `3743-claude-rad/raddebugger-tape-5b0d5f6` with its `options.sh`; `sqlite3.c` is `-c -w`.

| unit | user M before | after | fix | kernel M before | after | fix | user+kernel M before | after | fix | instructions, fix |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| `enum20000` | 3.3 | 3.4 (+1.4%) | 3.3 (-0.4%) | 1.7 | 1.8 (+3.4%) | 1.8 (+0.3%) | 5.1 | 5.2 (+2.3%) | 5.1 (-0.0%) | +2.1% |
| `enum80000` | 17.0 | 18.9 (+11.1%) | 17.9 (+5.2%) | 4.0 | 3.7 (-6.7%) | 3.5 (-13.4%) | 20.9 | 22.6 (+7.9%) | 21.4 (+2.2%) | +12.0% |
| `enum160000` | 38.6 | 42.6 (+10.2%) | 40.7 (+5.3%) | 8.4 | 7.4 (-12.7%) | 6.7 (-20.8%) | 46.8 | 50.2 (+7.1%) | 47.4 (+1.1%) | +13.6% |
| `enum320000` | 88.2 | 91.2 (+3.4%) | 88.3 (+0.0%) | 19.4 | 15.7 (-18.8%) | 15.8 (-18.4%) | 108.3 | 107.1 (-1.1%) | 103.9 (-4.0%) | +14.4% |
| `enum640000` | 219.8 | 208.6 (-5.1%) | 207.3 (-5.7%) | 38.7 | 30.6 (-20.8%) | 31.0 (-19.7%) | 258.3 | 239.2 (-7.4%) | 238.4 (-7.7%) | +15.1% |
| `int80000` | 28.9 | 29.5 (+2.1%) | 28.4 (-1.8%) | 9.1 | 8.8 (-2.9%) | 8.3 (-8.1%) | 38.1 | 38.3 (+0.7%) | 36.7 (-3.6%) | +5.2% |
| `int320000` | 163.4 | 164.9 (+0.9%) | 160.7 (-1.6%) | 43.2 | 39.7 (-8.2%) | 39.7 (-8.2%) | 207.2 | 204.7 (-1.2%) | 200.3 (-3.3%) | +6.4% |
| `static80000` | 41.9 | 42.8 (+2.1%) | 41.7 (-0.3%) | 10.0 | 9.4 (-6.4%) | 9.1 (-8.6%) | 52.0 | 52.2 (+0.5%) | 50.8 (-2.2%) | +3.5% |
| `long200000` | 115.9 | 112.2 (-3.2%) | 112.9 (-2.6%) | 54.5 | 52.3 (-4.0%) | 52.1 (-4.4%) | 170.3 | 164.0 (-3.7%) | 165.2 (-3.0%) | +3.5% |
| `sqlite3` | 72.6 | 72.7 (+0.2%) | 72.9 (+0.5%) | 7.9 | 8.1 (+3.5%) | 8.0 (+1.8%) | 80.4 | 80.9 (+0.6%) | 80.9 (+0.6%) | -0.0% |
| `metagen_main` | 47.0 | 47.0 (+0.1%) | 47.1 (+0.3%) | 8.8 | 9.1 (+3.3%) | 9.1 (+3.5%) | 55.9 | 56.1 (+0.4%) | 56.2 (+0.6%) | +0.2% |
| `raddbg_server_main` | 53.9 | 53.8 (-0.1%) | 53.8 (-0.1%) | 10.4 | 10.3 (-0.7%) | 10.5 (+0.9%) | 64.2 | 64.0 (-0.3%) | 64.3 (+0.1%) | +0.1% |
| `radbin_main` | 84.6 | 84.6 (+0.0%) | 84.6 (-0.1%) | 14.0 | 14.0 (+0.0%) | 14.1 (+0.4%) | 98.6 | 98.6 (-0.1%) | 98.7 (+0.0%) | +0.1% |
| `lnk` | 104.5 | 104.5 (-0.0%) | 104.7 (+0.1%) | 15.9 | 15.8 (-0.7%) | 15.9 (-0.1%) | 120.5 | 120.5 (-0.0%) | 120.7 (+0.2%) | +0.1% |
| `raddbg_main` | 272.1 | 272.6 (+0.2%) | 273.8 (+0.6%) | 39.9 | 39.4 (-1.2%) | 39.4 (-1.3%) | 312.1 | 312.6 (+0.2%) | 313.1 (+0.3%) | +0.2% |

## What it shows

- **#4517 alone** (`run1/`, then again here as "after"): kernel cycles fell 13 to 21% from 160,000 names, as the grown
  table's new half alone is populated, but user cycles rose 10 to 11% at 80,000 to 160,000 enumerators: in total +7.9%
  and +7.1%, and -7.4% only at 640,000. At 80,000 names its branch mispredictions were 186 K for the copy's 98 K, most
  of them in `tape_idents_grow` (`prof-80000.txt`): whether a name's home was past its region's frontier is its hash's
  next bit, a branch that mispredicted on half the names; and a name of the first region staying in its own slot is as
  unpredictable.
- **The fix** reads each probed slot's id by a masked load whose mask is off for a slot past its region's frontier, the
  name's own slot and after a wrap, so that the probe has one branch a slot. Against before: -3.3% to -7.7% in user and
  kernel cycles from 320,000 enumerators and on the `int`, `static` and long-name units; +2.2% and +1.1% still at
  80,000 and 160,000 enumerators, where user cycles are 5% over the copy's with 12 to 14% more instructions.
- **Real units** grow their tables three or four times, to 131,072 slots or fewer: the five RAD units and `sqlite3.c`
  are within +0.6% in total from all three trees, inside their rounds' spread (1 to 5%). `metagen_main` and `sqlite3`
  take 0.2 to 0.3 M more kernel cycles: an in-place growth whose new part is under 2 MB is now of base pages.

`run1/` is the first run, of before and after alone. `run*/perf-*.txt` are `perf record -e cycles:u` of `enum320000`.
`run*/system.log` has the load and busiest processes before and after each unit; `run1/busy.log` the lock's wait.
`receipts.txt` has the binaries' and inputs' SHA-256 and the trees' commits.
