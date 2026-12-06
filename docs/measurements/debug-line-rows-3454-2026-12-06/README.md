# The DWARF line program's rows written one at a time: their reach, and two vector forms (#3454)

2026-12-06. [buster14a/buster#3454](https://github.com/buster14a/buster/issues/3454), Phase D of
[#2924](https://github.com/buster14a/buster/issues/2924): `debug_line` (`debug.c`) writes a function's rows four at a
time (`debug_rows_vector`), and one at a time (`debug_row_scalar`, each opcode and LEB byte alone) the rows the groups
stop before: the rows up to the function body's (`DW_LNS_set_prologue_end`), a row after a change of file, and the last
rows of a run. This record counts those rows in compiled code and measures two vector forms of them on the 9700X.
Neither is at least as fast at every row count, so the rows stay as they are.

## What the line program holds

`census/census.patch` (against main `b0b2a6698`, not for merge) counts each written function's rows into a file
`BUSTER_CENSUS` names; `census/corpus.sh` compiles `sqlite3.c`, Lua 5.4.8's units and musl's units (the CI corpus)
with `-c -g --lanes 1`, and `-c -g --tier1 --lanes 1`; `census/read.py` prints the counters (`census/tier0.txt`,
`census/tier1.txt`). Develop build, in the session's container: the counts don't depend on the machine.

| | Tier 0 | Tier 1 |
| --- | ---: | ---: |
| Functions | 6,520 | 3,856 |
| Rows | 99,581 | 239,047 |
| Rows that fit a special opcode | 45,700 (46%) | 59,355 (25%) |
| Rows in groups of four | 78,320 | 223,344 |
| Rows written one at a time | 21,261 (21%) | 15,703 (7%) |
| of those, a function body's row | 6,520 | 3,856 |
| of those, after a change of file | 0 | 2,137 |
| Groups of four | 19,580 | 55,836 |
| of those, four special opcodes | 1,863 (10%) | 2,898 (5%) |
| Address advance past one LEB byte (over 127) | 610 | 163 |
| Line advance past one LEB byte (outside -64 to 63) | 4,532 | 115,847 |

The body's row is a function's first (856 of Tier 0's functions, 614 of Tier 1's) or its second (5,664 and 3,242).
Functions by their rows, Tier 0: 74 of one row, 340 of two, 998 of three, 665 of four, 1,663 of 5 to 8, 1,353 of 9 to
16, 864 of 17 to 32, 343 of 33 to 64, 220 of more. `benchmark-debug`'s input had none of this: every row but a
function's first a special opcode, no body's row, one file. `gate/bench.patch` gives it the options that make those
shapes (`--body`, `--long EIGHTHS`, `--other-file EVERY`); its default input and output are as they were
(`gate/g0.md`: the same bytes at each count, and 0.980 to 1.008 of the unpatched build's cycles).

## The two forms

- **Groups of four throughout** (`gate/head.patch`, gate `g1`). Every group is `debug_rows_vector`'s, with a mask of
  its rows: the last group of a run holds fewer than four, the body's row has its flag deposited in its group's
  bytes, and a run ends at the next row of another file (16 rows a comparison). No row is written alone.
- **A row at a time, its bytes formed at once** (gates `g2` to `g4`). The groups and their stops are main's; a row
  that fits no special opcode has its two LEBs deposited by `PDEP`, their lengths from the leading zeros, and its
  bytes written by one bounded 16-byte store. `gate/head2.patch` wrote a special row and its flag by one store of 1
  or 2 bytes, which the compiler made a call to `memcpy` in the rows' loop; `gate/head3.patch` put the LEB row out of
  line; `gate/head4.patch` inlines it, with main's stores for a special row.

Each form writes the bytes main writes: the 1,371 objects of the three corpora with `-g` are the same at both tiers
(groups throughout and `head2`'s row compared in the container, `sqlite3.o`'s hash at both tiers in every gate), and the
tests' frozen digests of the units hold.

## Time on the 9700X

`gate/gate.sh`, under the host's lock, pinned to CPU 2; Release builds of main `b0b2a6698` with `gate/bench.patch`
(`main`) and with each form's patch, by `gate/mk.sh` (clang 23.1.4; the compilers' SHA-256 in
`gate/compiler-*.sha256`). `benchmark-debug --functions (65536 / ROWS) --rows ROWS` at 27 counts of rows per function
from 1 to 1,024 and five shapes, the two compilers in turn, five rounds; each figure is the median of the rounds'
cycles per row (each a 21-pass median). The shapes: `plain` (the default), `body` (`--body`: the body's row second),
`body-long4` and `body-long6` (`--long 4`, `--long 6`: half and three quarters of the rows with an address advance
past a special opcode's reach), and `body-long6-other` (`--other-file 100` too). The tables are `gate/g1.md` to
`gate/g4.md`; below, the range of form over main within each band of rows per function.

Groups of four throughout (`g1`):

| Shape | 1 row | 2-3 | 4-17 | 31-129 | 256-1,024 |
| --- | ---: | ---: | ---: | ---: | ---: |
| `plain` | 1.22 | 1.05-1.12 | 1.00-1.25 | 1.18-1.41 | 1.21-1.32 |
| `body` | 1.19 | 1.02-1.11 | 0.97-1.36 | 1.23-1.42 | 1.18-1.20 |
| `body-long4` | 1.20 | 0.83-1.02 | 0.78-1.14 | 1.06-1.22 | 1.20-1.22 |
| `body-long6` | 1.20 | 0.80-0.98 | 0.73-1.05 | 1.03-1.22 | 1.21-1.23 |
| `body-long6-other` | 1.54 | 0.95-1.18 | 0.75-0.99 | 0.84-1.01 | 1.07-1.16 |

A row at a time, its bytes formed at once, inlined (`g4`):

| Shape | 1 row | 2-3 | 4-17 | 31-129 | 256-1,024 |
| --- | ---: | ---: | ---: | ---: | ---: |
| `plain` | 0.93 | 0.96-0.98 | 1.01-1.04 | 1.02-1.05 | 0.98-1.05 |
| `body` | 0.92 | 0.96-0.98 | 0.97-1.08 | 0.98-1.08 | 0.94-0.97 |
| `body-long4` | 0.91 | 0.99 | 1.00-1.12 | 1.03-1.07 | 1.02 |
| `body-long6` | 0.93 | 0.99 | 1.03-1.16 | 1.04-1.09 | 1.02-1.03 |
| `body-long6-other` | 0.91 | 0.98-0.99 | 0.93-1.02 | 0.87-0.90 | 0.89-0.91 |

`-c -g` of `sqlite3.c` (user cycles under `perf stat`, five rounds) is the same within the runs' spread in every
gate: 0.991 to 1.001 of main's at both tiers, with instruction counts within 0.07%.

## Why each loses

- **A group of four costs its whole pack whatever it holds.** A function's first row is seldom a special opcode (its
  line is far from the line register's 1), so with groups throughout its first group takes `debug_rows_pack`: the
  64-byte interleave, multishift, compress and masked store, for what may be one row. In `gate/prof/head-plain-1.*`
  (one row a function) `debug_line` is 60% of 130 cycles a function against main's 47% of 106, and the samples are
  the pack's. The group pays where it replaces two or more rows with LEBs (0.73 to 0.96 at 3 to 16 rows of mixed
  rows) and loses where it replaces one, or special opcodes alone. That form's one loop for every group (masked
  loads, a count and a flag's place each group) also slowed the full groups: 1.2 to 1.3 at 256 rows and more.
- **One byte per LEB is what the byte loops are good at.** In the `long` shapes an address advance is 24 and a line
  advance small: each LEB is one byte, the loops run once and are predicted, and the row is five byte stores. The
  deposited form does two `PDEP`s, four `BZHI`s and a masked store for the same five bytes (`gate/prof/*-long6-8.*`:
  `debug_line` 26.8 cycles a row against 22.9). It wins where the loops don't run once: a function's first row, whose
  line advance is two or three bytes (0.91 to 0.93 at one row a function).
- **The rows' code shares a function with the groups' loop.** The same executed paths as main's differ by 1% to 5%
  with the form (`plain` at multiples of four rows in `g4`), and by more when the rows' code calls out of the loop:
  a call in a function's loop (`memcpy` in `head2`, the row itself in `head3`) keeps the groups' constants out of
  registers and spills the loop's counters (`g2`, `g3`: 1.05 to 1.09 at 1,024 rows of the `long` shapes, where four
  rows of 1,024 are written alone). Between two builds of the same writer the difference is 0.98 to 1.008 (`g0`).

So the rows the groups stop before stay written one at a time. What the census suggests for another attempt: at Tier
1 half the rows' line advances take two or more LEB bytes, which the benchmark's `long` shapes don't model, and the
deposited row may win there; at Tier 0 nearly every LEB is one byte.

## Files

- `census/`: `census.patch`, `corpus.sh`, `read.py`, and the counters as text.
- `gate/`: `mk.sh`, `gate.sh`, `gate0.sh`, `chain1.sh` to `chain5.sh`, `table.py`, `prof.sh`, the base commit, the
  patches (`bench.patch`: the benchmark's options, in every build but `pristine`; `head.patch`: groups throughout;
  `head2.patch` to `head4.patch`: the deposited row), the compilers' hashes, the tables (`g0.md` to `g4.md`), every
  run's output (`raw.tar.xz`), and the profiles (`prof/`: `perf report`'s head, the benchmark's output and the
  annotation of each).
