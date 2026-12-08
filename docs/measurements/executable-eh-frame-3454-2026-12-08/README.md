# `.eh_frame`'s reader: the table entries by one vector pass, the walk kept for the count (buster#3454)

2026-12-08. Ryzen 7 9700X (`benchpress`), Release builds, every build and run under the host's lock, a hold a run.
For [buster#3454](https://github.com/buster14a/buster/issues/3454)'s `executable_eh_frame_walk` under
[buster#2924](https://github.com/buster14a/buster/issues/2924)'s rule: a scalar route goes once the vector path is at
least as fast at every size, and where the scalar route wins it stays, with the measurements here.

The linker reads each `.eh_frame` atom twice (`executable_impl.c`): the count phase counts its FDEs and checks its
records, and the dynamic phase writes `.eh_frame_hdr`'s table entry for each FDE. On main an atom of one CIE and its
FDEs, each with one `PC32` fixup, is counted from its fixups, 16 at a time (`executable_eh_frame_fdes`), and its
entries written from the fixups' columns (`executable_eh_frame_entries`). Any other atom (a second CIE, a CIE with a
personality, FDEs with an LSDA's fixup, a terminator before the end) went to `executable_eh_frame_walk`, record by
record, in both phases.

The result, in short:

- **The walk's table entries go.** Every atom's entries now come from one vector pass over its fixups; a walked atom's
  count leaves a byte a fixup (1 for an FDE's `pc_begin`), and the entries pass compresses each group of 16 fixups by
  those bytes. The count and the entries together, which every link runs for every atom, take 0.60 to 0.90 of main's
  time for the walked shapes at every size, and an atom of one CIE and its FDEs takes 0.86 to 0.91 (gate `gw3`).
- **The walk stays for the count** of atoms that aren't one CIE and its FDEs. Five vector forms of that count were
  built and gated (`ge1` to `ge5`): the best takes 0.30 of the walk's time at 1,024 FDEs an atom and 1.66 to 1.87
  times at two, and none is at least as fast at every size. With the mark's store an FDE the walk's count pass alone
  is 1.4 to 7.2% slower than main's (the sum above includes it).

## Reach, counted first

`patches/census.patch` on main `6f306817` (a Develop build in the session's container: gcc 13.3.0, clang 23.1.6,
glibc 2.39) prints each `.eh_frame` atom's shape from `executable_count_frames` with `BUSTER_CENSUS_FRAMES` set; the lines
are `reach/*.census` (`walked=1` is an atom the walk read).

| Link | atoms of one CIE and its FDEs | their FDEs | walked atoms | their FDEs |
| --- | ---: | ---: | ---: | ---: |
| `hello.c`, dynamic PIE (`compiler -o`) | 2 | 2 | 1 | 0 |
| `hello.c`, `-static` | 385 | 988 | 11 | 57 |
| `hello.c`, `-static-pie` | 387 | 990 | 9 | 55 |
| `a.cc` + `b.cc` (exceptions), g++ `-O2`, dynamic (`link-foreign`) | 1 | 1 | 3 | 12 |
| the same, g++ `-O0` | 1 | 1 | 3 | 142 |
| the same, clang++ `-O2` | 1 | 1 | 3 | 14 |
| the same, clang++ `-O0` | 1 | 1 | 3 | 131 |
| the same, g++ `-O2`, `-static` with libstdc++ | 413 | 1,125 | 27 | 654 |

One walked atom of each dynamic link is `crtend.o`'s terminator, 4 bytes and no FDE. So a C link's walked atoms are
a few of the static runtime's members, and each C++ object's `.eh_frame` here is walked: two CIEs, the second with a
personality (`cies=2 cie_fixups=1` in the census lines). The `-fPIC` links (`reach/dyn-*-O2-fPIC.census`) are as the
`-O2` ones.

## The benchmark

`benchmark-executable --only unwind` (added by `patches/eb0.patch`; in the pull request with `eb2`'s rows) makes
`.eh_frame` atoms by hand in six shapes, of 1, 2, 3, 4, 8, 16, 17, 32, 64, 256 and 1,024 FDEs an atom, about 4,096
FDEs a row, and reports ns per FDE, the median of its runs:

| Name here | Shape | Read on main by |
| --- | --- | --- |
| plain | a CIE and its FDEs, as a C object has | the vector path |
| half | two CIEs, the second with a personality and half the FDEs, each with an LSDA (a C++ object at `-O2`) | the walk |
| few | the same, one FDE in 16 (a C++ object at `-O0`) | the walk |
| all | a CIE with a personality, every FDE with an LSDA (libstdc++'s members) | the walk |
| some | the same, two FDEs in three with an LSDA's fixup | the walk |
| two | two CIEs, no LSDA (an assembly member) | the walk |

With one FDE an atom, `half`, `few` and `two` have no second CIE: plain atoms.

A `count` row is the count pass alone. An `entries` row is **the count and then the entries**: atom by atom in
`eb0`'s rows (gates `ge1` to `ge5` and `gw1`), and the count over every atom and then the entries over every atom, as
the link's two phases run them, in `eb2`'s (gates `gw2` and `gw3`). The second form matters for the hybrid: an atom's
16-byte load of marks right after the walk's byte stores waits for them in the first form, as no link does.

## The builds

`scripts/mke.sh` and `scripts/mkw.sh` build a commit with a patch (`./build.sh --config Release`), and `mkw.sh` links
it again at four other placements of `executable_benchmark.c`'s code (`./build.sh shifts`: 64, 448, 1,024 and 2,560
bytes). `gates/compilers.sha256` has the compilers' SHA-256. The executable's source files are the same at
`eb8621e6`, `6f306817` and `4c15876a`, the main the pull request is based on.

On `eb8621e6007f74b33963585bd5dd4d010f0982d9`, one placement each:

- `eb0`: main with the benchmark's shape rows (`patches/eb0.patch`). The base of `ge1` to `ge5`.
- `eh1` (v1): one reader for every atom. Each fixup is a candidate FDE 8 bytes before its field, 16 at a time, their
  lengths and CIE pointers gathered (`vpgatherdq`); a fixup inside the record before it (an LSDA's) is found by a
  carry over the group's bits; at a candidate that isn't the next FDE, the records there (CIEs, the end) are read out
  of line and the group started again. A non-plain atom's entries read its records a second time.
- `eh2` (v2): after the records that aren't FDEs, the group's later candidates go on from the next FDE, their heads
  already gathered.
- `eh3` (v3): the count leaves a bit a fixup (a word per 16), and the entries pass is from the fixups' columns
  compressed by those words, for every atom.
- `eh4` (v4): the gathers replaced by one 8-byte load a candidate, merged in registers (a `vpgatherdq` of eight is
  microcoded on Zen 5); a group's state at a stop kept in registers.
- `eh5` (v5): the groups pass a CIE by its length alone, and the CIEs' augmentations are parsed at the read's end, so
  that no call has the groups' vectors spilled around it.
- `patches/eh6.patch` is `eh5` with the entries' references loaded four at a time; it was built and tested in the
  session's container and not gated.

On `6f3068177af1433a31534b6bf546e29a71418b90`, five placements each:

- `eb1`: main with `patches/eb0.patch`. The base of `gw1`.
- `eb2`: main with `patches/eb2.patch` (the count over every atom, then the entries). The base of `gw2` and `gw3`.
- `ew1`: the hybrid. `executable_eh_frame_fdes` counts a plain atom as on main; the walk counts the others and leaves
  a bit a fixup; one entries pass for every atom, the references loaded four at a time into registers.
- `ew2`: a byte a fixup in place of the bit, zeroed 64 at a time before the walk, and the walk out of line.
- `ew3`: `ew2` with the walk's fixup columns taken from the atom's first fixup, one index for the offsets, the kinds
  and the marks. The pull request's reader is this one (`patches/ew3.patch`).

## The vector forms of the count (`ge1` to `ge5`)

`scripts/rune.sh`: each compiler in turn on CPU 2, three rounds, a hold a run. Head over `eb0`, each the median of the
three rounds, the range over the sizes with the size at each end (`scripts/shapes.py GATE BASE HEAD`); the `entries`
rows are the count and the entries, atom by atom. The walked shapes' rows exclude the one-FDE atoms of `half`, `few`
and `two`, which are plain.

| Gate, head | plain, count | plain, entries | walked shapes, count | walked shapes, entries |
| --- | --- | --- | --- | --- |
| `ge1`, `eh1` | 1.64 (16) to 3.46 (1,024) | 1.27 to 1.81 | 0.89 (`all`, 8) to 2.46 (`all`, 1,024) | 0.51 (`two`, 64) to 2.83 (`half`, 2) |
| `ge2`, `eh2` | 1.21 (16) to 1.35 (1) | 1.11 to 1.23 | 0.37 (`few`, 1,024) to 1.74 (`half`, 2) | 0.35 (`two`, 256) to 2.13 (`half`, 2) |
| `ge3`, `eh3` | 1.25 (16) to 1.43 (1,024) | 1.17 to 1.32 | 0.41 (`few`, 1,024) to 1.78 (`half` and `few`, 2) | 0.38 (`two`, 256) to 1.15 (`half`, 2) |
| `ge4`, `eh4` | 1.03 (1,024) to 1.36 (1) | 1.03 to 1.20 | 0.30 (`two`, 1,024) to 1.85 (`few`, 2) | 0.34 (`two`, 256) to 1.19 (`few`, 2) |
| `ge5`, `eh4` | 1.06 (256) to 1.37 (1) | 1.03 to 1.21 | 0.31 (`few` and `two`, 1,024) to 1.87 (`few`, 2) | 0.34 (`two`, 1,024) to 1.20 (`few`, 2) |
| `ge5`, `eh5` | 0.99 (1,024) to 1.08 (1) | 1.03 to 1.12 | 0.30 (`few`, 1,024) to 1.87 (`half`, 2) | 0.34 (`two`, 256) to 1.23 (`half`, 2) |

`gates/ge4-summary.txt` and `gates/ge5-summary.txt` have every row (`scripts/gesum.py`).

The vector count wins big atoms by a factor of two to three and loses small ones: `eh5`'s count of a two-CIE atom of
two FDEs takes 1.66 (`two`) to 1.87 times the walk's, and a personality CIE's one-FDE atom 1.15 times. A C++ object's
atoms at `-O2` are small (8 and 4 FDEs in the census's g++ link, `reach/dyn-g-O2.census`), so the small sizes are
not a corner.

Why, from `profiles/` (`scripts/pe.sh`: one row repeated, `perf stat` then cycle samples, by builds with
`scripts/diag.py`'s row selector): for the row `two`, 2 FDEs an atom, `eb0` retires 316.8 G instructions in 45.8 G
cycles and `eh5` 264.5 G in 58.8 G (`eb0-5-2.stat`, `eh5-5-2.stat`): fewer instructions, more cycles. `eh5` counts
215 G dispatch slots lost to backend stalls where `eb0` counts 79 G, and 295 M `ls_bad_status2.stli_other` (loads
held by an older store they couldn't forward from) where `eb0` has 6.4 M. A small atom's vector read is one long
chain: the fixups' offsets, then the candidates' heads loaded through them, then the compares, a mask to a general
register, and at the second CIE a stop that reads records and goes back into the vectors; the walk's chain for the
same two FDEs is two lengths. `scripts/ps.sh` samples the `stli_other` event by address (`*.stli`) and
`scripts/pj.sh` IBS's ops with each one's own wait (`*.ibs`); `scripts/pk.sh` looked for IBS's cancelled-forward
bit, which no sampled load had set (`*.stc` are empty; `*.stc.sample` is a record as perf prints it).

## The hybrid (`gw1` to `gw3`)

`scripts/gatew.sh`: each compiler and its four placements in turn on CPU 2, three rounds, a hold a run, the
compilers' order rotated every round; 15 readings a row and side. Head over base, each the median of the 15, the range
over the sizes (`scripts/shapes.py GATE BASE HEAD 1`):

| Gate | plain, count | plain, count + entries | walked shapes, count | walked shapes, count + entries |
| --- | --- | --- | --- | --- |
| `gw1`, `ew1` over `eb1` | 0.99 to 1.04 | 0.90 to 1.06 | 1.06 to 1.20 | 0.61 to 0.90 |
| `gw2`, `ew2` over `eb2` | 0.97 to 1.01 | 0.85 to 0.91 | 1.08 to 1.39 | 0.65 to 0.92 |
| `gw3`, `ew3` over `eb2` | 0.98 to 1.01 | 0.86 to 0.91 | 1.01 to 1.07 | 0.60 to 0.90 |

What each step found:

- **`ew1`**: with the walk inlined into `executable_eh_frame` and that function out of line, a plain atom's count
  paid for the walk's registers (1.03 at one FDE, 1.04 at 32), and the bit words, kept in a register and stored a word
  per 16 fixups, cost the walk's count 6 to 20%. A plain atom's count and entries lost at 1 to 3 FDEs (1.06, 1.05 and
  1.04) in `eb1`'s atom-by-atom rows.
- **`ew2`**: the walk out of line put the plain count back (0.97 to 1.01). The bytes made the walk's count worse, 1.08
  to 1.39: with the marks' pointer and a null test for it live, clang kept `count` and `next_cie` on the stack
  (`asm/walk-ew2.s`: 30 instructions name `rsp`, 24 in main's walk), a store and a load an FDE in the loop's chain.
- **`ew3`**: the fixup columns taken from the atom's first fixup leave one index for three columns and no null test;
  `count` is in a register again (`asm/walk-ew3.s`: 14 instructions name `rsp`). What the walk's count still pays is
  the marks: a masked 64-byte store of zeros an atom (`bzhi`, `vmovdqu8`), and `movb $1` an FDE.

`gw3`, ns per FDE, `eb2` → `ew3` (the ratio), the medians of 15. The count pass:

| FDEs an atom | plain | half | few | all | some | two |
| ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| 1 | 9.29 → 9.19 (0.989) | 9.24 → 9.18 (0.993) | 9.24 → 9.18 (0.994) | 22.24 → 23.40 (1.052) | 22.25 → 23.38 (1.051) | 9.23 → 9.18 (0.995) |
| 2 | 4.93 → 4.89 (0.993) | 12.65 → 13.38 (1.058) | 12.62 → 13.42 (1.063) | 11.73 → 12.51 (1.066) | 11.73 → 12.53 (1.068) | 11.26 → 12.05 (1.070) |
| 3 | 3.41 → 3.44 (1.008) | 8.83 → 9.39 (1.063) | 8.82 → 9.40 (1.066) | 8.45 → 8.89 (1.051) | 8.40 → 8.84 (1.052) | 7.90 → 8.40 (1.064) |
| 4 | 2.64 → 2.64 (0.998) | 7.00 → 7.42 (1.060) | 6.97 → 7.32 (1.050) | 7.39 → 7.70 (1.042) | 6.70 → 7.03 (1.050) | 6.28 → 6.62 (1.053) |
| 8 | 1.46 → 1.45 (0.995) | 4.59 → 4.73 (1.030) | 4.56 → 4.71 (1.032) | 4.45 → 4.66 (1.048) | 4.37 → 4.65 (1.063) | 3.79 → 3.96 (1.046) |
| 16 | 0.88 → 0.86 (0.978) | 3.01 → 3.06 (1.014) | 3.06 → 3.14 (1.024) | 2.75 → 2.83 (1.030) | 2.70 → 2.82 (1.044) | 2.88 → 2.96 (1.026) |
| 17 | 0.93 → 0.91 (0.982) | 2.87 → 2.94 (1.025) | 2.96 → 3.05 (1.031) | 2.66 → 2.77 (1.041) | 2.61 → 2.75 (1.051) | 2.68 → 2.77 (1.033) |
| 32 | 0.60 → 0.59 (0.975) | 2.23 → 2.31 (1.034) | 2.21 → 2.27 (1.030) | 2.04 → 2.13 (1.046) | 2.02 → 2.12 (1.052) | 2.18 → 2.22 (1.021) |
| 64 | 0.48 → 0.48 (0.990) | 1.87 → 1.93 (1.033) | 1.94 → 2.01 (1.038) | 1.85 → 1.94 (1.048) | 1.81 → 1.90 (1.049) | 1.78 → 1.83 (1.030) |
| 256 | 0.40 → 0.40 (0.980) | 1.55 → 1.59 (1.028) | 1.63 → 1.68 (1.028) | 1.40 → 1.48 (1.059) | 1.36 → 1.44 (1.057) | 1.49 → 1.54 (1.034) |
| 1,024 | 0.38 → 0.37 (0.987) | 1.43 → 1.48 (1.033) | 1.54 → 1.59 (1.031) | 1.30 → 1.38 (1.061) | 1.26 → 1.35 (1.072) | 1.38 → 1.42 (1.028) |

The count and then the entries:

| FDEs an atom | plain | half | few | all | some | two |
| ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| 1 | 17.80 → 15.35 (0.862) | 17.74 → 15.35 (0.865) | 17.74 → 15.34 (0.865) | 33.18 → 29.84 (0.899) | 33.17 → 29.82 (0.899) | 17.75 → 15.34 (0.864) |
| 2 | 9.10 → 8.08 (0.888) | 21.59 → 16.67 (0.772) | 21.57 → 16.63 (0.771) | 18.17 → 15.74 (0.866) | 18.15 → 15.74 (0.867) | 18.90 → 15.25 (0.807) |
| 3 | 6.29 → 5.59 (0.889) | 15.39 → 11.67 (0.759) | 15.34 → 11.69 (0.762) | 13.31 → 11.11 (0.835) | 13.31 → 11.05 (0.830) | 13.62 → 10.62 (0.780) |
| 4 | 5.07 → 4.34 (0.856) | 12.42 → 9.12 (0.734) | 12.37 → 9.03 (0.730) | 11.55 → 9.44 (0.817) | 10.88 → 8.72 (0.802) | 11.01 → 8.30 (0.754) |
| 8 | 2.77 → 2.45 (0.885) | 8.23 → 5.80 (0.705) | 8.22 → 5.79 (0.705) | 7.49 → 5.72 (0.764) | 7.42 → 5.80 (0.782) | 7.12 → 5.03 (0.707) |
| 16 | 1.65 → 1.48 (0.899) | 5.91 → 4.06 (0.687) | 5.81 → 4.17 (0.718) | 5.44 → 3.84 (0.706) | 5.33 → 3.88 (0.727) | 5.46 → 3.58 (0.656) |
| 17 | 2.04 → 1.86 (0.912) | 5.71 → 3.93 (0.687) | 5.65 → 4.03 (0.712) | 5.31 → 4.10 (0.773) | 5.21 → 3.74 (0.719) | 5.33 → 3.74 (0.702) |
| 32 | 1.36 → 1.21 (0.885) | 4.71 → 3.12 (0.662) | 4.66 → 3.11 (0.666) | 4.62 → 3.13 (0.676) | 4.53 → 3.15 (0.695) | 4.51 → 2.83 (0.628) |
| 64 | 1.24 → 1.10 (0.885) | 4.25 → 2.76 (0.649) | 4.28 → 2.75 (0.642) | 4.21 → 2.97 (0.706) | 4.11 → 2.85 (0.694) | 4.03 → 2.43 (0.602) |
| 256 | 1.15 → 1.01 (0.880) | 3.73 → 2.43 (0.653) | 3.70 → 2.31 (0.624) | 3.58 → 2.54 (0.710) | 3.50 → 2.35 (0.672) | 3.57 → 2.14 (0.599) |
| 1,024 | 1.13 → 0.99 (0.877) | 3.51 → 2.31 (0.659) | 3.55 → 2.22 (0.624) | 3.44 → 2.45 (0.713) | 3.35 → 2.25 (0.674) | 3.37 → 2.02 (0.600) |

`gates/gw3-summary.txt` (`scripts/gwsum.py gw3 eb2 ew3`) has, for every row, the range of the ratio over the 15 pairs
of the same placement and round and over the five placements' medians. By the placements' medians: a plain atom's
count is 0.972 to 1.014 (the one above 1.008 is 3 FDEs an atom, 0.999 to 1.014) and its count and entries 0.854 to
0.920; a walked atom's count is 1.011 to 1.109, and its count and entries 0.593 to 0.925.

A plain atom's entries are faster though its fixups are read as on main: main stored each target's reference to the
stack, a lane at a time, and loaded the 16 together, and a 64-byte load after 4-byte stores cannot take its data from
them and waits for them to commit. `ew1` to `ew3` load each reference into its lane of a register (`vmovd` and three
`vpinsrd`, four at a time, as many fours as the group has).

## What stays, and why

The walk stays as the count of an atom that isn't one CIE and its FDEs, and its count pass alone is slower than
main's by the mark an FDE: 1.4 to 7.2% by `gw3`'s medians (0.04 to 0.8 ns an FDE, and 1.1 to 1.2 ns for a one-FDE atom with a
personality). It is not a route by size: every such atom takes it, and no vector form of that count is at least as
fast at every size (`ge5`: 0.30 to 1.87). The table entries of those atoms, which were the walk's second pass, are the
vector path's at every size, and the two passes together are 0.60 to 0.90 of main's.

[buster#4477](https://github.com/buster14a/buster/issues/4477) has what a vector form of the count would need.

## The generated programs' rows

`scripts/gprog.sh` (gate `gp1`): `benchmark-executable --only links --lanes 1` by `eb2` and `ew3` in turn on CPU 2,
three rounds, one placement. Its programs' `.eh_frame` atoms are each one CIE and its FDEs, and its rows time each
pass alone (the entries without the count). The medians of the three rounds, ns per FDE; `eb2` has main's four rows,
the vector path's and the walk forced on the same atoms, and `ew3` the count and the entries:

| Program | FDEs, atoms | count, `eb2` → `ew3` | entries, `eb2` → `ew3` | main's walk: count, entries |
| --- | --- | ---: | ---: | ---: |
| 1 worker | 11 in 4 | 4.83 → 4.87 (1.007) | 4.27 → 3.41 (0.798) | 4.29, 5.16 |
| 64 workers | 74 in 4 | 1.15 → 1.15 (1.002) | 1.32 → 1.10 (0.835) | 1.76, 2.73 |
| 2,000 workers | 2,010 in 10 | 0.61 → 0.61 (1.000) | 0.92 → 0.73 (0.786) | 1.41, 2.17 |
| 180,000 workers | 180,010 in 900 | 0.65 → 0.64 (0.986) | 1.00 → 0.87 (0.871) | 1.41, 2.28 |

The count's code is main's in both; its rows differ by 1.4% at most over three rounds of one placement. On the
one-worker program's four atoms main's walk counts in 4.29 ns an FDE where its vector path takes 4.83: that is main's,
and the pull request doesn't change which atoms take the vector path.

## Planted faults

`scripts/mutw.py` plants 12 faults in `ew3`'s reader, one at a time (`scripts/mutw.sh`, Develop builds in the
session's container), and `test-executable` must fail for each: `mutations.status` has each fault's exit status and the
scanner's line. All 12 fail it: 11 by the scanner's checks (17 to 851 of 18,736), and fault 5 (the wide addends' mask
left uncompressed) by a crash, exit 139.

## Files

- `patches/`: the census, the benchmark's bases and each form, as `git diff`s on the commits above.
- `scripts/`: the builds (`mke.sh`, `mkw.sh`, `mkd.sh` with `diag.py`), the gates (`rune.sh`, `gatew.sh`,
  `gprog.sh`), the chains that ran them one after another (`chain*.sh`), the summaries (`gesum.py`, `gwsum.py`,
  `gwshort.py`, `shapes.py`), the profiles (`pe.sh`, `ps.sh`, `pj.sh`, `pj.py`, `pk.sh`, `pk.py`), the walk's
  disassembly (`asmw.sh`) and the planted faults (`mutw.py`, `mutw.sh`).
- `gates/`: each gate's logs, `NAME[sSHIFT]-ROUND.txt`, with the lock's waiting lines as printed; the summaries; the
  compilers' hashes.
- `profiles/`: `NAME-SHAPE-FDES.stat` (counters), `.out` (the row), `.syms` (samples by symbol), `.ann` (annotated
  instructions); shapes are numbered in the table's order from 0.
- `asm/`: `executable_eh_frame_walk` as built in `eb2`, `ew2` and `ew3`.
- `reach/`: the census lines and the C++ link's sources.
