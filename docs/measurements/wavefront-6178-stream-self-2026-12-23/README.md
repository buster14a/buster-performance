# Wavefront: streamed self references and literals' relocations (buster#6178, buster#6179)

Main `e5e2dd1544` against buster#6204's `fbd10a29a0`.

- **Host:** Ryzen 7 9700X (`benchpress`), under `exclusive.sh`, pinned to CPU 2.
- **Binaries:** built in a cloud container with the pinned clang 23.1.4 and the znver5 host flags (`build.sh`), then
  stripped. `hashes.txt` has their SHA-256.
- **Gate:** `gate.sh`: `wf_bench --pair --reps 25 --copies 4`, arms main, head and main-again (the A/A control). Means of
  the copies' after-itself medians; ratios are to main. The objects of both units are identical.
- **Sweep:** `sweep.sh`: `wf_bench --pair --reps 7` on N literals with two addresses each, `buster-wf-cc` at placement 0,
  one file an arm; medians after itself.

## Size sweep

| Literals | main | head | Ratio |
| --- | --- | --- | --- |
| 2,500 | 4.369 ms | 1.319 ms | 0.302 |
| 5,000 | 15.242 ms | 1.435 ms | 0.094 |
| 10,000 | 57.482 ms | 2.686 ms | 0.047 |
| 20,000 | 222.965 ms | 5.205 ms | 0.023 |
| 40,000 | 885.997 ms | 10.640 ms | 0.012 |

## 1% gate

**`buster-wf-cc`**

| Unit | Placement | main | head | main again | main's copy spread |
| --- | --- | --- | --- | --- | --- |
| `sqlite3.c` | p0 | 9.247 ms | 0.9994 | 1.0015 | 0.14% |
| `sqlite3.c` | p16 | 9.250 ms | 1.0007 | 0.9995 | 0.25% |
| `sqlite3.c` | p32 | 9.276 ms | 1.0020 | 0.9997 | 0.52% |
| `sqlite3.c` | p48 | 9.277 ms | 1.0007 | 1.0095 | 0.51% |
| `sqlite3.c` | p1040 | 9.318 ms | 0.9994 | 1.0021 | 0.23% |
| `sqlite3.c` | mean | | 1.0004 | 1.0025 | |
| `shell.c` | p0 | 3.365 ms | 1.0006 | 1.0043 | 0.10% |
| `shell.c` | p16 | 3.356 ms | 1.0012 | 1.0029 | 0.23% |
| `shell.c` | p32 | 3.361 ms | 1.0033 | 1.0023 | 0.22% |
| `shell.c` | p48 | 3.364 ms | 0.9994 | 0.9980 | 0.26% |
| `shell.c` | p1040 | 3.362 ms | 1.0014 | 1.0011 | 0.59% |
| `shell.c` | mean | | 1.0012 | 1.0017 | |

- `sqlite3.c`: `instructions:u` 104,682,169 to 104,685,025 (+0.003%), largest ratio 1.0020
- `shell.c`: `instructions:u` 36,250,675 to 36,251,855 (+0.003%), largest ratio 1.0033

**`buster-wf-opt -O2`**

| Unit | Placement | main | head | main again | main's copy spread |
| --- | --- | --- | --- | --- | --- |
| `sqlite3.c` | p0 | 47.054 ms | 1.0011 | 1.0025 | 0.11% |
| `sqlite3.c` | p16 | 46.816 ms | 1.0027 | 1.0016 | 0.44% |
| `sqlite3.c` | p32 | 47.054 ms | 0.9954 | 0.9979 | 0.40% |
| `sqlite3.c` | p48 | 46.748 ms | 0.9978 | 1.0001 | 0.11% |
| `sqlite3.c` | p1040 | 46.910 ms | 0.9994 | 1.0021 | 0.39% |
| `sqlite3.c` | mean | | 0.9993 | 1.0008 | |
| `shell.c` | p0 | 15.546 ms | 1.0009 | 0.9999 | 0.27% |
| `shell.c` | p16 | 15.466 ms | 1.0022 | 1.0002 | 0.19% |
| `shell.c` | p32 | 15.497 ms | 0.9979 | 0.9989 | 0.45% |
| `shell.c` | p48 | 15.430 ms | 0.9986 | 1.0004 | 0.06% |
| `shell.c` | p1040 | 15.517 ms | 0.9994 | 1.0005 | 0.63% |
| `shell.c` | mean | | 0.9998 | 1.0000 | |

- `sqlite3.c`: `instructions:u` 464,089,471 to 464,091,904 (+0.001%), largest ratio 1.0027
- `shell.c`: `instructions:u` 140,643,512 to 140,644,611 (+0.001%), largest ratio 1.0022
