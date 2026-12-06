# link-foreign's kernel time and debug copy on the Ryzen 7 9700X, 6 December 2026

Measurements for two changes to buster's `link-foreign` under
[buster#4273](https://github.com/buster14a/buster/issues/4273), item 5 (kernel time) and the debug bullets of its items
1 and 2, and for three experiments made beside them. Everything was timed on benchpress under the exclusive lock, against
main `d9e33d5440cd5b9f0311fcf25902ad2989f4c33b`, on the inputs and command lines of
[linker-comparison-2026-12-06](../linker-comparison-2026-12-06/). [METHOD.md](METHOD.md) has the builds, lists and
harness; [summary.md](summary.md) has every list's configurations with their spread, CPU time and peak memory, from
`scripts/analyze.py`.

- **a**: `link-foreign` leaves its inputs' mappings and its arenas to the process's exit, with the exit helper where it
  started no lane, and takes its arenas' huge pages unadvised where the host gives them to every mapping
  (`patches/final-a.patch`, commit `3471048be`'s code).
- **b**: the debug sections are written from the inputs, relocated in the writer's chunks on every lane, with no
  converted copy in an arena before the write (`patches/final-b.patch`, commit `ec209ee0f`'s code).
- **ab**: both.

## Result

Median wall milliseconds of whole processes, 15 to 31 links a configuration (`results/final`). "Fastest other" is the
fastest of bald (`--no-incremental --cache=0`), wild, mold and lld in the same list. Every link of every list succeeded.

One lane, CPU 2:

| Input | base | a | b | ab | ab / base | fastest other |
| --- | ---: | ---: | ---: | ---: | ---: | --- |
| hello, PIE | 0.711 | 0.564 | 0.541 | 0.413 | -41.9% | wild 1.532 |
| hello, static | 1.723 | 1.543 | 1.661 | 1.432 | -16.9% | wild 4.560 |
| SQLite `-O2` | 1.354 | 1.136 | 1.218 | 1.107 | -18.3% | wild 3.487 |
| SQLite `-O2 -g` | 2.237 | 1.849 | 1.732 | 1.630 | -27.2% | bald 4.926 |
| RAD Debugger unit, `-O0 -g` | 3.279 | 2.766 | 2.872 | 2.633 | -19.7% | bald 8.201 |
| 512 C objects `-O2` | 58.86 | 56.10 | 58.66 | 55.97 | -4.9% | bald 86.92 |
| 512 C objects `-O2`, static | 62.04 | 58.92 | 61.97 | 58.98 | -4.9% | bald 93.89 |
| 512 C objects `-O2 -g` | 97.77 | 89.36 | 90.46 | 85.75 | -12.3% | bald 131.0 |
| buster's 45 objects, static `-g` | 71.70 | 65.66 | 67.35 | 62.04 | -13.5% | bald 105.2 |
| 128 C++ objects `-O2` | 58.37 | 55.96 | 57.81 | 55.51 | -4.9% | bald 43.05 |
| 128 C++ objects `-O2 -g` | 351.6 | 264.4 | 223.5 | 207.3 | -41.1% | bald 271.8 |

Default lanes:

| Input | base | a | b | ab | ab / base | fastest other |
| --- | ---: | ---: | ---: | ---: | ---: | --- |
| hello, PIE | 1.228 | 1.018 | 1.087 | 0.985 | -19.7% | wild 2.823 |
| hello, static | 2.205 | 1.933 | 2.136 | 1.890 | -14.3% | wild 4.053 |
| SQLite `-O2` | 1.864 | 1.624 | 1.857 | 1.555 | -16.6% | wild 3.518 |
| SQLite `-O2 -g` | 2.589 | 2.401 | 2.372 | 2.080 | -19.6% | wild 4.540 |
| RAD Debugger unit, `-O0 -g` | 3.201 | 2.979 | 3.327 | 3.011 | -5.9% | wild 6.363 |
| 512 C objects `-O2` | 29.98 | 27.91 | 30.23 | 27.57 | -8.0% | wild 26.27 |
| 512 C objects `-O2`, static | 31.84 | 28.06 | 30.94 | 28.87 | -9.3% | wild 27.71 |
| 512 C objects `-O2 -g` | 58.72 | 50.97 | 48.18 | 40.20 | -31.5% | bald 41.45 |
| buster's 45 objects, static `-g` | 57.02 | 51.33 | 45.49 | 40.00 | -29.8% | bald 49.66 |
| 128 C++ objects `-O2` | 34.18 | 32.34 | 33.74 | 30.96 | -9.4% | bald 14.05 |
| 128 C++ objects `-O2 -g` | 212.7 | 187.4 | 125.4 | 123.3 | -42.0% | wild 89.26 |


The kernel stalled in direct compaction during some of these lists (`compact_stall` before and after, in each list's
`.env`): 2,258 times in the C++ `-g` one-lane list, 707 in its default-lanes list, 702 and 899 in the 512 C objects'
`-g` lists, 237 in buster's objects' default-lanes list, 128 and 93 in the 512 C objects' `-O2` default-lanes lists.
main advises its arenas `MADV_HUGEPAGE`, so its links wait for that compaction: its C++ `-g` one-lane links took 327
to 652 ms (median 351.6), **a**'s 262 to 313, **b**'s 222 to 232, **ab**'s 206 to 212. In the earlier lists below,
without a stall in main's and **a**'s lists, main's median was 265 ms.

`link-foreign --time` of the same builds (`results/final-phases`, medians of 3 runs, ms):

| Input, lanes | Build | Whole link | resolve | convert: sections | convert: debug | write: chunks | release |
| --- | --- | ---: | ---: | ---: | ---: | ---: | ---: |
| 128 C++ `-g`, 1 | main | 561.9 | 31.0 | 16.4 | 411.7 | 77.0 | 17.7 |
| | a | 309.8 | 47.3 | 16.3 | 160.8 | 77.3 | 0.0 |
| | b | 221.1 | 30.2 | 16.4 | 25.4 | 126.6 | 15.6 |
| | ab | 217.5 | 42.6 | 16.3 | 25.4 | 126.6 | 0.0 |
| 128 C++ `-g`, 8 | main | 194.3 | 10.3 | 16.9 | 75.3 | 71.1 | 16.7 |
| | a | 173.3 | 10.4 | 16.9 | 72.9 | 69.0 | 0.0 |
| | b | 123.3 | 8.9 | 16.9 | 6.5 | 71.7 | 15.9 |
| | ab | 110.9 | 10.4 | 17.2 | 6.7 | 73.0 | 0.0 |
| 512 C `-g`, 1 | main | 92.3 | 24.5 | 3.2 | 17.2 | 14.6 | 5.2 |
| | ab | 85.7 | 25.0 | 3.2 | 7.3 | 24.5 | 0.0 |
| 512 C `-g`, 8 | main | 55.0 | 10.9 | 3.4 | 14.3 | 11.5 | 5.2 |
| | ab | 38.7 | 10.8 | 3.4 | 3.8 | 12.1 | 0.0 |
| buster's objects, 1 | main | 70.9 | 2.3 | 4.8 | 19.3 | 25.4 | 5.6 |
| | ab | 62.0 | 2.3 | 5.3 | 6.0 | 36.2 | 0.0 |
| buster's objects, 8 | main | 55.0 | 2.0 | 5.2 | 12.9 | 19.0 | 5.7 |
| | ab | 37.9 | 2.0 | 5.1 | 2.0 | 19.6 | 0.0 |

These runs follow one another without a pause on one CPU, so a build that leaves its teardown to its exit (**a**,
**ab**) starts while the kernel is still tearing down the run before it: its `resolve` is 12 to 17 ms longer on the
one-lane C++ link here than in the timed lists' conditions ("The teardown's work moves" below). After **ab** the
largest steps of the C++ `-g` link on eight lanes are the write's chunks (73 ms for 777 MB) and the serial sections
step (17 ms).

## Earlier lists

Before the final builds, the same lists were timed with builds of earlier patches (`patches/a.patch`, `b.patch`,
`ab.patch`, whose code differs from the final ones only in comments and tests for **a**, and in small changes of the
last review for **b**). `results/a` (main and **a**; no compaction stall in any list):

One lane, CPU 2:

| Input | base | head | head / base | fastest other |
| --- | ---: | ---: | ---: | --- |
| hello, PIE | 0.574 | 0.444 | -22.7% | wild 1.576 |
| SQLite `-O2 -g` | 1.918 | 1.836 | -4.3% | bald 4.681 |
| RAD Debugger unit, `-O0 -g` | 2.982 | 2.657 | -10.9% | bald 7.271 |
| 512 C objects `-O2` | 58.78 | 56.27 | -4.3% | bald 87.81 |
| 512 C objects `-O2 -g` | 91.67 | 86.68 | -5.4% | bald 124.8 |
| buster's 45 objects, static `-g` | 70.67 | 64.72 | -8.4% | bald 104.1 |
| 128 C++ objects `-O2` | 58.05 | 55.60 | -4.2% | bald 42.15 |
| 128 C++ objects `-O2 -g` | 265.1 | 234.6 | -11.5% | bald 255.9 |

Default lanes:

| Input | base | head | head / base | fastest other |
| --- | ---: | ---: | ---: | --- |
| hello, PIE | 1.262 | 0.954 | -24.4% | wild 2.758 |
| SQLite `-O2 -g` | 2.482 | 2.397 | -3.4% | wild 4.616 |
| RAD Debugger unit, `-O0 -g` | 3.171 | 3.023 | -4.7% | wild 6.372 |
| 512 C objects `-O2` | 30.08 | 27.50 | -8.6% | wild 25.91 |
| 512 C objects `-O2 -g` | 56.31 | 50.62 | -10.1% | bald 40.44 |
| buster's 45 objects, static `-g` | 56.93 | 50.78 | -10.8% | bald 49.49 |
| 128 C++ objects `-O2` | 34.65 | 31.23 | -9.9% | bald 13.87 |
| 128 C++ objects `-O2 -g` | 198.7 | 184.1 | -7.3% | wild 86.08 |


`results/b` (main, **b** and **ab**; 182 and 893 stalls in the C++ `-g` lists, none in the others):

One lane, CPU 2:

| Input | base | headb | headab | headab / base | fastest other |
| --- | ---: | ---: | ---: | ---: | --- |
| hello, PIE | 0.619 | 0.594 | 0.499 | -19.4% | wild 1.536 |
| SQLite `-O2 -g` | 1.892 | 1.690 | 1.499 | -20.8% | bald 4.637 |
| RAD Debugger unit, `-O0 -g` | 2.967 | 2.794 | 2.593 | -12.6% | bald 7.457 |
| 512 C objects `-O2` | 58.98 | 59.07 | 56.33 | -4.5% | bald 87.51 |
| 512 C objects `-O2 -g` | 91.78 | 90.80 | 85.90 | -6.4% | bald 126.8 |
| buster's 45 objects, static `-g` | 71.34 | 67.45 | 62.01 | -13.1% | bald 105.2 |
| 128 C++ objects `-O2` | 58.08 | 58.17 | 55.68 | -4.1% | bald 42.39 |
| 128 C++ objects `-O2 -g` | 266.2 | 221.3 | 205.7 | -22.7% | bald 277.2 |

Default lanes:

| Input | base | headb | headab | headab / base | fastest other |
| --- | ---: | ---: | ---: | ---: | --- |
| hello, PIE | 1.196 | 1.027 | 1.061 | -11.3% | wild 2.745 |
| SQLite `-O2 -g` | 2.579 | 2.229 | 2.101 | -18.5% | wild 4.522 |
| RAD Debugger unit, `-O0 -g` | 3.239 | 3.171 | 2.886 | -10.9% | wild 6.343 |
| 512 C objects `-O2` | 30.22 | 30.27 | 26.85 | -11.2% | wild 25.74 |
| 512 C objects `-O2 -g` | 56.47 | 45.07 | 40.41 | -28.4% | bald 40.90 |
| buster's 45 objects, static `-g` | 55.97 | 44.18 | 38.53 | -31.2% | bald 49.00 |
| 128 C++ objects `-O2` | 34.45 | 34.03 | 31.74 | -7.9% | bald 14.19 |
| 128 C++ objects `-O2 -g` | 209.9 | 123.6 | 120.7 | -42.5% | wild 86.47 |


## Huge-page advice alone

One build of **a** with its arenas advised as before (`BUSTER_TEST_HUGE_ADVICE=1`) and unadvised (`=0`, its default
where the host's `enabled` is `always`), in `results/advice`; 12.6 to 13.2 GB were free and the kernel stalled in
compaction twice in one list and never in the others:

One lane, CPU 2:

| Input | advised | unadvised | unadvised / advised | fastest other |
| --- | ---: | ---: | ---: | --- |
| hello, PIE | 0.575 | 0.540 | -6.0% |  |
| SQLite `-O2 -g` | 1.724 | 1.758 | +2.0% |  |
| 512 C objects `-O2 -g` | 86.52 | 86.64 | +0.1% |  |
| buster's 45 objects, static `-g` | 66.17 | 65.99 | -0.3% |  |
| 128 C++ objects `-O2 -g` | 232.7 | 232.7 | +0.0% |  |

Default lanes:

| Input | advised | unadvised | unadvised / advised | fastest other |
| --- | ---: | ---: | ---: | --- |
| 512 C objects `-O2 -g` | 51.84 | 51.86 | +0.0% |  |
| buster's 45 objects, static `-g` | 50.79 | 51.08 | +0.6% |  |
| 128 C++ objects `-O2 -g` | 183.0 | 183.4 | +0.2% |  |


Without compaction the advice makes no difference on this host, whose `enabled` is `always`: the arenas get their
huge pages either way. The difference is what an advised fault does when no 2 MB block is free: with `defrag` at
`madvise` it reclaims and compacts before it falls back, and an unadvised one falls back at once. The final lists
above are the measurement with compaction.

## The teardown's work moves

`results/backtoback`: **ab**'s one-lane C++ `-g` link by `--time` on CPU 2, six links each started as the one before
ended and six with 200 ms between them, twice. The first link of a back-to-back run and every link after a pause took
204.1 to 206.1 ms (resolve 30.6); the links started right after another took 216.7 to 219.4 ms and once 230.5 (resolve
42.7). The exit helper and the kernel's teardown of the last process's 1.1 GB share the CPU with the next link for
about 12 ms. linkbench's pauses (10 to 50 ms) keep that out of the timed lists.

## A shared mapping of the output (not proposed)

Item 5's first bullet. A prototype on top of **ab** writes each chunk into a `MAP_SHARED` mapping of the output file
instead of staging it and calling `pwritev` (`BUSTER_TEST_OUTPUT_MAP=1`; `patches/abc.patch`, `abc2.patch`,
`abc3.patch`). `--time`'s whole link and its `chunks` and `finish` steps, medians of 5 to 7 runs in ms, for the C++ `-g`
link, written (`pwritev`) and mapped:

| Prototype | Output | Lanes | Written: link | chunks | Mapped: link | chunks | finish |
| --- | --- | ---: | ---: | ---: | ---: | ---: | ---: |
| `abc2`: `MADV_POPULATE_WRITE`, one `munmap` | new file | 1 | 244.5 | 163.6 | 284.2 | 188.3 | 16.3 |
| | | 2 | 162.1 | 107.4 | 181.3 | 107.9 | 17.6 |
| | | 4 | 146.9 | 106.4 | 125.4 | 68.0 | 15.5 |
| | | 8 | 142.5 | 105.2 | 107.6 | 53.1 | 17.7 |
| | existing | 1 | 217.1 | 127.0 | 242.9 | 135.7 | 16.5 |
| | | 2 | 134.8 | 80.9 | 150.9 | 79.7 | 17.4 |
| | | 4 | 109.7 | 69.1 | 114.5 | 56.2 | 15.8 |
| | | 8 | 106.7 | 70.9 | 105.2 | 50.1 | 17.6 |
| `abc3`: each lane unmaps its share | new file | 1 | 244.5 | 164.4 | 284.9 | 204.3 | 0.0 |
| | | 2 | 165.4 | 111.2 | 179.9 | 125.7 | 0.0 |
| | | 4 | 141.7 | 101.6 | 127.1 | 86.9 | 0.0 |
| | | 8 | 140.0 | 102.8 | 109.5 | 72.5 | 0.0 |
| | existing | 1 | 217.0 | 127.1 | 242.3 | 151.2 | 0.0 |
| | | 2 | 134.4 | 80.4 | 150.4 | 97.1 | 0.0 |
| | | 4 | 110.3 | 70.1 | 114.4 | 73.9 | 0.0 |
| | | 8 | 105.5 | 68.8 | 104.8 | 69.8 | 0.0 |

`results/map` is the first prototype, which created a new file write-only and so mapped only existing ones;
`results/map2` and `results/map3` have the 512 C objects' `-g` link too, and `map3` buster's objects and the links
without debug sections. Over an existing output, which is what a rebuild writes, the mapping is the same on eight lanes
and 11 to 12% slower on one and two: the chunks are faster on four and eight lanes, and the mapping's teardown (16 ms
for 777 MB, on one lane or spread over all of them) takes the difference back. Into a new file it is 22 to 24% faster
on eight lanes and 16% slower on one, because the lanes' `pwritev`s allocate a new tmpfs file's pages one at a time
under the inode lock (written chunks 105 ms into a new file against 71 into an existing one) and the mapping's faults
allocate them on every lane. A mapped write to a full filesystem is also a `SIGBUS` where `pwritev` returns `ENOSPC`.
The prototype is not proposed; a route that maps only a new file on four lanes or more would keep its gain and avoid
its losses, at the cost of a second way to write and of that failure mode.

## Reading the inputs

`results/readbench-*.txt` (`scripts/readbench.c`): copying every input file's bytes into a 256 KB buffer, on CPU 2,
through a private mapping of each file as link-foreign maps them, against `pread` from a descriptor. The C++ `-g`
inputs' 1,056 MB: 66.1 ms mapped, 14.8 of it the `munmap`s, against 44.6 ms read. The 512 C objects' 202 MB: 12.7 ms
(2.9) against 8.7. A third of the cost of reaching input bytes through a mapping is page-table setup and teardown,
which **a** moves out of the caller's wait and `pread` into the staged chunk would avoid for the debug sections'
bytes.

## Profiles

`results/profile`: `perf record -g` of **ab**'s links (built from `patches/ab.patch`), by symbol, by shared object and
with callers.
On one lane the C++ `-g` link's largest symbols are `executable_chunks` (the staging copy and the relocations, 17%),
`memmove` (14%), `shmem_write_begin` (10%) and the conversion's relocation check (10%). On eight lanes of the C++
`-O2` link, `foreign_parse` is 22% and zeroing the arenas' huge pages 16%.
