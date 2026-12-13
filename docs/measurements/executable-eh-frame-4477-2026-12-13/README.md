# `.eh_frame`'s count of the atoms the walk reads, as vectors: none at least as fast at every size (buster#4477)

2026-12-13. Ryzen 7 9700X (`benchpress`), Release builds, every build and run under the host's lock, a hold a run.
For [buster#4477](https://github.com/buster14a/buster/issues/4477): a vector form of the count that
`executable_eh_frame_walk` does for the `.eh_frame` atoms that aren't one CIE and its FDEs, to replace it under
[buster#2924](https://github.com/buster14a/buster/issues/2924)'s rule, at least as fast at every size with no routing
by size. The base is main `1ef26815` (`bin/base`); each form is a `git diff` on it in `patches/`.

The result, in short:

- **No form is at least as fast as the walk at every size, so the walk stays.** Seven vector forms were built and
  gated (`v1` to `v7`), on top of #3454's five (`executable-eh-frame-3454-2026-12-08`). Each wins some shapes and
  sizes and loses others; the closest (`v5`, `v7`) win the personality shapes up to 8 FDEs an atom (0.58 to 0.96) and
  the two-CIE shapes from 32 FDEs (0.43 to 0.83), and lose the plain atoms at every size (1.06 to 2.1), which a form
  that replaces both the walk and `executable_eh_frame_fdes` must also win, and the two-CIE shapes with an LSDA at 2 to
  16 FDEs (1.07 to 1.8).
- **Why, from the counters:** on small atoms main retires 4.6 to 6.0 instructions a cycle: the walk's chain is its
  records' lengths, a load and an add each, with every branch predicted, so the core runs several atoms' walks at once.
  On a two-CIE atom of two FDEs the vector forms retire 0.59 to 0.65 of main's instructions at 2.6 to 3.0 a cycle and
  take 1.08 to 1.25 of its cycles (`stats/`): their chain is loads, gathers, compares, masks moved to general registers
  and lanes extracted, and the stop at the second CIE puts a record read and a group's second pass on it (`v4` takes
  42.7 ns an atom of `half` at 2 FDEs, main 27.1). On the plain atoms they retire as many instructions as main.
- **The CIE parse is the walk's biggest cost on small atoms** (48% of its cycles on a two-CIE atom of two FDEs, #3454's
  `profiles/eb0-5-2.syms`), and an exact cache of the CIEs found indexable removes it: a record byte for byte the same
  as one of the last two found, length and all, is indexable. On main's own walk and vector path (`c1`, nothing else
  changed) that takes 0.50 to 0.65 of main's time at 1 to 2 FDEs an atom in every shape. It is a change to the scalar
  route, not a vector form of it, so it doesn't answer #4477; it is here as what the measurements found.

## The benchmark

`benchmark-executable --only unwind` (#3454's rows): six shapes of 1 to 1,024 FDEs an atom, about 4,096 FDEs a row, ns
per FDE, the median of 11 runs; a `count` row is the count pass alone, an `entries` row the count and then the entries.

| Name | Shape | Read on main by |
| --- | --- | --- |
| plain | a CIE and its FDEs | the vector path |
| half | two CIEs, the second with a personality and half the FDEs, each with an LSDA | the walk |
| few | the same, one FDE in 16 | the walk |
| all | a CIE with a personality, every FDE with an LSDA | the walk |
| some | the same, two FDEs in three with an LSDA's fixup | the walk |
| two | two CIEs, no LSDA | the walk |

`scripts/ab.sh OUT ROUNDS NAME...` runs each build in turn on CPU 2, the order rotated every round, a hold a run;
`scripts/variant.sh` and `scripts/multi.sh` build a tree first. `scripts/sum.py` and `scripts/table.py` give each row's
head over base, the medians over the rounds. Every gate here is one interleaved round unless said (`gates/`), so a
ratio within 0.03 of 1 isn't a difference; the losses below are 0.06 to 1.1 over.

## The forms

Every form reads every `.eh_frame` atom (a plain one too: there is one reader, and an atom whose fixups are all its
FDEs' plain PC32s is `plain`, whose entries need no marks), passes `test-executable`'s scanner (3,120 atoms) changed to
its contract, and keeps the walk's results: the count, the refusals and the marks.

- `v1`: one reader an atom. 16 fixups at a time, each a candidate FDE 8 bytes before its field, heads gathered; a
  fixup inside the record before it (an LSDA's, a personality's) found by a carry over the group's bits (#3454's
  alternation); a candidate that isn't the next FDE stops the group, which reads the records there (CIEs, the end) by
  themselves and goes on in registers. The CIEs parsed from a register's 64 bytes: zero bytes and LEB128 ends as bits,
  each field a `tzcnt`.
- `v2`: `v1` with main's scalar CIE parse, to price the vector parse.
- `v3`: `v2` reading one record at the start (a second CIE is the groups' to find), the pointer check against the first
  CIE without a loop, and plainness from the count. Counted (`stats/st1`), not gated.
- `v4`: `v3` with the vector parse again behind an exact cache of the last two CIEs found indexable (`c1`'s), a group
  that is all plain FDEs in one compare, and the marks written only once a group isn't (the groups before backfilled).
- `v5`: the atoms read together, as the issue suggests: a lane's share's fixups 16 to a group, as many atoms' as fit,
  each lane taking its atom's size, first record's end and CIEs from the group's table of its atoms, heads gathered by
  64-bit address; the carry and the stops segmented by atom. `executable_count_frames` reads its share in one call,
  and every atom's marks are one after another. Adds a test that reads 96 random atoms together from 40 places in the
  list against each read alone.
- `v6`: `v5` with an atom's full groups read without the table, its read begun and ended where its fixups do, and a
  stop whose record before it ends at a CIE resolved in vectors: the record there is gathered for every atom's first
  stop at once, and a CIE that ends where the candidate starts goes before it, or one that holds the candidate stands
  in its lane.
- `v7`: `v6` with an atom's full groups gathered by 32-bit index from its bytes (`vpgatherdq`) rather than by 64-bit
  address (`vpgatherqq`).
- `c1`: main with the CIE cache alone (a thread-local cache here, for the measurement).

## The count pass

Head over main, the count rows (`scripts/table.py count`):

| Shape | Form | 1 | 2 | 4 | 16 | 256 | 1,024 |
| --- | --- | ---: | ---: | ---: | ---: | ---: | ---: |
| plain | v1 | 2.73 | 2.68 | 2.56 | 2.25 | 1.40 | 1.32 |
| plain | v2 | 1.63 | 1.61 | 1.55 | 1.37 | 1.29 | 1.28 |
| plain | v4 | 1.31 | 1.27 | 1.29 | 1.21 | 1.35 | 1.38 |
| plain | v5 | 1.10 | 1.09 | 1.11 | 1.25 | 2.02 | 2.11 |
| plain | v6 | 1.38 | 1.41 | 1.46 | 1.24 | 1.79 | 1.87 |
| plain | v7 | 1.23 | 1.24 | 1.28 | 1.06 | 1.52 | 1.55 |
| plain | c1 | 0.65 | 0.63 | 0.64 | 0.69 | 0.98 | 1.01 |
| half | v2 | 1.64 | 1.63 | 1.49 | 1.21 | 0.70 | 0.66 |
| half | v4 | 1.33 | 1.57 | 1.45 | 1.27 | 0.81 | 0.77 |
| half | v5 | 1.07 | 1.24 | 1.26 | 1.20 | 1.02 | 0.98 |
| half | v6 | 1.41 | 1.22 | 1.60 | 1.80 | 1.00 | 1.00 |
| half | v7 | 1.23 | 1.07 | 1.38 | 1.55 | 0.83 | 0.80 |
| half | c1 | 0.64 | 0.54 | 0.60 | 0.79 | 1.00 | 1.15 |
| few | v2 | 1.61 | 1.64 | 1.51 | 0.91 | 0.42 | 0.36 |
| few | v4 | 1.30 | 1.49 | 1.43 | 0.92 | 0.42 | 0.39 |
| few | v5 | 1.09 | 1.25 | 1.22 | 1.07 | 0.63 | 0.59 |
| few | v7 | 1.22 | 1.07 | 1.23 | 1.41 | 0.52 | 0.46 |
| few | c1 | 0.64 | 0.54 | 0.59 | 0.78 | 0.99 | 1.01 |
| all | v2 | 0.94 | 0.89 | 0.83 | 0.95 | 1.02 | 1.05 |
| all | v4 | 0.82 | 0.85 | 0.71 | 0.89 | 1.10 | 1.13 |
| all | v5 | 0.58 | 0.65 | 0.68 | 0.99 | 1.40 | 1.44 |
| all | v7 | 0.65 | 0.75 | 0.81 | 1.10 | 1.21 | 1.20 |
| all | c1 | 0.50 | 0.52 | 0.57 | 0.75 | 1.07 | 1.09 |
| some | v2 | 0.94 | 0.89 | 0.87 | 0.78 | 0.86 | 0.88 |
| some | v4 | 0.77 | 0.81 | 0.77 | 0.75 | 0.99 | 1.03 |
| some | v5 | 0.58 | 0.65 | 0.60 | 0.86 | 1.18 | 1.24 |
| some | v7 | 0.65 | 0.75 | 0.75 | 0.96 | 1.02 | 1.02 |
| some | c1 | 0.50 | 0.52 | 0.55 | 0.75 | 1.01 | 1.02 |
| two | v2 | 1.62 | 1.38 | 1.34 | 0.84 | 0.39 | 0.36 |
| two | v4 | 1.31 | 1.31 | 1.32 | 0.84 | 0.42 | 0.39 |
| two | v5 | 1.10 | 1.24 | 1.23 | 1.00 | 0.59 | 0.58 |
| two | v6 | 1.20 | 0.93 | 1.05 | 1.01 | 0.48 | 0.45 |
| two | v7 | 1.23 | 0.94 | 1.05 | 1.01 | 0.47 | 0.43 |
| two | c1 | 0.65 | 0.59 | 0.64 | 0.82 | 0.98 | 0.97 |

The `entries` rows follow the count rows (`scripts/table.py entries`); every row of every gate is in `gates/`.

What each step found:

- **`v1` to `v2`:** the vector CIE parse cost 10 ns an atom of one FDE (25.3 against 15.0 ns an FDE). Its chain is a
  masked 64-byte load, the masks to general registers, the `tzcnt`s, then the data length's and the letters' masked
  loads, about 100 cycles; main's byte loop has the same work in a chain of predicted position adds.
- **`v2` to `v4`:** the cache and the one-compare group took the plain atom of one FDE from 1.63 to 1.31; a plain atom
  of 1,024 FDEs lost more (1.28 to 1.38): its group carried the general path's state, spilled (`fdes` and `carry` on the
  stack, `profiles/v4s-plain-1024.cycles.ann`), 80 instructions where main's has 50 (`profiles/bases-plain-1024.cycles.loop.ann`),
  both bound by the two gathers.
- **`v4` to `v5`:** reading atoms together took the personality shapes' small atoms to 0.58 (a group's work shared by
  four atoms) and the plain one-FDE atom to 1.10, and made every long atom slower (plain 1,024 at 2.11): each group
  built its table of atoms and every lane's values from it, about 80 instructions with spills, and gathered by
  64-bit address.
- **`v5` to `v6`:** the stops resolved in vectors took the two-CIE atom of 2 FDEs from 1.24 to 0.93; beginning and
  ending atoms in the stream, and the group inlined at two places, made the small atoms of the other shapes slower
  (1.38 for the plain one-FDE atom).
- **`v6` to `v7`:** gathering a long atom's heads by 32-bit index from its bytes took the plain 1,024-FDE row from 1.87
  to 1.55: a 64-bit-address gather (`vpgatherqq`, with its address arithmetic) costs more than `vpgatherdq` on Zen 5.

## The counters

`scripts/stat.sh OUT REPS ROW...`: `perf stat` of a build with `patches/sel-*.patch`, which runs one row
(`BUSTER_UNWIND_ROW=shape,fdes`) and repeats its count (`BUSTER_UNWIND_REPS`), for main (`bin/bases`) and a form.
The totals include the process's start and the row's setup, the same in both. Rows: 0,1 plain of one FDE; 1,2 half of
two; 3,1 all of one; 5,2 two of two.

| Row | Build | Cycles | Instructions | Per cycle | Mispredicts | Backend-stalled slots |
| --- | --- | ---: | ---: | ---: | ---: | ---: |
| 0,1 | main | 236 M | 1,090 M | 4.61 | 6,698 | 0.40 |
| 0,1 | v4 | 254 M | 1,079 M | 4.25 | 6,657 | 0.41 |
| 0,1 | v5 | 253 M | 1,145 M | 4.53 | 8,714 | 0.46 |
| 1,2 | main | 325 M | 1,822 M | 5.61 | 6,745 | 0.36 |
| 1,2 | v4 | 407 M | 1,069 M | 2.62 | 6,716 | 0.66 |
| 1,2 | v5 | 380 M | 1,138 M | 2.99 | 8,415 | 0.64 |
| 3,1 | main | 510 M | 3,056 M | 5.99 | 6,871 | 0.31 |
| 3,1 | v4 | 375 M | 1,294 M | 3.45 | 6,667 | 0.53 |
| 3,1 | v5 | 325 M | 1,351 M | 4.15 | 9,693 | 0.48 |
| 5,2 | main | 296 M | 1,623 M | 5.48 | 6,643 | 0.36 |
| 5,2 | v4 | 320 M | 952 M | 2.98 | 6,540 | 0.61 |
| 5,2 | v5 | 351 M | 1,061 M | 3.03 | 8,640 | 0.64 |

(`v4` and `main` from `stats/st4`, 40 repeats; `v5` from `stats/st5`; `stats/st1` has `v3` at 20.) No form
mispredicts: the rows' atoms are all alike, and main's branches are all predicted too. On the two-CIE atoms the forms
retire 0.59 to 0.65 of main's instructions and take 1.08 to 1.25 of its cycles. On the plain atom of one FDE `v4` and
`v5` retire as many instructions as main, which also parses the CIE that the cache saves them: their reading of the
atom, its group's share, its record at the start, its end and its CIE's check by the cache, costs what main's group
and parse do.

## The cache

`c1` keeps, for each lane's count (here a thread-local, reset where a lane's share and a benchmark run start), the
last two CIEs found indexable whose records are at most 64 bytes: a CIE whose record is the same, length and bytes, is
indexable without its parse; one that isn't is parsed, and kept if indexable. The parse reads only the record's bytes,
so the cache can't change a result. A link's CIEs are a few compilers', the same in every object (GCC's and clang's
`zR` CIE is 24 bytes, the `zPLR` one 32), so a lane parses a few CIEs in all. Over three interleaved rounds
(`gates/r78`, `r7`'s and `r8`'s runs), head over main:

| Shape | count, 1 | 2 | 4 | 16 | 256 | 1,024 | entries, 1 | 2 | 16 | 1,024 |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| plain | 0.64 | 0.62 | 0.63 | 0.68 | 0.97 | 1.00 | 0.79 | 0.78 | 0.81 | 1.00 |
| half | 0.64 | 0.54 | 0.60 | 0.79 | 1.00 | 1.15 | 0.79 | 0.63 | 0.84 | 1.09 |
| few | 0.64 | 0.55 | 0.59 | 0.78 | 0.99 | 1.01 | 0.79 | 0.63 | 0.82 | 1.01 |
| all | 0.51 | 0.52 | 0.56 | 0.76 | 1.07 | 1.09 | 0.61 | 0.61 | 0.82 | 1.04 |
| some | 0.51 | 0.52 | 0.55 | 0.75 | 1.01 | 1.02 | 0.61 | 0.62 | 0.82 | 1.00 |
| two | 0.64 | 0.59 | 0.64 | 0.82 | 1.03 | 1.04 | 0.79 | 0.68 | 0.86 | 1.02 |

The small atoms' gains are the parse saved; the long walked atoms read 1.07 to 1.15 in all three rounds, which their
CIEs (two an atom) can't cost, so it is the walk's loop as `c1` builds it: the cache's check is inlined into the walk
there, and nothing here looked at its code. That is a change to the scalar route, so it isn't #4477's answer; it would
be its own change, with the check out of the walk's loop and its own gates (rounds and placements).

## Checks

Each form passed `test-executable` (its `unwind scanner`, seeds 1, 2, 3, 5, 11, 77 and others); the forms from `v5` on
also the batch test. Planted faults in `v5`: the marks stored at an atom's lane 0 rather than its first lane, and an
atom's first lane taking its neighbour's end, both caught (411 failed checks each); dropping the segment break from the
carry, or the first lane from the carry's entry, wasn't, as the exact stop path reads those atoms' records itself
(slower, the same result). In `v6`, a found CIE recorded 4 bytes off was caught (177 failed checks).

## Files

- `patches/`: each form, `v1` to `v7`, and `c1`, as a `git diff` on `1ef26815`; `sel-*.patch`, the one-row selector,
  for main and for the forms' benchmark code.
- `scripts/`: `ab.sh`, `variant.sh`, `multi.sh` and `build3.sh` (builds and gates), `sum.py` and `table.py`
  (summaries), `stat.sh` (counters), `prof.sh` (profiles).
- `gates/`: each gate's runs, `NAME-ROUND.txt`, and `log`; `compilers.sha256`, the builds.
- `stats/`: `perf stat`'s output and the rows', a directory a run.
- `profiles/`: annotated instructions of the hot loops (`perf annotate`).
