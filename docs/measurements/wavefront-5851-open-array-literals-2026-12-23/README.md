# Wavefront: compound literals named by open arrays (buster#5851)

Main `9dd989d` against buster#6182's `938ff0df20`. Both compilers built from the PR's later commit `6680b497e9` are byte-identical to
these at placement 0, once stripped; the commits after `938ff0df20` change a comment, fixtures and documentation.

- **Host:** Ryzen 7 9700X (`benchpress`), under `exclusive.sh`, pinned to CPU 2.
- **Binaries:** built in a cloud container with the pinned clang 23.1.4 and the znver5 host flags (`build.sh`), then
  stripped. `hashes.txt` has their SHA-256.
- **Run:** `gate.sh`: `wf_bench --pair --reps 25 --copies 4`, arms main, head and main-again (the A/A control).

Means of the copies' after-itself medians; ratios are to main. The objects of both units are identical from both compilers.
At `buster-wf-cc`'s `sqlite3.c` p48, main's copies spread 5.37%, so that ratio is no gain: main-again reads the same.

**`buster-wf-cc`**

| Unit | Placement | main | head | main again | main's copy spread |
| --- | --- | --- | --- | --- | --- |
| `sqlite3.c` | p0 | 9.271 ms | 0.9985 | 1.0006 | 0.38% |
| `sqlite3.c` | p16 | 9.310 ms | 0.9936 | 0.9952 | 1.58% |
| `sqlite3.c` | p32 | 9.320 ms | 0.9950 | 0.9968 | 1.36% |
| `sqlite3.c` | p48 | 9.353 ms | 0.9861 | 0.9853 | 5.37% |
| `sqlite3.c` | p1040 | 9.271 ms | 1.0019 | 0.9995 | 0.20% |
| `sqlite3.c` | mean | | 0.9950 | 0.9955 | |
| `shell.c` | p0 | 3.359 ms | 1.0031 | 1.0015 | 0.39% |
| `shell.c` | p16 | 3.354 ms | 1.0022 | 1.0023 | 0.22% |
| `shell.c` | p32 | 3.365 ms | 1.0015 | 1.0005 | 0.62% |
| `shell.c` | p48 | 3.351 ms | 1.0026 | 1.0000 | 0.08% |
| `shell.c` | p1040 | 3.376 ms | 1.0045 | 0.9998 | 0.39% |
| `shell.c` | mean | | 1.0028 | 1.0008 | |

- `sqlite3.c`: `instructions:u` 104,493,707 to 104,496,414 (+0.003%), largest ratio 1.0019
- `shell.c`: `instructions:u` 36,164,061 to 36,164,991 (+0.003%), largest ratio 1.0045

**`buster-wf-opt -O2`**

| Unit | Placement | main | head | main again | main's copy spread |
| --- | --- | --- | --- | --- | --- |
| `sqlite3.c` | p0 | 46.810 ms | 1.0020 | 0.9995 | 0.57% |
| `sqlite3.c` | p16 | 46.956 ms | 0.9972 | 0.9994 | 0.90% |
| `sqlite3.c` | p32 | 46.735 ms | 1.0029 | 0.9990 | 0.47% |
| `sqlite3.c` | p48 | 46.686 ms | 1.0017 | 0.9996 | 0.43% |
| `sqlite3.c` | p1040 | 46.981 ms | 1.0076 | 1.0002 | 0.40% |
| `sqlite3.c` | mean | | 1.0023 | 0.9995 | |
| `shell.c` | p0 | 15.484 ms | 0.9994 | 0.9991 | 0.22% |
| `shell.c` | p16 | 15.479 ms | 1.0004 | 1.0009 | 0.09% |
| `shell.c` | p32 | 15.431 ms | 1.0009 | 1.0003 | 0.19% |
| `shell.c` | p48 | 15.422 ms | 1.0029 | 1.0006 | 0.44% |
| `shell.c` | p1040 | 15.509 ms | 1.0042 | 1.0010 | 0.30% |
| `shell.c` | mean | | 1.0016 | 1.0004 | |

- `sqlite3.c`: `instructions:u` 463,964,149 to 463,968,394 (+0.001%), largest ratio 1.0076
- `shell.c`: `instructions:u` 140,602,306 to 140,603,718 (+0.001%), largest ratio 1.0042
