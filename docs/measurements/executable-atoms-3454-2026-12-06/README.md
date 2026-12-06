# The linker's atoms: every block's lanes classified by vector, whatever its classes are (#3454)

2026-12-06. [buster14a/buster#3454](https://github.com/buster14a/buster/issues/3454), Phase D of
[#2924](https://github.com/buster14a/buster/issues/2924): the count (`executable_count`) and the placement
(`executable_place`, both in `executable_impl.c`) go through a link's atoms 16 a block. On main a block of one class and
alignment, of the classes whose alignment is their own, took vectors (`executable_atom_block`), and any other block went
one atom at a time through the scalar classification. This record counts those blocks in real links, and gates on the
9700X a block that classifies every lane from its class's rows of tables in a register, so that only a refused atom, an
`.init_array` priority's and a wrapped total are handled one at a time. It writes the same bytes; on one lane its count
and its layout are at or under main's in each of the gate's 32 links but one bimodal one, whose two modes are each
under main's. On four lanes five counts and three layouts are above main's; what the profiles say of them is below.

## What the passes are given

`census/census.patch` (against `e8ffc95cb`, whose tree is main `8abd0cf94`'s; not for merge) counts the passes' blocks
by what main does with them, into a file `BUSTER_CENSUS` names; `census/read.py` prints the counters (`census/*.txt`).
The links are those of
[`executable-references-3454-2026-12-06`](../executable-references-3454-2026-12-06/README.md): `hello.c`, the `sqlite3`
shell and Lua 5.4.8, by the driver against the container's glibc 2.39, and Lua as a shared library. Develop build, in
the session's container: the counts don't depend on the machine.

| Link | Atoms | Blocks | Blocks main's vectors take | Classes and alignments in a block | Atoms of a class no block of main's takes |
| --- | ---: | ---: | ---: | ---: | ---: |
| `hello`, dynamic | 36 | 3 | 0 | 4 to 13 | 9 |
| `hello`, static | 2,148 | 135 | 0 | 4 to 13 | 403 |
| `hello`, static PIE | 2,156 | 135 | 0 | 4 to 13 | 403 |
| `sqlite3`, dynamic | 45 | 3 | 0 | 7 to 9 | 11 |
| `sqlite3`, static | 3,430 | 215 | 0 | 4 to 12 | 670 |
| `sqlite3`, static, Tier 1 | 3,425 | 215 | 0 | 1 to 13 | 669 |
| `sqlite3`, static PIE | 3,438 | 215 | 0 | 4 to 12 | 670 |
| Lua, dynamic | 258 | 17 | 0 | 2 to 10 | 41 |
| Lua, shared library | 253 | 16 | 0 | 7 to 11 | 40 |
| Lua, static | 3,323 | 208 | 0 | 4 to 13 | 616 |

No block of any of them is a run of one class and alignment that main's vectors take (the one block of one key, in the
Tier 1 link, has an atom of a class they leave): libc's atoms come in input order, each object's sections
one after another. `benchmark-executable`'s workers, functions of one alignment in a row, are what the vectors took.
So on a real link the classification was all scalar, and the count saved each atom's bucket and padding
(`ExecutablePosition`, a one-lane static link's) for the placement to read back.

## The change

`gate/head5.patch`, against main `8abd0cf94`:

- `executable_class_flags`, `executable_class_least_log2`, `executable_class_most_log2` and
  `executable_class_last_bucket` are 16-byte tables by class; `executable_atom_block` looks a block's classes up in them
  with `vpshufb` and has each lane's bucket, padded size and whether its bytes are in the file, whatever the classes.
- A block of one bucket with nothing else to say is a run, as before: sums in registers, a prefix scan and permutes.
- Any other block calls `executable_atom_lanes` for the rest (refused lanes, the classes that keep id order, an
  oversized `.bss` atom's bucket, a bound section's atom) and then each lane adds to its bucket's count, or takes its
  bucket's address and piece, with a load and a store of its own. A block's lanes share buckets (4 to 13 keys in 16
  lanes), and a gather and a scatter of 16 lanes are 64 and 88 uops on Zen 5, so the adds are not a scatter.
- A refused lane, a prioritized entry and a wrapped total leave the loop (`executable_count_others`,
  `executable_place_refused`, out of line), in atom order, with main's diagnostics.
- The saved positions are gone, and the placement's file-offset deltas are the layout's (`bucket_delta`).

The earlier forms are here because each lost somewhere:

| Form | What it is | Count, change over main | Above 1 | Layout | Above 1 |
| --- | --- | --- | ---: | --- | ---: |
| `head` (`g1`) | every block computes all its lanes' answers | 0.766 to 1.052 | 11 of 32 | 0.528 to 1.014 | 1 |
| `head3` (`g2`, `g3`) | a run computes only what a run needs; the columns in locals | 0.758 to 1.017 (0.746 to 1.016) | 6 (2) | 0.555 to 1.000 (1.083) | 0 (1) |
| `head4` (`g3`, `g4`) | as `head3`, the atoms' loop out of `executable_count` | 0.741 to 1.029 | 1 | 0.557 to 1.000 | 0 |
| `head5` (`g6`) | as `head4`, the buckets' file-offset deltas in the layout | 0.763 to 1.012 | 1 | 0.564 to 0.969 | 0 |

- `head`: the links whose blocks are runs paid for the answers only a mixed block needs.
- `head3`: the atoms' loop was faster than main's and the fixups' loop after it, which the change doesn't touch, was
  slower in the same function (`profile/raw.tar.xz`, `p1`: 3,340 to 2,580 samples and 13,054 to 13,475, a dynamic PIE
  of 180,000 workers). `head4` gives the atoms' loop a function of its own.
- `head4` on four lanes (`g5`): the layout of the smallest links was 0.1 to 0.2 us above main's: each lane filled a
  table of 195 buckets' deltas. `head5` computes them once, where the layout sets the buckets' addresses.

## Time on the 9700X

`gate/gate.sh`, each run under the host's lock; Release builds of main `8abd0cf94`'s tree and of it with each patch, by
`gate/mk.sh` (clang 23.1.4; the compilers' SHA-256 in `gate/compiler-*.sha256`). `benchmark-executable --only`
`dynamic`, `static`, `static-pie` and `shared`, each with 1, 64, 2,000 and 180,000 workers, the compilers in turn; each
figure is the median of the rounds, with their range, in microseconds (`gate/table.py`).

### One lane, CPU 2 (`gate/g6.md`, seven rounds)

Count and layout, change over main:

| Link | 1 | 64 | 2,000 | 180,000 |
| --- | ---: | ---: | ---: | ---: |
| dynamic PIE | 0.900, 0.833 | 0.929, 0.846 | 0.984, 0.867 | 0.986, 0.938 |
| with a control probe a worker | 0.818, 0.833 | 0.850, 0.778 | 0.971, 0.846 | 0.989, 0.964 |
| with a general-dynamic TLS probe a worker | 0.818, 0.833 | 0.850, 0.778 | 0.946, 0.846 | 0.987, 0.969 |
| with a local-dynamic TLS probe a worker | 0.818, 0.833 | 0.850, 0.778 | 1.000, 0.846 | 0.986, 0.958 |
| with an imported general-dynamic TLS probe a worker | 0.818, 0.833 | 0.864, 0.778 | 1.012, 0.830 | 0.996, 0.963 |
| static executable | 0.766, 0.566 | 0.763, 0.570 | 0.847, 0.602 | 0.986, 0.919 |
| static PIE | 0.810, 0.565 | 0.800, 0.564 | 0.870, 0.600 | 0.993, 0.908 |
| shared library | 0.909, 0.833 | 0.923, 0.857 | 0.992, 0.932 | 0.993, 0.969 |

In microseconds, the static executables, whose runtime's 2,323 atoms are mixed blocks: count 18.4 (18.1 to 18.7), 18.6
and 30.1 for 1, 64 and 2,000 workers become 14.1 (14.0 to 14.4), 14.2 and 25.5; layout 10.6 (10.4 to 10.8), 10.7 and
12.3 become 6.0 (5.9 to 6.0), 6.1 and 7.4. A dynamic PIE of 180,000 workers, nearly all runs: count 1,496.6 (1,481.6 to
1,502.1) to 1,475.6 (1,462.8 to 1,481.7), layout 321.5 (318.3 to 334.9) to 301.6 (296.5 to 321.9). The whole write is
0.910 to 1.000 of main's.

The one count above 1 is a link of 2,000 workers with a probe each, and those are bimodal by both compilers, about 1 us
apart, a process in one mode or the other: 24.9, 24.9, 24.9, 25.0, 26.0, 26.0, 26.0 by main and 24.4, 24.4, 25.2, 25.3,
25.3, 25.3, 25.4 by the change in `g6`. `g4` is the dynamic links again, 15 rounds, main against `head4` (the same
count): with a control probe, main's runs are 17.2 to 17.5 or 18.1 to 18.4 and the change's 16.6 to 16.9 or 17.5 to
18.0. Each mode is lower by the change; a median of seven lands in either.

`gate/phases.py` prints every phase. The phases the change doesn't touch move by as much between gates of the same two
binaries: a dynamic PIE of 180,000 workers' `chunks` is 0.998 of main's in `g3` and 1.018 in `g4`, both by `head4`.

### Four lanes, CPUs 2 to 5 (`gate/g7.md`, seven rounds)

| Link | Count, main | Count, change | | Layout, main | Layout, change | |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| static executable, 1 | 6.7 (6.6-6.9) | 5.7 (5.6-5.8) | 0.851 | 3.5 (3.5-3.5) | 2.6 (2.5-2.7) | 0.743 |
| static executable, 2,000 | 15.1 (14.1-15.3) | 12.2 (11.7-13.0) | 0.808 | 6.0 (5.9-6.1) | 3.9 (3.8-4.0) | 0.650 |
| static executable, 180,000 | 598.4 (593.3-612.2) | 577.6 (565.3-598.8) | 0.965 | 158.4 (154.5-163.3) | 162.9 (156.2-165.5) | 1.028 |
| dynamic PIE, 64 | 1.8 (1.8-1.9) | 1.9 (1.9-2.4) | 1.056 | 1.4 (1.4-1.5) | 1.4 (1.4-2.3) | 1.000 |
| dynamic PIE, 180,000 | 663.0 (653.7-677.6) | 611.6 (591.5-638.3) | 0.922 | 155.5 (150.5-160.8) | 150.8 (142.2-156.0) | 0.970 |
| shared library, 2,000 | 21.3 (21.2-21.7) | 21.6 (21.5-21.8) | 1.014 | 4.9 (4.9-5.1) | 4.8 (4.8-4.9) | 0.980 |

Count: 0.808 to 1.056, 5 of 32 above 1. Layout: 0.650 to 1.028, 3 above. Whole write: 0.942 to 1.022, 6 above. The
counts above 1: a dynamic PIE of 64 workers (1.056) and of 1 with a control probe (1.053), a shared library of 2,000
(1.014) and of 180,000 (1.008), 180,000 workers with an imported TLS probe (1.003). The layouts: a static executable of
180,000 (1.028), 180,000 with an imported TLS probe (1.004), a shared library of 180,000 (1.002). The three at 180,000
workers are inside the rounds' ranges. The two that repeat in `g5` and `g7` were profiled on four lanes
(`gate/prof4.sh`, `profile/raw.tar.xz`):

- A dynamic PIE of 64 workers (`p3`), 161 atoms, 40 a lane: 1.8 us against 1.9. The process takes fewer cycles by the
  change (95.3 to 93.8 million, 166.5 to 152.2 million instructions) and the count fewer samples (137 to 118, the atoms'
  loop 62 to 37); half of either's cycles are `lane_wait`. Under `perf stat` the same link's count is 2.0 to 2.1 us by
  main and 1.9 to 2.0 by the change. The 0.1 us is in the lanes' wake and join, not in the count's work, and four
  lanes are slower than one for this link by both (1.4 and 1.3 us on one lane).
- A shared library of 2,000 workers (`p4`): 21.2 us against 21.5 to 21.8. The atoms' loop is 10 samples of the count's
  566 by main and 9 by the change; the rest of the count, the fixups' loop, which the change doesn't touch, is 556
  against 586 (a sample every 20,011 cycles, so one run's 556 is known to about 24). On one lane the same link's count
  is 51.5 to 51.1 us. Not explained further; it is not the atoms' loop.

## Under perf, one lane

`gate/prof.sh`, three `perf stat` runs and one profile each (`profile/stats.py`, `profile/split.py`), main against the
change as proposed:

| Link | Cycles, millions | Instructions | Count's atoms, samples | Count's fixups | Placement |
| --- | ---: | ---: | ---: | ---: | ---: |
| static executable, 1 worker (`p6`) | 50.1 to 45.0 | 191.2 to 158.5 | 66 to 30 | 35 to 43 | 91 to 49 |
| dynamic PIE, 180,000 workers (`p7`) | 11,496.2 to 11,403.0 | 49,595.3 to 49,396.8 | 3,304 to 2,770 | 14,353 to 14,042 | 4,059 to 4,151 |

`p1` and `p2` are the same two links by `head3`.

## The bytes

The 18 outputs of the census's links, each at Tier 0 and Tier 1 (and Lua as a shared library), are the same files by
main's writer and by the change's, on four lanes and on one. `test-executable`, `test-dynamic --cross-check`,
`test-static --cross-check`, `test-link` and `test-foreign --cross-check` pass, also built with the address and memory
sanitizers. `test-executable` checks each class's row of the tables against the functions they replace in the loops
(`executable_class_section`, `link_class_is_array`, `link_class_is_zero_fill`, `executable_bucket`).

## What stays one at a time

A refused atom, an `.init_array` or `.fini_array` entry with a priority, a bucket whose total wraps: each ends the
link or is placed by `executable_place_prioritized`. And each lane's add to its bucket, a load and a store, for the
gather's and the scatter's cost above.

`gate/raw.tar.xz` has every run's output, `profile/raw.tar.xz` the profiles.
