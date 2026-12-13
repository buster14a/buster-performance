# `.eh_frame`'s CIEs parsed once a lane, by an exact cache (buster#5018)

2026-12-13. Ryzen 7 9700X (`benchpress`), Release builds, every build and run under the host's lock, a hold a run.
For [buster#5018](https://github.com/buster14a/buster/issues/5018): main `ffbd9ca9` (`main`) against main with
`cache.patch` (`cache2`, the pull request's change); `cache-first.patch` (`cache`) is the same change with the
benchmark's cache reset in both of its unwind passes, gated first (`gates/g1`).

The linker's count reads each `.eh_frame` atom's records, and parsed every CIE of every atom with
`executable_cie_indexable`, twice for an atom the vector path left to the walk. The change keeps, for each lane's
count, the last two CIEs it found indexable, whole records of at most 64 bytes, and checks a CIE against them in a
register each: one the same, length and bytes, is indexable without its parse (the parse reads only the record's
bytes). The check is out of line, after each loop: the vector path's after its groups, the walk's after its records.
[#4477's record](../executable-eh-frame-4477-2026-12-13) measured the same cache checked inside the walk's loop (`c1`):
its long walked rows read 1.07 to 1.15; checked after the loop they don't.

## The unwind rows

`scripts/gate.sh GATE ROUNDS unwind main cache2`: `benchmark-executable --only unwind` by each build and its four
placements of `executable_benchmark.c`'s code (`scripts/mk.sh`: `./build.sh shifts`, 64, 448, 1,024 and 2,560 bytes),
on CPU 2, `BUSTER_TEST_HOST_BUSY=0`, the builds' order rotated every round, three rounds: 15 readings a row and side.
`scripts/place.py` gives the median of the 15 same-placement-and-round ratios (`gates/g2-count.txt`,
`gates/g2-entries.txt`, which also have the range over the five placements' medians).

The count pass, `cache2` over `main`:

| Shape | 1 | 2 | 4 | 8 | 16 | 64 | 256 | 1,024 |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| plain | 0.70 | 0.68 | 0.68 | 0.66 | 0.71 | 0.92 | 0.97 | 0.99 |
| half | 0.70 | 0.55 | 0.59 | 0.73 | 0.78 | 0.91 | 0.96 | 0.99 |
| few | 0.70 | 0.55 | 0.58 | 0.70 | 0.76 | 0.91 | 0.97 | 0.99 |
| all | 0.50 | 0.52 | 0.57 | 0.67 | 0.76 | 0.88 | 0.96 | 0.98 |
| some | 0.50 | 0.52 | 0.56 | 0.70 | 0.77 | 0.87 | 0.95 | 0.98 |
| two | 0.70 | 0.59 | 0.63 | 0.76 | 0.80 | 0.95 | 0.96 | 0.99 |

The count and then the entries:

| Shape | 1 | 2 | 4 | 8 | 16 | 64 | 256 | 1,024 |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| plain | 0.83 | 0.81 | 0.80 | 0.80 | 0.82 | 0.96 | 0.98 | 1.00 |
| half | 0.83 | 0.64 | 0.67 | 0.78 | 0.83 | 0.94 | 0.97 | 0.99 |
| few | 0.83 | 0.64 | 0.66 | 0.75 | 0.82 | 0.94 | 0.97 | 0.99 |
| all | 0.60 | 0.61 | 0.65 | 0.73 | 0.82 | 0.92 | 0.97 | 0.99 |
| some | 0.61 | 0.61 | 0.65 | 0.75 | 0.83 | 0.91 | 0.96 | 0.98 |
| two | 0.83 | 0.68 | 0.71 | 0.81 | 0.83 | 0.97 | 0.97 | 0.99 |

No row's median is above 0.997; the highest placement's median is 1.019 (count) and 1.021 (count and entries), both
`half` at 1,024 FDEs an atom at the 64-byte placement, whose other four placements read 0.980 to 0.994.
`gates/g1-count.txt` has the first build's count rows, within 0.026 of these.

## The generated programs' rows

`benchmark-executable --only links --lanes 1` times the unwind passes over its generated programs' atoms, each one CIE
and its FDEs; its `entries` row is the entries pass alone, which the change doesn't touch (its function,
`executable_eh_frame_entries`, is the same instructions in both builds). `scripts/prog.py`:

| Program's FDEs, atoms | count, the five placements (`gates/p2`) | entries | count, at 16, 32, 48 bytes (`gates/p3`) | entries |
| --- | ---: | ---: | ---: | ---: |
| 11 in 4 | 0.804 | 1.079 | 0.893 | 0.942 |
| 74 in 4 | 0.901 | 1.048 | 0.954 | 0.970 |
| 2,010 in 10 | 0.962 | 0.996 | 0.980 | 0.986 |
| 180,010 in 900 | 0.971 | 1.010 | 0.981 | 0.987 |

The `shifts` placements move the code by multiples of 64 bytes, so they don't move it within its lines; the entries
function starts 16 bytes into a line in `main` and 32 in `cache2`. Linked again at 16, 32 and 48 bytes
(`scripts/fine.sh`), `main`'s own 11-FDE entries row reads 3.47, 3.28 and 3.34 ns an FDE against 3.03 at its plain
placement, and `cache2`'s 3.25, 3.03 and 3.28 against 3.26: the 1.05 to 1.08 of the entries rows at the 64-byte
placements is where that function falls in its lines, main's plain placement being its fastest.

## Checks

`test-executable` (seeds 1, 2, 3, 5, 11 and 77): the unwind scanner reads each of its 3,120 atoms with a fresh cache
and again with the CIEs that the atoms before it found, which must give the same count, plainness and marks; seed 11
fails `blocks` ("a symbol's value in the table"), as main `ffbd9ca9` does on the same seed. `test-dynamic`,
`test-static`, `test-link` and `test-foreign` pass (the container's Develop build).

## Files

- `cache.patch`: the change as measured, the pull request's commit; `cache-first.patch`, the first build's.
- `scripts/`: `mk.sh` (a tree, its build and four placements), `fine.sh` (three placements within a line), `gate.sh`
  (rounds over builds and placements), `place.py` and `prog.py` (summaries).
- `gates/`: each gate's runs, `NAME[sSHIFT]-ROUND.txt`, and `log`; the summaries; `compilers.sha256`.
