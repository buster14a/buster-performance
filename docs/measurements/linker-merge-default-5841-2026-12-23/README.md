# Merging and pooling by default (buster#5841, item 6), 2026-12-23

`--merge-strings` and `--dedup-unwind` become `link-foreign`'s and `buster-ld`'s default. Head `71efa9d7e2` against main `c8dac4c9de`, on the
Ryzen 7 9700X (`benchpress`), every run under `exclusive.sh`. The inputs are those of
[#5842's matrix](../linker-matrix-5842b-2026-12-22), but for RAD Debugger's unit, whose sources come from another checkout on the machine.

- `main` and `head`: the default options of each.
- `headoff`: head with `--no-merge-strings --no-dedup-unwind`.
- `mainon`: main with `--merge-strings --dedup-unwind`.

## Result

- **The new default costs** 0 to 13% of a link's time on default lanes, 4.9% in the mean, and 0 to 13% on one lane, 5.8%. The most is on RAD Debugger's
  unit, 0.33 ms.
- **Without the merging nothing changes:** 1.001 and 1.000 of main's time in the mean. The two builds have 421 functions, of which one
  has other code, the options' parser; two more differ by the help text's length.
- **The default is what the options were:** 1.001 and 1.000 of `mainon`'s time in the mean, and the same bytes.

### Default lanes, over an existing output

| Input | main, ms | head, ms | Head / main | Head without the merging / main | Head / main with both options |
| --- | ---: | ---: | ---: | ---: | ---: |
| hello, PIE | 0.913 | 0.911 | 0.994 [0.964, 1.023] | 1.006 [0.974, 1.025] | 1.016 [0.999, 1.036] |
| hello, static | 1.879 | 1.998 | 1.058 [1.039, 1.076] | 0.997 [0.981, 1.012] | 1.009 [0.995, 1.021] |
| SQLite `-O2` | 1.555 | 1.689 | 1.079 [1.057, 1.098] | 1.000 [0.976, 1.014] | 0.996 [0.983, 1.011] |
| SQLite `-O2 -g` | 2.051 | 2.144 | 1.039 [1.025, 1.057] | 0.994 [0.983, 1.006] | 0.990 [0.972, 1.008] |
| RAD Debugger `-O0 -g` | 2.619 | 2.953 | 1.129 [1.121, 1.143] | 1.001 [0.993, 1.019] | 1.003 [0.992, 1.011] |
| 512 C objects `-O2` | 15.816 | 16.866 | 1.062 [1.054, 1.075] | 1.005 [0.998, 1.012] | 0.999 [0.975, 1.013] |
| 512 C objects `-O2 -g` | 25.054 | 25.837 | 1.034 [1.020, 1.042] | 0.998 [0.988, 1.006] | 1.000 [0.984, 1.005] |
| buster's 45 objects, static `-g` | 23.739 | 25.186 | 1.064 [1.059, 1.069] | 0.999 [0.994, 1.005] | 1.001 [0.998, 1.006] |
| 128 C++ objects `-O2` | 10.042 | 10.301 | 1.023 [1.012, 1.032] | 1.002 [0.995, 1.013] | 0.999 [0.990, 1.008] |
| 128 C++ objects `-O2 -g` | 52.531 | 53.067 | 1.011 [1.004, 1.015] | 1.005 [0.997, 1.008] | 1.001 [0.998, 1.010] |
| Geometric mean | | | 1.049 | 1.001 | 1.001 |

### One lane on CPU 2, over an existing output

| Input | main, ms | head, ms | Head / main | Head without the merging / main | Head / main with both options |
| --- | ---: | ---: | ---: | ---: | ---: |
| hello, PIE | 0.484 | 0.495 | 1.018 [1.002, 1.038] | 1.005 [0.986, 1.019] | 0.990 [0.974, 1.008] |
| hello, static | 1.428 | 1.547 | 1.078 [1.071, 1.089] | 1.013 [0.995, 1.025] | 1.001 [0.989, 1.011] |
| SQLite `-O2` | 1.149 | 1.247 | 1.087 [1.068, 1.114] | 0.981 [0.968, 0.997] | 1.013 [0.995, 1.022] |
| SQLite `-O2 -g` | 1.657 | 1.772 | 1.067 [1.054, 1.086] | 1.004 [0.988, 1.015] | 0.998 [0.986, 1.016] |
| RAD Debugger `-O0 -g` | 2.659 | 2.986 | 1.127 [1.117, 1.136] | 0.993 [0.986, 0.998] | 0.999 [0.993, 1.008] |
| 512 C objects `-O2` | 41.706 | 44.107 | 1.057 [1.052, 1.059] | 1.000 [0.997, 1.002] | 1.001 [0.998, 1.003] |
| 512 C objects `-O2 -g` | 65.089 | 67.710 | 1.041 [1.039, 1.043] | 0.999 [0.997, 1.001] | 1.000 [0.998, 1.002] |
| buster's 45 objects, static `-g` | 50.430 | 55.078 | 1.100 [1.097, 1.102] | 0.999 [0.997, 1.002] | 1.000 [0.998, 1.005] |
| 128 C++ objects `-O2` | 28.080 | 28.368 | 1.010 [1.009, 1.011] | 1.002 [0.999, 1.004] | 0.999 [0.998, 1.001] |
| 128 C++ objects `-O2 -g` | 141.835 | 143.078 | 1.004 [1.001, 1.006] | 1.000 [0.997, 1.002] | 0.998 [0.996, 1.002] |
| Geometric mean | | | 1.058 | 1.000 | 1.000 |

### Second offset / first offset of one build

| Input | main, default lanes | head, default lanes | main, one lane | head, one lane |
| --- | ---: | ---: | ---: | ---: |
| hello, PIE | 1.011 [0.990, 1.039] | 1.006 [0.970, 1.036] | 0.985 [0.973, 1.005] | 1.004 [0.980, 1.016] |
| hello, static | 0.996 [0.972, 1.022] | 1.006 [0.980, 1.018] | 1.005 [0.991, 1.020] | 0.999 [0.978, 1.015] |
| SQLite `-O2` | 0.992 [0.971, 1.045] | 1.024 [1.003, 1.057] | 0.999 [0.971, 1.013] | 1.013 [0.993, 1.045] |
| SQLite `-O2 -g` | 0.989 [0.981, 1.001] | 0.997 [0.971, 1.008] | 0.995 [0.978, 1.018] | 0.997 [0.974, 1.023] |
| RAD Debugger `-O0 -g` | 1.004 [0.988, 1.016] | 0.995 [0.977, 1.006] | 1.003 [0.982, 1.011] | 1.004 [0.990, 1.017] |
| 512 C objects `-O2` | 1.001 [0.991, 1.008] | 1.013 [0.997, 1.020] | 0.998 [0.994, 1.001] | 1.004 [1.000, 1.007] |
| 512 C objects `-O2 -g` | 1.003 [0.993, 1.011] | 0.999 [0.990, 1.006] | 1.000 [0.997, 1.003] | 1.001 [0.998, 1.002] |
| buster's 45 objects, static `-g` | 1.006 [1.001, 1.011] | 0.999 [0.995, 1.009] | 0.999 [0.995, 1.003] | 1.000 [0.998, 1.003] |
| 128 C++ objects `-O2` | 0.995 [0.987, 1.006] | 0.999 [0.991, 1.016] | 0.999 [0.996, 1.002] | 1.001 [0.999, 1.004] |
| 128 C++ objects `-O2 -g` | 0.997 [0.992, 1.009] | 1.002 [0.988, 1.015] | 0.999 [0.996, 1.003] | 0.999 [0.996, 1.003] |

## Edits through the daemon

Asked for in [buster#6108's review](https://github.com/buster14a/buster/pull/6108#issuecomment-7985118984). One object is rewritten in place, then relinked through
`buster-ld`'s daemon: ms from the client's start to its exit, default lanes, medians of 120 rounds in three holds, each with a fresh
pair of daemons an edit. Both columns are the default options of each build.

| Edit | Input | main, ms | here, ms | here - main, ms | here / main |
| --- | --- | ---: | ---: | ---: | ---: |
| a function's byte | 512 C objects | 0.437 | 0.417 | -0.052 [-0.074, +0.020] | 0.89 [0.86, 1.04] |
| a function's byte | buster's 45 objects | 0.297 | 0.294 | +0.032 [-0.003, +0.044] | 1.10 [0.99, 1.15] |
| a function's byte | 128 C++ objects, `-g` | 0.521 | 0.529 | +0.009 [-0.011, +0.044] | 1.02 [0.98, 1.11] |
| an unwind record | 512 C objects | 0.493 | 0.516 | +0.013 [-0.012, +0.069] | 1.03 [0.98, 1.16] |
| an unwind record | buster's 45 objects | 0.318 | 0.325 | -0.010 [-0.040, +0.014] | 0.96 [0.87, 1.06] |
| a letter of a string of its own | 512 C objects | 0.403 | 0.513 | +0.098 [+0.067, +0.143] | 1.25 [1.12, 1.34] |
| a letter of a string of its own | buster's 45 objects | 0.247 | 0.318 | +0.050 [+0.022, +0.096] | 1.20 [1.09, 1.37] |
| a letter of a string of its own | 128 C++ objects, `-g` | 0.516 | 0.543 | +0.021 [-0.004, +0.048] | 1.04 [0.99, 1.11] |
| a letter of a string that another object has | 512 C objects | 0.692 | 20.398 | +19.761 [+19.600, +19.898] | 29.80 [28.15, 32.22] |
| a letter of a string that another object has | buster's 45 objects | 0.549 | 29.784 | +29.249 [+29.152, +29.410] | 55.28 [49.80, 59.87] |
| a letter of a string that another object has | 128 C++ objects, `-g` | 0.653 | 52.011 | +51.329 [+51.046, +51.490] | 79.33 [72.85, 84.40] |
| a byte of a constant | buster's 45 objects | 0.541 | 29.218 | +28.667 [+28.612, +28.749] | 54.24 [48.68, 59.68] |
| a string that grows, `--incremental` | 512 C objects | 20.215 | 21.471 | +1.253 [+1.014, +1.461] | 1.06 [1.05, 1.07] |
| a string that grows, `--incremental` | buster's 45 objects | 28.716 | 30.579 | +1.791 [+1.672, +1.829] | 1.06 [1.06, 1.06] |

- **Edits that both daemons patch** (code, unwind records, a string that no other object has) cost the same, or up to 0.1 ms more.
- **A letter of a shared literal, or a byte of a constant,** was patched in about 0.6 ms and is now a full link, 20 to 52 ms.
- **A string that grows** is a full link on both, with `--incremental` too, since string sections have no slot.

The objects are `scripts/daemon/mk.py`'s and #5900's. Every last output but the grown strings' was a fresh link's, byte for byte (72 of 72), and `--time` says whether
a daemon patched or linked in full (`results/daemon/*/check.txt`). One offset of the code. A constant only in buster's objects: the C program
has none, and the C++ one none that the script takes.

## Method

[The matrix's](../linker-matrix-5842b-2026-12-22) harness and lists, with four 16-byte offsets of the code, two a hold, and two holds an input. One change:
**all configurations of a round write over the same output file**, and the rounds go through four files.

**Why.** In the matrix each linker has an output file of its own for a whole hold. The first runs here did that too
(`results/time-own-files`), and `headoff` read 2.6% slower than `main` and `head` 5.9% faster than `mainon` on the C++ `-g` input on one lane, where each pair
does the same work with the same bytes. A file keeps its pages through a hold, and some lie better in memory. With a shared file both are 1.000
and 0.998. The matrix's intervals don't include this: two holds of one of its rows are up to 5% apart. Its leads, 1.12x or more, stand in every hold.

## Checks

- 28,928 timed links, all exit 0; `compact_stall`, `compact_fail` and `thp_fault_fallback` stayed at 0.
- 160 checked outputs ran and printed the same in each input's 16 configurations. `head` and `mainon` wrote the same bytes, and so did `headoff` and
  `main`, on one lane and on default lanes, at both offsets (`results/check`).

The Python here is for this record alone.

---
Agent session: [private session](https://claude.ai/code/session_01TiDLnv9UrKn3snTmYLnyci)
Model: Anthropic / claude-opus-5-6

---
_Generated by [Claude Code](https://claude.ai/code)_
