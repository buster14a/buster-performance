# Members that discard a COMDAT group join as blocks (buster#3453, `bind_join_records`)

2026-12-08. Ryzen 7 9700X (`benchpress`), Release builds, every build and run under the host's lock, a hold a run.
For [buster#3453](https://github.com/buster14a/buster/issues/3453)'s item `bind_join_records` under
[buster#2924](https://github.com/buster14a/buster/issues/2924)'s rule: the scalar route goes once the vector path is at
least as fast at every size.

On main, a member of an archive that discards a COMDAT group (its signature already has a definition) joins a record at
a time through `bind_join_records`; every other member joins as a block (`bind_join_block`). The head joins every member
as a block: what a member discards is compressed out of each table as the table is copied, and `bind_join_records` is
gone. The change started from the previous session's commit `b3c51ead8`
([its record](https://github.com/buster14a/buster-performance/tree/main/docs/measurements/store-forwarding-3453-2026-12-07),
"v5" there, `bh5` here).

## The result (gate `gb7`, main `f66a3e91`)

`benchmark-bind --functions 2000`, pinned to CPU 2, `BUSTER_TEST_HOST_BUSY=0`, three rounds, the compilers taking turns
in an order rotated every round (`scripts/gateb.sh`). Each compiler was built once and linked again at four other
placements of `bind_benchmark.c`'s code (`./build.sh shifts`, 64, 448, 1,024 and 2,560 bytes; `scripts/mkb.sh`), so a
row has five placements; a placement's value is the median of its three rounds, and a ratio is head over base at the
same placement.

- `fb1`: main with the benchmark's rows for these joins, its link's tables apart from the runtime's within a page
  (`patches/fb1.patch`).
- `fb2`: `fb1` with `bind_join`'s view on a cache line's boundary (`_Alignas(64)`), which the head has too: the fair
  base (`patches/bb5.patch`).
- `fh`: the pull request's head (`patches/fh.patch`).

The rows join 4,096 atoms in members of the given size; an atom in eight is discarded (a member's first and every
eighth after it). Times are a row's, in µs, at the build's own placement; ratios are the range over the five placements
(`gates/gb7-fb2-fh.txt`, `gates/gb7-fb1-fh.txt`, `gates/gb7-fb1-fb2.txt`).

| atoms a member | `fb2` µs | `fh` µs | `fh` / `fb2` | `fh` / `fb1` | `fb2` / `fb1` |
|---:|---:|---:|---|---|---|
| 1 | 116.89 | 168.42 | 1.413 to 1.441 | 1.440 to 1.459 | 1.004 to 1.020 |
| 2 | 130.70 | 131.57 | 0.984 to 1.007 | 0.997 to 1.021 | 0.998 to 1.020 |
| 4 | 134.38 | 108.85 | 0.788 to 0.810 | 0.810 to 0.833 | 1.005 to 1.043 |
| 8 | 137.34 | 101.20 | 0.718 to 0.737 | 0.725 to 0.751 | 1.010 to 1.019 |
| 16 | 134.84 | 102.25 | 0.738 to 0.772 | 0.734 to 0.770 | 0.995 to 1.010 |
| 64 | 132.68 | 97.56 | 0.713 to 0.735 | 0.716 to 0.749 | 0.998 to 1.037 |
| 256 | 125.67 | 89.27 | 0.700 to 0.714 | 0.705 to 0.717 | 1.001 to 1.013 |
| 1,024 | 122.92 | 86.85 | 0.698 to 0.707 | 0.704 to 0.713 | 1.000 to 1.010 |

Per member, the 1-atom row is 28.5 ns on `fb2` and 41.1 ns on `fh` (1,023 and 1,132 instructions); the 2-atom row
63.8 and 64.2 ns (2,142 and 1,534 instructions).

`bind_end` of the generated programs against each runtime (`gates/gb7-cycles-fb2-fh.txt`, `gates/gb7-cycles-fb1.txt`;
cycles at the build's own placement, ratios over the five):

| runtime | members joined | `fb2` cycles | `fh` cycles | cycles `fh` / `fb2` | instructions |
|---|---:|---:|---:|---|---:|
| static | 442 | 397,565 | 387,181 | 0.970 to 0.992 | 0.873 |
| static PIE | 443 | 398,329 | 388,121 | 0.957 to 0.989 | 0.873 |
| dynamic PIE | 0 | 2,722 | 2,766 | 1.000 to 1.029 | 1.019 |
| position-dependent | 0 | 2,594 | 2,681 | 1.005 to 1.034 | 1.020 |
| dynamic PIE with `-lm` | 0 | 2,889 | 2,942 | 1.008 to 1.029 | 1.017 |
| shared library | 0 | 4,355 | 4,327 | 0.994 to 1.011 | 1.012 |

In time, the static runtime's `bind_end` went from 71.66 to 69.79 µs (0.968 to 0.992) and the static PIE's from 71.76
to 69.97 µs (0.957 to 0.991).

What the head does not win:

- **Members of one atom: 1.41 to 1.44 times `fb2`'s time**, 12.6 ns a member more. A block join has a fixed cost a
  member (its maps' push, each table's batch of masked stores) that a record at a time doesn't have, and a 1-atom
  member has nothing to spread it over. No member of the C runtime has that shape: libc.a's 77 members with a COMDAT
  group have 5 to 15 allocated sections each, libgcc.a's and libgcc_eh.a's one each 6 and 7
  ([the census](https://github.com/buster14a/buster-performance/tree/main/docs/measurements/store-forwarding-3453-2026-12-07),
  `groupcensus.py`), and the generated static programs' 23 members that discard a group are among them.
- **Members of two atoms: the same time** (0.984 to 1.007).
- **A dynamic link's `bind_end`**, its two tail objects' block joins, 0.44 to 0.76 µs: the head runs 1.2 to 2.0% more
  instructions there and 0 to 3.4% more cycles on three of the four runtimes (about 45 to 90 cycles a link); the
  shared library's is unchanged. The bases' own spread over placements on these rows is about as wide (`fb2` / `fb1`,
  0.953 to 1.030 in cycles). Every head form gated in `gb6` shows the same (`gates/gb6-cycles.txt`).

## The way there

Gates `gb1` to `gb6` ran on main `a6babab2` the same way (`gb1` and `gb6` three rounds; `gb2`, `gb4` and `gb5` two;
`gb3` was stopped: `bh7`'s first build had failed and its compiler was missing).

| name | what |
|---|---|
| `bb3` | main with the benchmark's rows for these joins |
| `bb4` | `bb3` with the join's view on a cache line's boundary |
| `bb5` | `bb4` with the benchmark's link apart from the runtime within a page |
| `bh5` | the previous session's `b3c51ead8` ("v5") |
| `bh6` | `bh5` with one scratch push for both maps, the owners read by scalar loads into the lanes, and four zero columns stored in the symbols' batch |
| `bh7` | `bh6` with the names' stage after the symbols' (no gain; dropped) |
| `bh8` | `bh6` with the de-aliased benchmark |
| `bh9` | `bh8` with the owners gathered |
| `bh10` | `bh5` with the de-aliased benchmark |
| `bh11` | `bh8` with the symbols' later columns cleared after the batches (chosen; `fh` is it on `f66a3e91`) |

Row times at the build's own placement in µs, and the head's ratio range over the placements:

| gate | pair | 1 atom | 2 atoms | 4 atoms | 1,024 atoms | static `bind_end` |
|---|---|---|---|---|---|---|
| `gb1` | `bb4` to `bh5` | 119.37 to 177.38, 1.210 to 1.512 | 0.900 to 1.039 | 0.768 to 0.822 | 0.696 to 0.702 | 0.950 to 0.972 |
| `gb2` | `bb4` to `bh6` | 118.26 to 169.38, 1.055 to 1.432 | 0.881 to 1.035 | 0.748 to 0.811 | 0.692 to 0.701 | 0.947 to 0.979 |
| `gb2` | `bh5` to `bh6` | 0.922 to 0.955 | 0.978 to 0.987 | 0.974 to 0.986 | 0.991 to 1.003 | 1.002 to 1.009 |
| `gb6` | `bb5` to `bh10` | 118.23 to 176.59, 1.494 to 1.526 | 1.017 to 1.036 | 0.771 to 0.829 | 0.699 to 0.708 | 0.953 to 0.973 |
| `gb6` | `bb5` to `bh9` | 177.17, 1.472 to 1.499 | 1.023 to 1.041 | 0.758 to 0.822 | 0.699 to 0.706 | 0.957 to 0.984 |
| `gb6` | `bb5` to `bh8` | 169.61, 1.407 to 1.448 | 1.005 to 1.014 | 0.755 to 0.818 | 0.694 to 0.702 | 0.961 to 0.976 |
| `gb6` | `bb5` to `bh11` | 167.61, 1.418 to 1.433 | 0.985 to 1.003 | 0.745 to 0.816 | 0.703 to 0.723 | 0.959 to 0.986 |

The trims from `bh5` to `bh11` took the 1-atom row from about 1.50 to 1.42 times the base and the 2-atom row from
about 1.03 to parity; they did not close the 1-atom row.

### The benchmark's addresses

In `gb1` to `gb5` one placement in five read differently from the others on the small rows, on the base as on the head:
`bb4` at the 64-byte placement ran the 1-atom row 1.27 times `bb3`'s (`gates/gb1-bb3-bb4.txt`), and `bh6` as built ran
it in 193.20 and 191.26 µs in `gb4` and `gb5` against 169.38 in `gb2`, the same executable. The benchmark's link and
the runtime it joins from both started their tables at their pages' starts, so a load from the runtime and the store to
the link before it shared their addresses' low 12 bits. With the link's tables 2,112 bytes into their pages and its
names 1,344 (`bb5`, `bh8`), the odd placement is gone: `bb5` / `bb4` at the 64-byte placement is 0.808 on the 1-atom
row and 0.879 on the 2-atom row, 0.987 to 1.022 at the others (`gates/gb5-bb4-bb5.txt`), and `bh8` / `bh6` as built
0.870 and 0.716 (`gates/gb5-bh6-bh8.txt`). `gb6` and `gb7` use that benchmark for every compiler.

### Counters of the 1-atom rows

`scripts/evu.sh`: `perf stat` of `benchmark-bind --functions 1 --discards 1,1,…` (sixteen rows of 1-atom members), user
mode, eight events multiplexed (each counted 46 to 59% of the run and scaled), `counters/evu-*-1.stat`; the `-2` files
are the 2-atom rows'.

| | `bb4` | `bh6` |
|---|---:|---:|
| cycles | 305.7 M | 399.4 M |
| instructions | 1,831.5 M | 1,853.3 M |
| retired ops | 1,631.2 M | 1,756.1 M |
| vector and FP ops dispatched (`de_dis_ops_from_decoder.any_fp_dispatch`) | 64.0 M | 257.4 M |
| `ls_bad_status2.stli_other` (store-to-load conflicts) | 2.79 M | 4.21 M |
| dispatch slots lost to backend stalls | 714 M | 1,295 M |
| mispredicted branches | 0.33 M | 0.32 M |

The head's 1-atom join runs about as many instructions and waits more: its backend-stall slots are 1.8 times the
base's. `counters/evs-*` (failed store-to-load forwards and resyncs by address and line) and `counters/evj-*` (IBS op
samples' tag-to-completion and completion-to-retire waits by address) are `bb4`'s and `bh5`'s, taken before the trims.

## Files

- `gates/`: each gate's rows, base and head (`scripts/gbsum.py` for times, `scripts/gbcyc.py` for cycles and
  instructions), and `compilers.sha256`, every gated executable's hash.
- `patches/`: each variant as a patch over its main (`a6babab2` for `bb*` and `bh*`, `f66a3e91` for `fb1`, `fh`;
  `fb2` is `bb5.patch` on `f66a3e91`).
- `scripts/`: `mkb.sh` (build a variant and its four placements), `gateb.sh` (a gate), `chainb1.sh` to `chainb8.sh`
  (what ran in which order), `ev*.sh` and `ev*.py` (the counters and samples).
- `logs-gb1-gb5.tar.xz`, `logs-gb6-gb7.tar.xz`: every run's output.
