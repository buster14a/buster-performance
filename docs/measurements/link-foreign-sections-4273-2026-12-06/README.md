# link-foreign's sections step on C++ objects, Ryzen 7 9700X, 6 December 2026

Measurements for one change to buster's `link-foreign` under
[buster#4273](https://github.com/buster14a/buster/issues/4273), items 1 and 4 (the serial sections step, and COMDAT
copies that lose): a section the resolution discarded makes no atom, name or priority, and the first 16 bytes of
every section name are read once in a link, by the resolution's header pass, which asks for them 32 sections ahead
and keeps what each matches of the importer's patterns for the conversion's section pass. Timed on benchpress under
the exclusive lock against main `d9e33d5440cd5b9f0311fcf25902ad2989f4c33b`, on the inputs, command lines, harness and
scripts of [link-foreign-kernel-4273-2026-12-06](../link-foreign-kernel-4273-2026-12-06/) (see its METHOD.md);
`scripts/run-c-final.sh` and `scripts/queue-c-final.txt` are this record's run, `patches/final-c.patch` the change as
timed (commit `4062a48f6`'s code; the pull request's later commits add tests and documentation), and
[summary.md](summary.md) every list's configurations with their spread.

## Result

Median wall milliseconds of whole processes, 11 to 31 links a configuration (`results/c`); `base` is main and `c` the
change. "Fastest other" is the fastest of bald (`--no-incremental --cache=0`), wild, mold and lld in the same list.
Every link of every list succeeded.

One lane, CPU 2:

| Input | base | c | c / base | fastest other |
| --- | ---: | ---: | ---: | --- |
| hello, PIE | 0.681 | 0.647 | -5.0% | wild 1.639 |
| SQLite `-O2 -g` | 2.145 | 1.998 | -6.9% | bald 4.936 |
| RAD Debugger unit, `-O0 -g` | 3.232 | 2.957 | -8.5% | bald 7.505 |
| 512 C objects `-O2` | 58.95 | 58.67 | -0.5% | bald 88.25 |
| 512 C objects `-O2 -g` | 91.58 | 91.64 | +0.1% | bald 129.7 |
| buster's 45 objects, static `-g` | 71.58 | 71.03 | -0.8% | bald 105.1 |
| 128 C++ objects `-O2` | 58.71 | 54.71 | -6.8% | bald 45.18 |
| 128 C++ objects `-O2 -g` | 845.9 | 848.3 | +0.3% | bald 274.7 |

Default lanes:

| Input | base | c | c / base | fastest other |
| --- | ---: | ---: | ---: | --- |
| hello, PIE | 1.159 | 1.178 | +1.6% | wild 2.668 |
| SQLite `-O2 -g` | 2.533 | 2.514 | -0.8% | wild 4.483 |
| RAD Debugger unit, `-O0 -g` | 3.186 | 3.207 | +0.6% | wild 6.309 |
| 512 C objects `-O2` | 30.70 | 30.48 | -0.7% | wild 26.21 |
| 512 C objects `-O2 -g` | 56.91 | 55.44 | -2.6% | bald 40.78 |
| buster's 45 objects, static `-g` | 57.78 | 56.66 | -1.9% | bald 49.78 |
| 128 C++ objects `-O2` | 35.00 | 30.68 | -12.4% | bald 14.25 |
| 128 C++ objects `-O2 -g` | 352.1 | 355.6 | +1.0% | wild 86.60 |


The C++ `-O2` program's 129 objects have 356,762 sections, of which the link keeps 3,449 atoms: nearly every section
is a COMDAT group's copy that loses. On it the change is 58.71 to 54.71 ms on one lane (spread 57.9 to 60.7 and 53.3
to 56.7) and 35.00 to 30.68 ms on its lanes. The other inputs have few sections an object and are within the lists'
spread. The C++ `-g` rows are main's debug copy under memory pressure in both configurations (25,819 and 27,459
compaction stalls during those two lists; buster#4301 and buster#4302 are about that) and say nothing of this change.

`link-foreign --time` of the C++ `-O2` link (`results/c-phases`, medians of 5 runs, ms):

| Lanes | Build | Whole link | resolve | of it headers | symbols | convert | of it sections | write |
| ---: | --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| 1 | main | 57.94 | 30.37 | 5.48 | 16.50 | 20.79 | 15.79 | 3.91 |
| 1 | change | 53.69 | 30.12 | 4.86 | 16.41 | 17.12 | 12.10 | 3.93 |
| 8 | main | 33.66 | 10.00 | 1.81 | 4.32 | 19.15 | 16.32 | 1.92 |
| 8 | change | 28.21 | 8.69 | 1.44 | 3.98 | 15.06 | 12.11 | 1.89 |

## The sections step's parts

`results/timers`: main and an earlier state of the change (no atom or name for a discarded section, but the names
still read by the section pass; `patches/c1-timers.patch`), each with temporary timers in `foreign_link_build_begin`
(`patches/base-timers.patch`; `TMP_TIMES=1` prints a `begin:` line), by `scripts/run-timers.sh`. Medians, ms, on the
C++ `-O2` program's one-lane link:

| Part | main | names not kept or compacted |
| --- | ---: | ---: |
| capacity (`foreign_link_capacity`) | 1.20 | 1.19 |
| link's columns (`link_initialize`) | 1.35 | 1.33 |
| sections (`foreign_link_sections`) | 8.00 | 7.04 |
| locals (`foreign_link_locals`) | 1.28 | 1.30 |
| unwind pruning (`foreign_link_prepare_unwind`) | 5.51 | 4.12 |
| the whole step | 17.76 | 15.07 |

Leaving out the discarded sections' atoms and names took 1 ms of the section pass's 8. The rest was the pass's reads
of each section's name, which the final change takes from the header pass: on the 7940HS, where the same
instrumented builds were run first, the section pass went from 7.3 to 2.0 ms with the names' matches kept, and the
header pass, which then compares every pattern, from 8.2 to 9.4 ms without a prefetch and to 5.8 to 7.0 ms with one
16 to 64 sections ahead (9.7 to 10.5 ms in the same build with the prefetch out of reach). After the change the
step's largest parts on this input are the unwind pruning, the section pass's read of the section headers, and the
locals.

## The step on lanes

A second change, on top of the first: each lane imports its objects' sections and local symbols into its room of the
link's tables, lane 0 moves the lanes' records together and the lanes rebase their ids; each lane prunes its objects'
unwind frames; and the room for the relocations comes from the relocation sections' sizes, summed by the header pass
(`patches/d-dcd456b82.patch`, both changes against main; `scripts/run-d2.sh`, `results/d2` and `results/d2-phases`).
`base` is main, `c` the first change as timed above and `d` both. Medians of 21 or 31 links, ms:

One lane, CPU 2:

| Input | base | c | d | d / base | fastest other |
| --- | ---: | ---: | ---: | ---: | --- |
| hello, PIE | 0.697 | 0.673 | 0.572 | -17.9% | wild 1.675 |
| SQLite `-O2 -g` | 2.248 | 1.919 | 1.852 | -17.6% | bald 5.043 |
| RAD Debugger unit, `-O0 -g` | 3.218 | 2.923 | 2.757 | -14.3% | bald 7.377 |
| 512 C objects `-O2` | 59.24 | 59.10 | 59.45 | +0.4% | bald 88.45 |
| 512 C objects `-O2 -g` | 91.78 | 91.91 | 92.37 | +0.6% | bald 130.5 |
| buster's 45 objects, static `-g` | 71.51 | 71.26 | 71.90 | +0.5% | bald 104.4 |
| 128 C++ objects `-O2` | 58.29 | 53.80 | 52.97 | -9.1% | bald 43.59 |

Default lanes:

| Input | base | c | d | d / base | fastest other |
| --- | ---: | ---: | ---: | ---: | --- |
| hello, PIE | 1.171 | 1.169 | 1.186 | +1.2% | wild 2.749 |
| SQLite `-O2 -g` | 2.537 | 2.523 | 2.381 | -6.1% | wild 4.536 |
| RAD Debugger unit, `-O0 -g` | 3.231 | 3.227 | 3.152 | -2.4% | wild 6.367 |
| 512 C objects `-O2` | 30.44 | 30.70 | 30.25 | -0.6% | wild 26.17 |
| 512 C objects `-O2 -g` | 56.89 | 56.64 | 56.13 | -1.3% | bald 41.00 |
| buster's 45 objects, static `-g` | 56.89 | 56.55 | 55.62 | -2.2% | bald 49.28 |
| 128 C++ objects `-O2` | 34.90 | 30.37 | 24.19 | -30.7% | bald 14.05 |


The kernel stalled in compaction during the default-lanes lists of the larger inputs (677, 468, 191 and 174 times),
none of the one-lane lists but twice. `link-foreign --time` (`results/d2-phases`, medians of 3 to 5 runs, ms):

| Input, lanes | Build | Whole link | resolve | convert | of it sections | write |
| --- | --- | ---: | ---: | ---: | ---: | ---: |
| 128 C++ `-O2`, 1 | main | 57.58 | 30.46 | 20.89 | 15.92 | 3.56 |
| | first change | 53.08 | 30.09 | 17.05 | 12.11 | 3.53 |
| | both | 51.96 | 29.78 | 15.65 | 10.61 | 3.90 |
| 128 C++ `-O2`, 8 | main | 32.57 | 8.62 | 19.41 | 16.51 | 1.81 |
| | first change | 28.19 | 8.52 | 15.03 | 12.16 | 1.83 |
| | both | 21.70 | 8.69 | 8.21 | 4.93 | 1.81 |
| 512 C `-O2`, 8 | main | 28.51 | 11.09 | 9.17 | 2.97 | 4.68 |
| | both | 27.46 | 10.67 | 8.31 | 1.92 | 4.80 |
| 512 C `-O2 -g`, 8 | main | 52.91 | 10.71 | 23.90 | 3.38 | 12.54 |
| | both | 52.59 | 11.12 | 23.31 | 2.03 | 12.68 |
| buster's objects, 8 | main | 57.03 | 2.09 | 27.09 | 5.33 | 21.92 |
| | both | 54.73 | 1.97 | 25.84 | 3.84 | 21.43 |

`results/d` and `results/d-phases` are an earlier run of the same lists with the build before the lanes shared the
objects by cost (`patches/d-ecebf8d4e.patch`, `scripts/run-d.sh`). Its C++ one-lane list was disturbed for its first
twelve rounds (952 compaction stalls, links up to 138 ms), so its medians there are not the builds'; its default-lanes
C++ medians were 34.52, 30.36 and 24.24 ms.
