# One reader of whole archives (buster#3453)

`import_archive` (`import.c`) read a whole archive with `import_archive_vector` and, when that gave up, read it again
with `import_archive_scalar`, a member at a time. The vector reader gave up on an archive without an index, with an
empty index, with an index out of the members' order, with special members anywhere but first, and on every failure,
which the reader of a member at a time then worded. This is
[buster#3453](https://github.com/buster14a/buster/issues/3453)'s `import_archive_scalar` item. The change leaves one
reader: it walks the members in batches of headers whether or not an index names them, reads an index in either
order, takes special members wherever they stand and reports every failure itself. `arch-head.patch` is the change's
source against main `f384341daddea27f2f248d922ac77faa8494eadf` as it was built here.

Everything ran on the Ryzen 7 9700X under the host's lock, Release builds (`mk4.sh`, `builds.sh`, `head.sh`; hashes in
`compilers.sha256`), `benchmark-import --reads N --archive FILE...` pinned to CPU 2. Three compilers:

| Label | Source |
| --- | --- |
| am | main with `arch-bench.patch`: the benchmark's `--reads` over `--archive`, calling main's `import_archive` |
| as | main with `arch-bench-scalar.patch`: the same benchmark calling `import_archive_scalar` alone |
| an, an2, an3 | main with `arch-new.patch`, `arch-new2.patch`, `arch-new3.patch`: the three candidates |
| ah | main with `arch-head.patch`: the change. Its `import.c` and benchmark are an3's; its test has one more check |

## The routes' reach

`census.txt` (`census_ar.py`) reads every `*.a` and `*.rlib` under the 9700X's `/usr/lib` and `/usr/local/lib`: 269
archives.

| What main's `import_archive` did | Archives | Which |
| --- | ---: | --- |
| The vector reader read it | 250 | |
| No index: read a second time, a member at a time | 10 | Five are glibc's stubs, the magic alone (`libdl.a`, `libpthread.a`, `librt.a`, `libutil.a`, `libanl.a`); five are Go's test archives of two members |
| An empty index: the same | 8 | clang's `*-preinit-*.a`, one member each |
| Damaged: unread by both | 1 | Go's `test_go1.11_999b.a` |

None has an index out of the members' order, and none has a special member after the first members. So 18 of the
machine's 269 archives were read twice, and the two remaining reasons to give up had no archive at all: the change's
tests reach them with archives made for it (`test-import`: every order of the special members among the members, an
index reversed and shuffled, and 20,000 random archives a seed with a frozen digest).

## The gate

`mkar.py` makes 101 archives beside the machine's: five shapes at 20 sizes from 1 to 4,096 members, and the magic
alone.

| Shape | What it is |
| --- | --- |
| `ar` | As ar writes one: an index in the members' order, a symbol a member, short names |
| `ar3` | Three symbols a member and none for each eighth, long names from the table |
| `noindex` | No index (`ar rcS`) |
| `unordered` | ar's, its index's entries reversed |
| `late` | ar3's, with its index and its table of names after the members |

`mklists.py` puts the 370 archives in 30 lists (`lists/`) by size, each read N times in a row with N from 16 to
65,536 so that a file's run is about 16 million cycles; the benchmark reports the median of 21 runs. `round.sh` reads
every list with the three compilers in an order that turns with the round, and `gate.sh` holds the lock a round.
`summary.py` takes the median over the rounds, an archive; 369 archives read (all but the damaged one).

### The change (`summary-gh.txt`, six rounds, `rounds-gh` in `raw.tar.xz`)

Cycles a read. "Main" is am, "a member at a time" as, "one reader" ah.

| Archive | Members, index entries | Main | A member at a time | One reader | / main | / a member at a time |
| --- | --- | ---: | ---: | ---: | ---: | ---: |
| `libdl.a` (the magic alone) | 0, 0 | 59 | 28 | 3 | 0.051 | 0.105 |
| `libclang_rt.asan-preinit-x86_64.a` (an empty index) | 1, 0 | 456 | 351 | 212 | 0.465 | 0.604 |
| Go's `test_go1.11_0i.a` (no index) | 2, 0 | 279 | 241 | 141 | 0.505 | 0.585 |
| `libitclstub4.3.2.a` | 1, 3 | 218 | 289 | 218 | 1.001 | 0.756 |
| `libc_nonshared.a` | 4, 5 | 427 | 815 | 423 | 0.991 | 0.519 |
| `libgcc.a` | 289, 847 | 20,150 | 65,878 | 19,822 | 0.984 | 0.301 |
| `libpython3.14.a` | 190, 3,311 | 40,087 | 133,806 | 38,920 | 0.971 | 0.291 |
| `libstdc++.a` | 199, 8,086 | 98,511 | 322,333 | 95,707 | 0.972 | 0.297 |
| `libc.a` | 2,231, 4,880 | 153,552 | 608,985 | 149,387 | 0.973 | 0.245 |
| `ar-1.a` | 1, 1 | 212 | 251 | 214 | 1.007 | 0.853 |
| `ar-4096.a` | 4,096, 4,096 | 185,449 | 969,669 | 179,999 | 0.971 | 0.186 |
| `ar3-4096.a` | 4,096, 10,752 | 337,100 | 1,783,585 | 332,544 | 0.986 | 0.186 |
| `noindex-1.a` | 1, 0 | 158 | 126 | 91 | 0.573 | 0.718 |
| `noindex-4096.a` | 4,096, 0 | 413,299 | 409,459 | 230,504 | 0.558 | 0.563 |
| `unordered-2.a` | 2, 2 | 479 | 368 | 354 | 0.740 | 0.964 |
| `unordered-4096.a` | 4,096, 4,096 | 737,981 | 932,834 | 356,903 | 0.484 | 0.383 |
| `late-1.a` | 1, 3 | 424 | 392 | 464 | 1.094 | 1.182 |
| `late-2.a` | 2, 6 | 620 | 587 | 608 | 0.979 | 1.035 |
| `late-3.a` | 3, 9 | 814 | 778 | 762 | 0.936 | 0.979 |
| `late-4096.a` | 4,096, 10,752 | 1,630,142 | 1,781,900 | 1,092,321 | 0.670 | 0.613 |

Of the 369, the one reader is above main on 25 and above the reader of a member at a time on 2; its ratio to main
runs from 0.051 to 1.094 with a median of 0.977, and to the reader of a member at a time from 0.105 to 1.182 with a
median of 0.417.

- **Read twice before.** The 18 archives of the machine that main read twice take 0.05 to 0.51 of main's cycles and
  0.10 to 0.63 of the reader of a member at a time alone; the made ones without an index 0.53 to 0.57 and 0.54 to
  0.72 (56 cycles a member at 4,096 where a member at a time is 100), and with a reversed index, from two members
  (one entry reversed is in order), 0.43 to 0.74 and 0.38 to 0.96.
- **Read once before.** Archives with an index in order are 0.5 to 4% below main from 24 members up (121 archives,
  0.957 to 0.995). The 25 above main have 20 members at most, and are above by 3% at most but for `late-1.a`; which
  archives they are changes with the code's placement (below).
- **`late-1.a` and `late-2.a`** are the two files the one reader is above the reader of a member at a time on: 464
  cycles against 392, and 608 against 587. `late-1.a` is also 9.4% above main (which tried the vector reader and then
  read it a member at a time, 424). From three members the shape is below both, down to 0.61 at 4,096. No archive of
  the machine has the shape: it is what a tool that appended the index and the names after the members would write,
  and ar and llvm-ar write both first. It is covered under the rule's "route no realistic input reaches",
  reached by the tests' archives; it is not a gain at one and two members and is stated as such.

### Placements (`pool-final.txt`, `pool.py`; `places.sh`, `shiftchain2.sh`)

am, as and an3 were linked again with `import_benchmark.c`'s code 64, 448, 1,024 and 2,560 bytes later (`./build.sh
shifts`), and the gate run for three rounds at each (`rounds-p64` to `rounds-p2560`). With the two six-round gates at
the builds' own placement (an3's, `rounds-g3`, and ah's, `rounds-gh`) that is six runs:

| Run | Archives | Above main | Above a member at a time | Ratio to main: least, median, most | To a member at a time |
| --- | ---: | ---: | ---: | --- | --- |
| ah | 369 | 25 | 2 | 0.051, 0.977, 1.094 | 0.105, 0.417, 1.182 |
| an3 | 369 | 21 | 2 | 0.051, 0.975, 1.093 | 0.105, 0.418, 1.190 |
| an3, 64 | 369 | 20 | 2 | 0.051, 0.974, 1.092 | 0.105, 0.416, 1.181 |
| an3, 448 | 369 | 26 | 2 | 0.051, 0.977, 1.091 | 0.105, 0.420, 1.174 |
| an3, 1,024 | 369 | 26 | 2 | 0.051, 0.976, 1.094 | 0.105, 0.417, 1.179 |
| an3, 2,560 | 369 | 25 | 2 | 0.051, 0.974, 1.099 | 0.104, 0.421, 1.187 |

Over the six, an archive's geometric mean ratio to main is above 1 on 11 archives and above 1.01 on one, `late-1.a`
(1.094 at every placement), the only archive above main at every placement. The next are `ar-1.a` and Go's
`libimportsar.a` at 1.008 (0.994 to 1.040 and 0.990 to 1.020 over the placements). The median is 0.976. The two files
above the reader of a member at a time are the same two at every placement.

### An archive of one member, by instruction (`counts-final.txt`, `count.py`; `trace-an2.txt`, `trace-an3.txt`)

`count.py` steps the third read of an archive in gdb and counts instructions by function.

| Archive | Build | The reader's own | The whole read |
| --- | --- | ---: | ---: |
| `libitclstub4.3.2.a` | am (`import_archive` 23 and `import_archive_vector` 153) | 176 | 1,224 |
| | ah (`import_archive_members`) | 196 | 1,239 |
| `ar-1.a` | am | 162 | 1,168 |
| | ah | 184 | 1,185 |

What they call is the same to an instruction or two (348 of the 1,200 are `arena_push`'s). The 20 instructions are
what one loop that also walks unindexed members costs an archive of one member; in cycles the two are level (218 and
218; 212 and 214).

## The candidates (`summary-g1-partial.txt`, `summary-g2.txt`, `summary-g3.txt`)

| Candidate | What differs | Above main, of 369 | Ratio to main: least, median, most | Above a member at a time |
| --- | --- | ---: | --- | --- |
| an (`arch-new.patch`) | The walk's state set up for every archive, the loop's cursor and count in it | 250 (a partial run) | 0.448, 1.005, 1.490 | 25: every `late` size to 1,024 members, `noindex-1.a`, the magic alone (83 cycles against 28) |
| an2 (`arch-new2.patch`) | The loop's cursor and count in registers, copied to the state around the out-of-line calls; the index readers skipped without an index; the ordered index reader tried first after a late index; a file that is the magic alone answered at once | 111 | 0.051, 0.983, 1.087 | 2 |
| an3 (`arch-new3.patch`) | The state made only at the first cold event, and settling (the late index, the renames, the failures' order) out of line behind one test after the loop | 21 | 0.051, 0.975, 1.093 | 2 |

an2 ran 263 instructions of its own for `libitclstub4.3.2.a` where main ran 176 (`trace-an2.txt`); an3 runs 196
(`trace-an3.txt`).

## `benchmark-import`, whole

`e2e.sh` ran `benchmark-import --archive /usr/lib/libc.a` with am and ah taking turns, three rounds, a hold a run
(`e2e-summary.txt`, `e2esum.py`: the median). `e2e2.sh` ran the same at the four placements, am against an3, two
rounds (`e2e2-summary.txt`, `e2e2sum.py`: the mean and range of eight runs):

| Row | Per | Main, cycles: mean (range) | Change | Change / main | Instructions, main | Change |
| --- | --- | ---: | ---: | ---: | ---: | ---: |
| `libc_nonshared.a` | entry | 137.45 (135.80–139.60) | 135.60 (134.60–136.60) | 0.987 | 526.60 | 524.20 |
| `libgcc.a` | entry | 26.27 (26.18–26.31) | 25.58 (25.44–25.76) | 0.974 | 121.99 | 117.35 |
| `libgcc_eh.a` | entry | 27.43 (27.14–27.70) | 27.17 (26.97–27.46) | 0.991 | 111.32 | 109.95 |
| `libatomic_asneeded.a` | entry | 23.48 (23.41–23.58) | 22.82 (22.77–22.89) | 0.972 | 113.50 | 109.30 |
| `libc.a` | entry | 31.48 (31.05–32.03) | 30.57 (30.29–30.87) | 0.971 | 137.18 | 132.43 |
| `runtime_import`, end to end | import | 854,856 (851,545–861,892) | 857,891 (853,911–868,518) | 1.004 | 3,289,137 | 3,285,217 |
| `runtime_import_static`, end to end | import | 7,899,019 (7,862,074–7,996,147) | 7,859,857 (7,825,940–7,948,336) | 0.995 | 24,132,839 | 24,100,554 |
| `runtime_import_static_pie`, end to end | import | 7,915,528 (7,862,062–7,998,587) | 7,875,206 (7,826,471–7,968,541) | 0.995 | 24,129,777 | 24,097,493 |

`runtime_import` is the dynamic link's import: 23 probes, of which one archive, `libc_nonshared.a` (427 cycles on
main, 423 on the change, of 855,000). Its time is 367.34 µs on main (365.47 to 371.64) and 367.65 on the change
(366.01 to 369.11) with 3,920 fewer instructions: the two builds are within each other's spread, and what moves the
row is not the archive's read. At the builds' own placement the medians of three were 366.84 and 368.65 µs.

## Tests

`tests-ah.status` (logs in `raw.tar.xz`): ah's `test-import --cross-check`, `test-foreign --cross-check`,
`test-link`, `test-bind --cross-check`, `test-dynamic --cross-check`, `test-static --cross-check` and
`test-foreign-corpus` on the 9700X, all passing.

`digests-60-seeds.txt`: `test-import`'s digest of 20,000 random archives' reads for each of seeds 1 to 60. They were
first taken from a build that still had `import_archive_scalar` and compared the two readers read by read (members,
symbols, failures and their places); the change's build, without it, gives the same 60.

## Files

- `arch-head.patch`: the change. `arch-bench.patch`, `arch-bench-scalar.patch`: main's benchmark for the gate.
  `arch-new.patch`, `arch-new2.patch`, `arch-new3.patch`: the candidates.
- `mk4.sh`, `builds.sh`, `head.sh`, `shiftchain2.sh`, `compilers.sha256`: the builds and every compiler measured.
- `census_ar.py`, `census.txt`, `real.txt`: the machine's archives. `mkar.py`, `mklists.py`, `lists/`: the gate's
  archives and lists.
- `round.sh`, `gate.sh`, `places.sh`, `summary.py`, `pool.py`, `summary-*.txt`, `pool-final.txt`: the gate.
- `count.py`, `trace.py`, `counts-final.txt`, `trace-an2.txt`, `trace-an3.txt`: instructions.
- `e2e.sh`, `e2e2.sh`, `e2esum.py`, `e2e2sum.py`, `e2e-summary.txt`, `e2e2-summary.txt`: `benchmark-import`.
- `tests-ah.status`, `digests-60-seeds.txt`: the tests.
- `raw.tar.xz`: every round's output (`rounds-*`), the gates' progress, `benchmark-import`'s logs (`e2e`, `e2e2`),
  the tests' logs, the builds' logs and the placements' hashes.
