# Wavefront: character constants in macro arguments, and the token matrix (buster#5895)

Main `229bb5280` against the fix, buster `d16a274`, before it was merged with a newer main.

- **Host:** Ryzen 7 9700X (`benchpress`), under `exclusive.sh`, one hold of 40 s, pinned to CPU 2.
- **Binaries:** built in a cloud container with clang 23.1.8 (not the pinned 23.1.4), both arms with the `buster-wf-cc` flags of
  `docs/commands/wavefront.md` and `-DBUSTER_WF_HOT_PAD_BYTES=N`. `hashes.txt` has their SHA-256.
  `wf_bench --check-placements` passed for both sets, and at each placement its five hot symbols have the same page
  offsets in both arms.
- **Run:** `gate.sh`: `wf_bench --pair --reps 25 --copies 4`, arms main, head and main-again (the A/A control).

Means of the copies' after-itself medians; ratios are to main:

| Unit | Placement | main | head | main again | main's copy spread |
| --- | --- | --- | --- | --- | --- |
| `sqlite3.c` | p0 | 9.203 ms | 0.9960 | 0.9985 | 0.65% |
| `sqlite3.c` | p16 | 9.184 ms | 1.0015 | 1.0006 | 0.40% |
| `sqlite3.c` | p32 | 9.205 ms | 0.9995 | 0.9998 | 1.13% |
| `sqlite3.c` | p48 | 9.157 ms | 1.0021 | 1.0016 | 0.27% |
| `sqlite3.c` | p1040 | 9.201 ms | 1.0012 | 1.0010 | 0.37% |
| `shell.c` | p0 | 3.352 ms | 0.9973 | 1.0004 | 0.15% |
| `shell.c` | p16 | 3.329 ms | 1.0005 | 1.0020 | 0.10% |
| `shell.c` | p32 | 3.344 ms | 1.0011 | 0.9998 | 0.40% |
| `shell.c` | p48 | 3.336 ms | 1.0023 | 1.0007 | 0.19% |
| `shell.c` | p1040 | 3.332 ms | 1.0022 | 1.0032 | 0.26% |

Mean over the placements: `sqlite3.c` 1.0001 (control 1.0003), `shell.c` 1.0007 (control 1.0012). The largest is 1.0023.

| Unit | Counter (`perf stat -r 10`, p0) | main | head |
| --- | --- | --- | --- |
| `sqlite3.c` | `instructions:u` | 104,010,240 | 104,013,252 (+0.003%) |
| `sqlite3.c` | `branch-misses:u` | 656,942 | 658,285 |
| `shell.c` | `instructions:u` | 36,165,278 | 36,167,668 (+0.007%) |
| `shell.c` | `branch-misses:u` | 216,615 | 216,453 |

Text grows by 64 bytes. Both arms' objects are identical in every run.

## Correctness, in the container

- **`objs.sh`:** 1,722 objects of SQLite, Lua, musl and c-testsuite are byte-identical between main and the fix.
  Another 60 musl units are refused by both with the same message.
- **The matrix** (`tools/wavefront/wf_pptok.c` in buster): 100 spellings in 30 places, 3,000 cells, 0.7 to 1 s on 4 CPUs.
  The fix has 0 unlisted wrong cells, and main has 276. `matrix.py` is the first throwaway version.
- **`fuzz.py`:** random character constants with splices, in 15 places, against clang and gcc. Seeds 2 and 3, 3,000
  programs each: main differs from clang on 1,086 and 1,065, the fix on about 310 each. No program that main had right
  is wrong with the fix. All but 10 of the fix's differences are a space beside a character constant (buster#5893).
- **`mutants.sh`:** one fault planted for each of the fix's eight guards. The matrix or `values/check.sh` fails on each
  (`mutants.txt`).
- **`wf_fuzz`** (ASan, UBSan, label check): CI's 10,000 runs, and 1,560,532 runs seeded with the matrix's units, clean.

## The PR's exact head

Main `7407a4002` against the PR's head `70f2050a4` (`exact-head/`), the same script and flags. The PR's last commit,
`c4d3adb43`, changes no compiler source.

| Unit | Placement | main | head | main again | main's copy spread |
| --- | --- | --- | --- | --- | --- |
| `sqlite3.c` | p0 | 9.176 ms | 1.0030 | 1.0012 | 0.13% |
| `sqlite3.c` | p16 | 9.162 ms | 1.0102 | 1.0015 | 0.27% |
| `sqlite3.c` | p32 | 9.226 ms | 0.9977 | 1.0054 | 0.24% |
| `sqlite3.c` | p48 | 9.160 ms | 1.0012 | 1.0017 | 0.35% |
| `sqlite3.c` | p1040 | 9.176 ms | 1.0032 | 1.0000 | 0.32% |
| `shell.c` | p0 | 3.341 ms | 1.0053 | 1.0044 | 0.21% |
| `shell.c` | p16 | 3.351 ms | 0.9998 | 0.9987 | 1.52% |
| `shell.c` | p32 | 3.345 ms | 0.9984 | 0.9978 | 1.16% |
| `shell.c` | p48 | 3.336 ms | 1.0019 | 1.0008 | 0.70% |
| `shell.c` | p1040 | 3.334 ms | 1.0040 | 1.0024 | 0.15% |

Mean over the placements: `sqlite3.c` 1.0031 (control 1.0020), `shell.c` 1.0019 (control 1.0008). User instructions:
`sqlite3.c` 104,049,232 to 104,052,327 (+0.003%), `shell.c` 36,170,073 to 36,172,504 (+0.007%).

**`sqlite3.c` at p16 reads 1.0102**, over 1%. It comes from one of head's four copies, at 1.0383 of main's mean; the
others read 1.0034, 0.9993 and 1.0000. A second run with 8 copies an arm (`gate16.log`) reads 1.0051: six copies are
between 0.9984 and 1.0011, and two read 1.0318 and 1.0135. A copy keeps its figure from round to round, so this is the
effect of the file's page-cache frames (buster#5789), not of the code. Head had more slow copies at p16 than main did
(3 of 12, against 1 of 24 in main's two arms), and the runs don't say why. p16 is a test placement; the shipping layout
is p0.
