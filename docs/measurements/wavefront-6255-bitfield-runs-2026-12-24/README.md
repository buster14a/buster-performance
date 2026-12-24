# Bit-field accesses that stay inside their run (buster#6255, buster#6394)

A store to a bit-field took its declared type's whole unit, with other members in it. The fix gives a field whose unit leaves
its run of bit-fields an access of fewer bytes. Timed as `d99868237` over `ce8d26ea8`, before `main` with buster#6395 came
in; the change's own lines in `src/` are the same in the merged head `138eba594`.

- **Compile time** on the 9700X (`wf_bench --sweep`): [`buster-wf-cc`](cc/table.md), [`buster-wf-opt -O2`](opt/table.md). Both are within the 1%
  gate: means of 1.0003 to 1.0018, slowest placement 1.0098. Raw rows are in `cc/raw` and `opt/raw`.
- **Generated code:** SQLite's shell (`sqlite3.c` and `shell.c` of the frozen corpus, `-DSQLITE_THREADSAFE=0
  -DSQLITE_OMIT_LOAD_EXTENSION`), compiled by both builds, linked statically by clang and run on `generated/scripts/w.sql` with
  the database in memory. User cycles, CPU 2, base head head base. The outputs are the same.
  - `generated/one-placement.csv` (`rt.sh 10`: round, build, level, cycles, instructions): `-O0` 0.999, `-O2` 1.025 in every round.
  - `generated/sixteen-placements.csv` (`rt2.sh`: round, place, build, cycles, instructions, mispredicts,
    `ls_bad_status2.stli_other`), `-O2` only: 1.0021 with a standard error of 0.0020, from 0.981 to 1.014; the
    loads that waited for a store 0.999. [By place](generated/table.md).
  - **So the 1.025 was one placement of each build.** The changed accesses aren't in the work per row, but `sqlite3VdbeExec` (49 KB)
    became 2 bytes shorter, and what follows in it moved. Pads of a multiple of 16 bytes can't average that out, so the objects' `.text` got
    alignment 1 (`objcopy --set-section-alignment .text=1`) behind a pad of 531 * place + 1 bytes. One build alone spreads by 4.0% to 4.5%
    over the 16 places.
  - Binaries of the first run: `generated/binaries.sha256`.
- **Correctness scripts** (`correctness/`): `fuzz.py` writes random records with bit-fields and a harness that puts the members beside a run on
  pages without access, and `fz.sh` compares both drivers with clang. `faults.py` and `faults2.py` plant faults in the encoding, the layout and both
  lowerings, for `buster-wf --test` and `wf_opt_b1_test`. The scripts have the session's paths.
