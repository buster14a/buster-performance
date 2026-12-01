# The RAD Debugger's units' files on the tape path: directory lists, `__has_include`, mapped headers (9700X)

[buster#3904](https://github.com/buster14a/buster/pull/3904) takes most of the kernel's work out of each of the RAD Debugger's five Linux units: a search directory is listed once instead of being asked for every name it doesn't have, `__has_include` no longer reads the file it asks about, and a header of 64 KiB or more is mapped instead of read. Over eight code placements the five units compile in 151.94 ms where they took 163.53 ms (-7.1%); at the default placement in 145.63 ms for 151.12 (-3.6%). Every object is the same bytes, and `sqlite3.c` is unchanged.

The units are the frozen bundle of [tape-rad-9700x-2026-12-01](../tape-rad-9700x-2026-12-01/) (raddebugger `5b0d5f6`), compiled from `raddebugger/build` with its `options.sh`. "Before" is `main` at `76a77abcd` with [buster#3883](https://github.com/buster14a/buster/pull/3883) and [buster#3900](https://github.com/buster14a/buster/pull/3900) ([its record](../tape-rad-tables-3743-2026-12-01/)); "after" is that tree with this change. Release builds for `znver5`, timed under the 9700X's lock on CPU 2.

## What the kernel was asked

`strace -c` of each unit, before and after ([the counts](strace/), [summed](strace/summary.txt)):

| unit | system calls | | opens that fail | | bytes read | |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| `metagen_main.c` | 3,278 | 1,461 | 1,942 | 54 | 8.36 MB | 5.15 MB |
| `raddbg_server_main.c` | 3,584 | 1,671 | 2,068 | 84 | 8.89 MB | 5.69 MB |
| `radbin_main.c` | 3,802 | 1,979 | 2,047 | 153 | 10.27 MB | 7.07 MB |
| `lnk.c` | 3,945 | 2,122 | 2,020 | 126 | 10.84 MB | 7.64 MB |
| `raddbg_main.c` | 5,171 | 3,110 | 2,411 | 279 | 35.48 MB | 32.28 MB |

These were taken with the listing and before the mapping, which then reads the large headers' bytes not at all. An `#include`'s search asks each directory before the one that has the file, and the units have seven: almost every system header is in the last. The bytes read fell by the 3.2 MB of `arm_neon.h`, which xxhash.h's `__has_include` read into every unit. On the 9700X, `sqlite3.c` goes from 609 opens (440 failing) to 189 (11).

## On the 9700X

**The change whole**, against the tree before ([`measure-final2.sh`](scripts/measure-final2.sh)):

| unit | default placement, before | after | | eight placements, before | after | |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| `metagen_main.c` | 13.41 ms | 12.68 ms | -5.5% | 14.82 ms | 13.39 ms | -9.7% |
| `raddbg_server_main.c` | 14.92 ms | 14.10 ms | -5.5% | 16.45 ms | 14.94 ms | -9.2% |
| `radbin_main.c` | 22.45 ms | 21.58 ms | -3.9% | 24.27 ms | 22.81 ms | -6.0% |
| `lnk.c` | 25.54 ms | 24.61 ms | -3.7% | 27.78 ms | 26.28 ms | -5.4% |
| `raddbg_main.c` | 74.81 ms | 72.68 ms | -2.8% | 80.21 ms | 74.53 ms | -7.1% |
| the five | 151.12 ms | 145.63 ms | -3.6% | 163.53 ms | 151.94 ms | -7.1% |
| `sqlite3.c` | 13.35 ms | 13.30 ms | -0.4% | 13.74 ms | 13.73 ms | 0.0% |

The default placement is twelve rounds ([readings](9700x/ab-final/runs.tsv), [summed](9700x/ab-final/summary.txt)); the eight placements (`./build.sh shifts`, the tape unit's code moved by 0 to 3,696 bytes) five rounds each, every figure the mean of the placements' medians ([readings](9700x/sweep-final/runs.tsv), [summed](9700x/sweep-final/summary.txt)). The two runs found the machine in two states: in the sweep the kernel had 79 M cycles of `raddbg_main.c`'s compile before and 48 M after, at the default placement 54 M and 40 M. A header read into fresh heap pages costs more where huge pages are scarce, and the mapping saves that. User cycles are within 0.4% either way: the lookups take fewer instructions than the opens did (`metagen_main.c` runs 3.6 M fewer), and the lexer reading a mapped file's pages costs about what the copy saved it.

**Each part**, in the order it was built, each against the one before:

- **The listing, first form** ([readings](9700x/ab-listing-first/)): the five units -1.7% at the default placement, but 0.3 to 0.4 M more user instructions a unit and 150 K more in `sqlite3.c`: the include's name was hashed again for every directory a search asked.
- **The listing** as it goes, the component hashed once a search and no path or known-file lookup where a list lacks it ([default placement](9700x/ab-listing/), [eight placements](9700x/sweep-listing/)): -2.5% and -3.5% on the five units, `sqlite3.c` unchanged; 3.6 M fewer instructions in `metagen_main.c`.
- **The mapping** ([readings](9700x/ab-mapping/)): mapped on demand and mapped with `MAP_POPULATE` both measured; the populated one, which this change takes, -1.0% on the five units at the default placement (`raddbg_main.c` -1.7%: 9 M fewer kernel cycles, 2.4 M more user cycles), `sqlite3.c` unchanged.
- **Two store-forwarding fixes in the bit-field store, dropped** ([default placement](9700x/ab-stores-dropped/), [eight placements](9700x/sweep-stores-dropped/)): `perf annotate` put 40.6% of `tape_cc_init_store`'s samples after its 16-byte load of a constant written field by field. Written as one store, with each unit read and written through its aligned 8-byte word, the annotate went flat ([after](9700x/sweep-stores-dropped/tape_cc_init_store.annotate.txt)) and the compile was no faster: `raddbg_main.c` +0.41% user cycles and 1.7 M more instructions. The hot sample was skid. Its test stays: packed rows whose bit-fields' units cross 8-byte words.

**The objects are the same.** Each run's first step compiles every unit by every build and hashes the objects (`objects.txt` in each run): all agree but `lnk.c`'s, which embeds `__TIME__` and differs where its compiles fell in different seconds (three of sixteen in a sweep). The five units' `-g` objects and `sqlite3.c`'s were compared apart, in a cloud container: the same.

## Tests

- **`test-tape`'s search directories**: five directories of real files searched in turn. Two names that are nowhere have each directory listed or given up on; then the names a list must leave as the kernel's: a file only the last directory has, one under a subdirectory an earlier directory has too, one two directories have, one reached through `..`, one in a directory whose two names differ only in case and one in a directory of 4,100 names (neither trusted), a name asked of `__has_include` and then included, a name in another case, a name with a byte past ASCII, and two headers the front maps (one of exactly 64 KiB, one that includes it in its middle, stringifies a parameter after it and ends without a newline). The lists must have answered exactly nineteen questions. A directory asked of `__has_include` must leave the path. `test-tape` passes under MemorySanitizer (built with `BUSTER_SANITIZER=memory`).
- **Faults**: 16 planted in the listing and `__has_include`, one at a time ([the script](scripts/faults-listing.sh), [its output](faults/listing.txt)); 13 fail `test-tape`, one of them by hanging (the hash set made smaller than its names, which `timeout` ends). The three that don't: the cap on a list's names and the cap on a directory's size are two cost policies that overlap on ext4 (with either lifted, the other refuses the test's directory of 4,100 names; a directory of 4,100 three-character names takes 69,632 bytes there, past the size cap, so no test on ext4 separates them, and a list of more names would still be exact); and asking the lists for `.` and `..` changes nothing, since every listing has both. Five planted in the mapping each fail it ([output](faults/mapping-and-stores.txt), the first five lines; the rest are the dropped store change's, one of which the straddling program was written to catch). The listing's first form had its own campaign ([output](faults/listing-first.txt)).
- **The differential** (`test-tape --differential`, the correctness inventory's two rows): every one of `tests/`'s 5,061 files and c-testsuite's 220 has the verdict it had.

## Files

- `9700x/`: each run's `runs.tsv` (round, unit, build, then `perf stat`'s counts for one process), `objects.txt`, the busiest processes, load and memory before and after, and `summary.txt` (`ab-sum.py` for one placement, `ab-sweep.py` for eight).
- `strace/`: `strace -c` of each unit by each tree, and the bytes `read()` returned.
- `faults/`: the planted faults' outputs.
- `scripts/`: what ran, the measurement drivers and the fault scripts among them.
