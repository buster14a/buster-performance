# The 10-input linker matrix again, after merging and pooling (buster#5842), 2026-12-22

The matrix of [this morning's record](../linker-matrix-5842-2026-12-22), repeated in the evening on main `47f80b84b2`, which has all four
steps of buster#5846: `--dedup-unwind` in the writer (#5897), `--merge-strings` on the lanes (#5898), constants and wide strings
(#5899), and the daemon (#5900). Ryzen 7 9700X (`benchpress`), every run under `exclusive.sh`. The peers do full links: bald with
`--no-incremental --cache=0`, wild 0.10.0, mold 3.0.0 and LLD 23.1.1.

## Result

- **Equal work: main leads the fastest other linker on all ten inputs, in every mode.** Over an existing output: 1.31x to 2.73x on
  one pinned lane (geometric mean 1.92x), 1.29x to 2.52x on one unpinned (1.80x), and 1.17x to 2.68x on default lanes
  (1.65x). With no output there, 1.12x or more. This morning it lost four of the five large inputs on default lanes, at 0.38x
  to 0.68x.
- **It isn't 2x everywhere,** #5841's target. On default lanes only hello PIE and SQLite `-O2` reach it. The nearest rival on 512 C objects,
  with and without `-g`, and on 128 C++ objects `-O2` is today's bald, at 1.17x to 1.19x.
- **What merging and pooling cost over the default options:** 0 to 10% on default lanes and 0 to 12% on one lane. The most is on RAD
  Debugger's unit (0.3 ms) and buster's own objects (5.5 ms on one lane, 1.8 ms on default lanes).
- **The work is equal now:** with both options main's outputs are as small as the peers' (`sizes.md`). This morning's equal-work rows
  left out the literals that PIEs address by the instruction pointer.
- **Default options:** 0.44x to 0.97x of this morning's main's time on default lanes, but for hello PIE, 0.98x with 1 in its interval. That is
  the linker's other changes since then (#5984, #6022 and #6045 among them) and not these steps, which are off by default; I didn't
  time them one by one.

### Over its own last output, default lanes (median ms)

| Input | bald, morning's | bald, today's | wild | mold | LLD | main | main, equal work | Fastest other | Lead, default options | Lead, equal work |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | --- | ---: | ---: |
| hello, PIE | 3.401 | 3.175 | 2.800 | 5.259 | 7.827 | 1.039 | 1.057 | wild | 2.67x [2.63, 2.75] | 2.68x [2.64, 2.73] |
| hello, static | 4.884 | 4.525 | 3.969 | 8.494 | 10.236 | 2.010 | 2.134 | wild | 1.95x [1.93, 1.99] | 1.86x [1.80, 1.89] |
| SQLite `-O2` | 4.132 | 3.851 | 3.682 | 7.417 | 9.432 | 1.708 | 1.822 | wild | 2.14x [2.11, 2.17] | 2.02x [1.99, 2.05] |
| SQLite `-O2 -g` | 4.847 | 4.123 | 4.849 | 8.364 | 9.924 | 2.130 | 2.269 | bald, today's | 1.92x [1.89, 1.95] | 1.82x [1.80, 1.84] |
| RAD Debugger `-O0 -g` | 7.327 | 5.723 | 6.831 | 10.915 | 12.556 | 2.777 | 3.065 | bald, today's | 2.05x [2.04, 2.08] | 1.87x [1.84, 1.90] |
| 512 C objects `-O2` | 27.676 | 19.629 | 25.375 | 37.699 | 59.786 | 15.902 | 16.697 | bald, today's | 1.24x [1.23, 1.27] | 1.18x [1.16, 1.19] |
| 512 C objects `-O2 -g` | 39.688 | 30.271 | 43.245 | 49.889 | 77.163 | 25.168 | 25.976 | bald, today's | 1.21x [1.19, 1.23] | 1.17x [1.16, 1.18] |
| buster's 45 objects, static `-g` | 48.074 | 43.440 | 55.608 | 77.732 | 87.028 | 23.711 | 25.523 | bald, today's | 1.82x [1.80, 1.84] | 1.68x [1.67, 1.70] |
| 128 C++ objects `-O2` | 13.849 | 12.231 | 14.356 | 22.840 | 37.956 | 10.245 | 10.283 | bald, today's | 1.20x [1.18, 1.21] | 1.19x [1.17, 1.21] |
| 128 C++ objects `-O2 -g` | 101.202 | 99.324 | 86.545 | 91.366 | 163.711 | 53.050 | 54.050 | wild | 1.62x [1.58, 1.66] | 1.59x [1.57, 1.62] |
| Geometric mean | | | | | | | | | 1.72x | 1.65x |

### Over its own last output, one lane on CPU 2 (median ms)

| Input | bald, morning's | bald, today's | wild | mold | LLD | main | main, equal work | Fastest other | Lead, default options | Lead, equal work |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | --- | ---: | ---: |
| hello, PIE | 2.537 | 2.578 | 1.715 | 2.923 | 7.399 | 0.622 | 0.631 | wild | 2.76x [2.69, 2.83] | 2.73x [2.66, 2.80] |
| hello, static | 5.032 | 4.957 | 4.490 | 6.917 | 9.711 | 1.626 | 1.703 | wild | 2.77x [2.73, 2.81] | 2.64x [2.61, 2.66] |
| SQLite `-O2` | 3.812 | 3.762 | 3.581 | 4.702 | 9.337 | 1.280 | 1.392 | wild | 2.79x [2.74, 2.84] | 2.57x [2.51, 2.61] |
| SQLite `-O2 -g` | 5.270 | 4.855 | 5.815 | 6.562 | 11.728 | 1.926 | 2.066 | bald, today's | 2.51x [2.48, 2.54] | 2.34x [2.32, 2.36] |
| RAD Debugger `-O0 -g` | 7.802 | 7.160 | 9.437 | 9.748 | 16.276 | 3.023 | 3.393 | bald, today's | 2.36x [2.33, 2.38] | 2.11x [2.09, 2.13] |
| 512 C objects `-O2` | 87.681 | 67.827 | 137.672 | 96.442 | 104.694 | 42.312 | 44.759 | bald, today's | 1.60x [1.60, 1.61] | 1.51x [1.51, 1.52] |
| 512 C objects `-O2 -g` | 122.407 | 99.164 | 235.478 | 142.906 | 166.177 | 65.762 | 68.043 | bald, today's | 1.51x [1.51, 1.51] | 1.46x [1.46, 1.46] |
| buster's 45 objects, static `-g` | 99.880 | 94.506 | 184.825 | 142.409 | 192.517 | 53.480 | 58.963 | bald, today's | 1.76x [1.74, 1.79] | 1.62x [1.61, 1.63] |
| 128 C++ objects `-O2` | 42.715 | 38.200 | 66.412 | 46.272 | 56.266 | 28.900 | 29.123 | bald, today's | 1.32x [1.32, 1.33] | 1.31x [1.31, 1.31] |
| 128 C++ objects `-O2 -g` | 244.919 | 266.350 | 424.711 | 276.642 | 437.598 | 152.152 | 152.192 | bald, morning's | 1.61x [1.61, 1.62] | 1.61x [1.61, 1.62] |
| Geometric mean | | | | | | | | | 2.02x | 1.92x |

### Over its own last output, one lane on any CPU (median ms)

| Input | bald, morning's | bald, today's | wild | mold | LLD | main | main, equal work | Fastest other | Lead, default options | Lead, equal work |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | --- | ---: | ---: |
| hello, PIE | 3.234 | 3.245 | 2.477 | 3.631 | 7.813 | 0.992 | 0.997 | wild | 2.50x [2.46, 2.55] | 2.52x [2.45, 2.57] |
| hello, static | 5.589 | 5.692 | 5.272 | 7.395 | 10.168 | 2.003 | 2.126 | wild | 2.63x [2.59, 2.66] | 2.49x [2.42, 2.52] |
| SQLite `-O2` | 4.560 | 4.503 | 4.451 | 5.410 | 9.839 | 1.721 | 1.815 | wild | 2.60x [2.56, 2.64] | 2.42x [2.39, 2.48] |
| SQLite `-O2 -g` | 5.572 | 5.409 | 6.668 | 7.170 | 12.266 | 2.409 | 2.494 | bald, today's | 2.24x [2.22, 2.27] | 2.16x [2.13, 2.19] |
| RAD Debugger `-O0 -g` | 7.792 | 7.503 | 10.105 | 10.123 | 16.619 | 3.433 | 3.826 | bald, today's | 2.17x [2.15, 2.20] | 1.96x [1.94, 1.98] |
| 512 C objects `-O2` | 85.282 | 67.024 | 134.576 | 94.389 | 103.187 | 42.361 | 44.731 | bald, today's | 1.59x [1.58, 1.59] | 1.50x [1.50, 1.50] |
| 512 C objects `-O2 -g` | 116.662 | 94.163 | 232.629 | 139.716 | 163.214 | 65.793 | 67.934 | bald, today's | 1.43x [1.43, 1.44] | 1.39x [1.39, 1.39] |
| buster's 45 objects, static `-g` | 89.871 | 84.531 | 185.073 | 139.484 | 191.339 | 55.361 | 59.247 | bald, today's | 1.53x [1.52, 1.53] | 1.43x [1.43, 1.43] |
| 128 C++ objects `-O2` | 41.146 | 38.505 | 65.611 | 45.364 | 56.971 | 29.620 | 29.819 | bald, today's | 1.30x [1.30, 1.30] | 1.29x [1.28, 1.29] |
| 128 C++ objects `-O2 -g` | 222.277 | 245.968 | 420.718 | 274.212 | 435.537 | 152.978 | 149.314 | bald, morning's | 1.45x [1.45, 1.46] | 1.49x [1.49, 1.49] |
| Geometric mean | | | | | | | | | 1.88x | 1.80x |

All tables, with those without an output there: `tables.md` and `tables-unpinned.md`.

## Two revisions of bald

`bald` is `01fbb39173b2`, the one of the earlier records, and `baldn` in the raw data is `845612263c06` of today, 5,878 commits later (1.1.0). Both are
their `scripts/build-release.sh -p bald --bin bald --no-default-features` (Rust 1.100.0), built in a container, debug information
stripped. Today's takes up to 29% less time (512 C objects, default lanes: 19.6 ms against 27.7), and more on the C++ `-g` input on one
lane (266 ms against 245).

## Method

This morning's scripts, with these changes:

- **Buster's builds** are linked at four 16-byte offsets of their code (`scripts/pad4.sh`), two a hold, where the morning had byte-identical copies.
  Both offsets of a build agree within 2.5%, and within 1.7% on the large inputs. `main` and `main_eq` average the two.
- **This morning's main** (`c03ccb09`) stands in the lists in place of #4871's build.
- **The unpinned one-lane rows** are from holds of their own (`q3`), over an existing output only.
- Built for znver5 in a container with CI's toolchain and shipped, where the morning's were built on the machine.

The large C and C++ inputs without debug information, hello and `sqlite3.o -O2` are byte for byte this morning's; the others are the same sources
compiled in another folder. The outputs of the other linkers have this morning's sizes, or differ by the folder's name.

**The intervals are too narrow by one source of noise, found the day after** ([record](../linker-merge-default-5841-2026-12-23)). Each linker
writes over an output file of its own for a whole hold, and a file whose pages lie better in memory favours its linker for that
hold. Two holds of a row are up to 5% apart in the lead at equal work, and up to 4% in what the two options cost. Main leads in every
hold of every row, by 1.12x at the least. The cost of the options is measured without this in that record: 0 to 13%.

## Checks

- 86,520 timed links, all exit 0; `compact_stall`, `compact_fail` and `thp_fault_fallback` stayed at 0.
- All 240 checked outputs (24 configurations by 10 inputs) ran and printed the same as the others of their input. Buster's are the same bytes on
  one lane and on default lanes, at both offsets.
- Two holds a row.

The Python here is for this record alone.

---
Agent session: [private session](https://claude.ai/code/session_01TiDLnv9UrKn3snTmYLnyci)
Model: Anthropic / claude-opus-5-6

---
_Generated by [Claude Code](https://claude.ai/code)_
