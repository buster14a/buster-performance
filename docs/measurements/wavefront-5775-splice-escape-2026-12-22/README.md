# Wavefront: a splice inside a string's escape (buster#5775, PR buster#5890)

Main `8ec854e` against the PR's head `9aa83dde0eda97488e0d29ec679068d6d155cd56`.

- **Host:** Ryzen 7 9700X (`benchpress`), under `exclusive.sh`, one hold per source file, pinned to CPU 2.
- **Binaries:** built in a cloud container with buster's pinned clang 23.1.4 and the `buster-wf-cc` flags of
  `docs/commands/wavefront.md`, with `-DBUSTER_WF_HOT_PAD_BYTES=N` and `wf_pad.o` (`-DWF_PAD_BYTES=N`) linked first.
  `hashes.txt` has their SHA-256; `wf_bench --check-placements` passed for both sets.
- **Run:** `gate.sh`: `wf_bench --pair --reps 25 --copies 4`, arms main, head and main-again (the A/A control).

Mean of the copies' after-itself medians; ratios are to main:

| Unit | Placement | main | head | main again | main's copy spread |
| --- | --- | --- | --- | --- | --- |
| sqlite3.c | p0 | 9.150 ms | 1.0037 | 0.9999 | 0.10% |
| sqlite3.c | p16 | 9.161 ms | 0.9990 | 1.0006 | 0.57% |
| sqlite3.c | p32 | 9.139 ms | 1.0025 | 1.0011 | 0.20% |
| sqlite3.c | p48 | 9.127 ms | 0.9996 | 0.9995 | 0.15% |
| sqlite3.c | p1040 | 9.182 ms | 1.0029 | 0.9996 | 0.45% |
| shell.c | p0 | 3.335 ms | 1.0036 | 1.0021 | 0.16% |
| shell.c | p16 | 3.329 ms | 1.0035 | 1.0011 | 0.48% |
| shell.c | p32 | 3.342 ms | 1.0016 | 1.0002 | 0.28% |
| shell.c | p48 | 3.327 ms | 1.0045 | 1.0030 | 0.14% |
| shell.c | p1040 | 3.334 ms | 1.0050 | 1.0020 | 0.19% |

Mean over the placements: `sqlite3.c` 1.0015 (control 1.0001), `shell.c` 1.0036 (control 1.0017). The after-other
medians in the logs depend on the arm's place in the turn: on `shell.c` p0 the control itself reads 1.0156 there and
head 1.0182, so the table uses the after-itself ones.

Both arms' objects are identical in every run. `objs.sh` compiles the SQLite, Lua, musl and c-testsuite objects compared
in the container (1,722, all identical; the five RAD units too). `gates.log` is `wf_gates --arch vector` on the head.
`fuzz.py` compares random spliced literals with clang (`fuzz.log`: 6,163 accepted programs, no differences).
