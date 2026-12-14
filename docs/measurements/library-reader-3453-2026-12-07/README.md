# The shared library reader: one path (buster#3453)

`import_library` (`import.c`) reads a shared library's exports, references and versions. On main it had a vector path
(`import_library_vector`) and an entry-at-a-time one (`import_library_scalar`), which read what the vector path left
and was its check in the tests. This record has the measurements behind the one reader that replaces both
([buster#3453](https://github.com/buster14a/buster/issues/3453)'s `import_library_scalar` item; `final.patch` is the
change against main `8fa2e0839`).

Everything here ran on the Ryzen 7 9700X under the host's lock, Release builds of base
`21d11ac55a639571877a5bf275bd033287c77dd4` with a variant's patch (`mkl.sh`; `compilers.sha256`), pinned to CPU 2.
The numbers are cycles a read from `benchmark-import --reads N --library PATH...`, which reads each library N times in
a row, 21 times, and prints the median run's cycles and instructions a read (`loop.patch` adds the loop to main, with
`--exact` for the entry-at-a-time reader: that build is `compiler-l0`, "main" below).

## Where main stood

`census/census.txt` is `benchmark-import` on main over the 1,019 ELF shared libraries under the 9700X's `/usr/lib`
(`census/libraries.txt`, `lc.sh`, `census.py`). Both paths read every one, so the entry-at-a-time reader had no reach
of its own; but the vector path was the slower of the two on 415 libraries, every one of fewer than eight exports and
references among them:

| Exports and references | Libraries | Vector cycles, median | Exact cycles, median | Vector / exact: least | Median | Most | Slower on the vector path |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| 1–3 | 2 | 1,246 | 852 | 1.461 | 1.462 | 1.462 | 2 |
| 4–7 | 23 | 1,753 | 1,334 | 1.177 | 1.297 | 1.533 | 23 |
| 8–15 | 352 | 1,954 | 1,648 | 0.809 | 1.189 | 1.315 | 347 |
| 16–31 | 120 | 2,080 | 2,153 | 0.752 | 0.941 | 1.128 | 43 |
| 32–63 | 137 | 2,548 | 3,672 | 0.496 | 0.701 | 0.890 | 0 |
| 64–127 | 126 | 3,436 | 6,240 | 0.398 | 0.554 | 0.866 | 0 |
| 128–255 | 92 | 5,492 | 12,461 | 0.368 | 0.445 | 0.771 | 0 |
| 256–1023 | 116 | 11,686 | 29,398 | 0.314 | 0.387 | 0.823 | 0 |
| 1024–4095 | 41 | 55,698 | 144,557 | 0.277 | 0.341 | 0.752 | 0 |
| 4096 and more | 10 | 647,938 | 1,382,310 | 0.253 | 0.462 | 0.834 | 0 |

So the vector path had to be made faster than the entry-at-a-time reader at the small end before the latter could go,
and it had to report errors itself.

## The gate

`gate2.sh` (`gate2chain.sh`, `gate-plan.txt`) reads each of the 1,019 libraries 5 to 20,000 times in a row by the
merged reader (`compiler-f7`) and by main's two paths, a process each, up to sixteen libraries of one size class a
process. `gatetable.py` checks that the three report the same exports and references for every library and makes
`gate-f7.md`; `gate-f7-libraries.tsv` has every library's row.

| Exports and references | Libraries | This reader, median | Exact, median | Vector, median | Reader / exact: least | Median | Most | Slower than exact | Reader / vector: least | Median | Most | Slower than vector |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| 0–3 | 2 | 423 | 612 | 985 | 0.666 | 0.692 | 0.717 | 0 | 0.427 | 0.430 | 0.432 | 0 |
| 4–7 | 23 | 436 | 962 | 1,457 | 0.420 | 0.477 | 0.594 | 0 | 0.293 | 0.309 | 0.443 | 0 |
| 8–15 | 352 | 588 | 1,303 | 1,639 | 0.338 | 0.454 | 0.549 | 0 | 0.304 | 0.360 | 0.514 | 0 |
| 16–31 | 120 | 697 | 1,816 | 1,766 | 0.298 | 0.398 | 0.507 | 0 | 0.358 | 0.402 | 0.541 | 0 |
| 32–63 | 137 | 1,133 | 3,296 | 2,242 | 0.256 | 0.349 | 0.413 | 0 | 0.417 | 0.501 | 0.786 | 0 |
| 64–127 | 126 | 1,883 | 5,916 | 3,159 | 0.265 | 0.320 | 0.413 | 0 | 0.396 | 0.598 | 0.903 | 0 |
| 128–255 | 92 | 3,615 | 12,076 | 5,238 | 0.252 | 0.301 | 0.388 | 0 | 0.420 | 0.682 | 0.780 | 0 |
| 256–1023 | 116 | 7,938 | 28,788 | 11,392 | 0.225 | 0.278 | 0.373 | 0 | 0.383 | 0.742 | 0.834 | 0 |
| 1024–4095 | 41 | 37,101 | 140,326 | 55,368 | 0.219 | 0.263 | 0.333 | 0 | 0.387 | 0.777 | 0.899 | 0 |
| 4096 and more | 10 | 252,507 | 1,357,261 | 535,870 | 0.159 | 0.216 | 0.306 | 0 | 0.259 | 0.477 | 0.792 | 0 |

No library is slower than on either of main's paths. The closest to the entry-at-a-time reader is
`libicudata.so.78.3`, of one export (423 against 590 cycles); the closest to main's vector path are `libnsl.so.1`
(0.903), `libm.so.6` (0.899) and `libc.so.6` (0.886). `gate-f6/` is the first ten lines of the plan on the form before
the merged one.

## The forms

`f2round.sh` is one hold of the lock: the variant at six sizes, main's entry-at-a-time reader, main's vector path, the
variant again, then two groups of counters over 5,000 reads of `libc.so.6`, 21 times (105,000 reads; `perf stat` with
six events beside the benchmark's own two multiplexes them, so the benchmark's printed cycles in those two runs are
scaled and perf's totals are the ones to read). `rounds.py` makes the table (`rounds.md`): the median, then the range
and the count of runs.

| Variant | `libicudata.so.78.3` (1 export) | `libunwind-setjmp.so.0.0.0` (2) | `plugin_jbd2.so` (2, 3 references) | `libgcc_s.so.1` (190, 27) | `libc.so.6` (2,630, 21) | `libstdc++.so.6` (6,139, 206) |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| main exact | 578 (500–602, 9) | 635 (606–647, 9) | 840 (804–865, 9) | 15,307 (15,177–15,578, 9) | 234,278 (232,273–237,814, 9) | 1,137,503 (1,124,024–1,148,887, 9) |
| main vector | 976 (971–1,018, 9) | 992 (985–1,038, 9) | 1,391 (1,389–1,443, 9) | 6,321 (6,288–6,569, 9) | 66,864 (66,785–67,234, 9) | 381,948 (377,185–385,298, 9) |
| f3 | 417 (415–475, 4) | 422 (418–438, 4) | 413 (410–421, 4) | 4,943 (4,904–5,077, 4) | 66,588 (66,005–67,182, 4) | 227,468 (226,451–228,269, 4) |
| f4 | 429 (427–445, 4) | 443 (434–462, 4) | 440 (432–468, 4) | 5,117 (5,070–5,148, 4) | 68,212 (68,062–68,331, 4) | 197,101 (196,944–198,562, 4) |
| f5 | 440 (438–441, 2) | 437 (435–440, 2) | 435 (434–436, 2) | 5,022 (5,004–5,041, 2) | 66,007 (65,879–66,134, 2) | 197,809 (197,112–198,506, 2) |
| f6 | 408 (406–409, 4) | 408 (407–418, 4) | 418 (410–432, 4) | 4,583 (4,553–4,593, 4) | 59,673 (59,572–59,877, 4) | 215,667 (215,444–215,985, 4) |
| **f7** | 413 (409–421, 4) | 418 (417–426, 4) | 419 (413–424, 4) | 4,600 (4,581–4,689, 4) | 59,528 (59,408–59,805, 4) | 186,274 (185,315–188,495, 4) |

| Variant | Patch | What it is |
| --- | --- | --- |
| l8p | `l8p.patch` | The last form with both paths: the vector path reads every library and reports errors; one push for the columns and one for the index; the header read without a copy; a first pass over every entry's name (the NULs found after the transpose, each word's first zero byte by `(word - 0x01…01) & ~word & 0x80…80`); four fixed hash steps and four more for a batch with a name over 32 bytes. With `BUSTER_IMPORT_PHASES` it stops after a phase (`lr-l8p/`, `l8diag.sh`, `diag-l8p.txt`). libc 71,010 to 72,830 cycles a read: slower than main's vector path |
| f3 | `f3.patch` | The entry-at-a-time reader deleted, the tests on a frozen digest; each row cut at its NUL in mask registers before the transpose; a hash step's lanes from its own word |
| f4 | `f4.patch` | f3 with each turn loading the next batch before it hashes the one before, two batches' state on the stack, the hash half out of line |
| f5 | `f5.patch` | f4 with the halves inlined |
| f6 | `f6.patch` | f3 with the names two batches ahead prefetched, and the references' and hidden exports' columns skipped by a batch that has none |
| f7 | `f7.patch` | f6 with each turn loading the next batch before it hashes the one in hand, the batch in registers. **The merged form's loops** |
| f8 | `f7.patch`, `f8fix.patch` | f7 with the Clang Static Analyzer's eight findings on it answered: a checked table's bytes are the file's at its offset (`import_table_bytes`, no NOBITS case), and a version definition starts as zeroes. No loop changes. **The merged form** (`final.patch` is it with its documentation) |

f8 against f7, two rounds of each in turn (`f8chain.sh`, `lr-f8/`), cycles a read: the median, the range and the
count of runs.

| Variant | `libicudata.so.78.3` | `libunwind-setjmp.so.0.0.0` | `plugin_jbd2.so` | `libgcc_s.so.1` | `libc.so.6` | `libstdc++.so.6` |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| f8 | 412 (410–415, 4) | 415 (410–418, 4) | 412 (411–413, 4) | 4,554 (4,528–4,585, 4) | 59,329 (59,207–59,813, 4) | 180,160 (179,755–181,403, 4) |
| f7 | 411 (411–442, 4) | 418 (414–450, 4) | 424 (414–442, 4) | 4,595 (4,589–4,712, 4) | 59,718 (59,434–60,117, 4) | 185,762 (185,560–186,677, 4) |

The gate over the 1,019 libraries above ran f7; f8 changes no loop and reports the same exports and references for these six.

### What bounded the names' pass

At l8p the first pass over `.dynsym` was 37,500 of libc's 71,000 cycles (113 cycles a batch of eight; `lr-l8p/`'s
phases), the fields' pass 19,700 and the index 12,500. Counters over 105,000 reads of `libc.so.6`:

| Variant | Cycles | Instructions | Dispatch stalled for the vector scheduler (`fp_sch_rsrc_stall`) | Fills from L2 (`ls_dmnd_fills_from_sys.local_l2`) | `ls_bad_status2.stli_other` | `ls_stlf` | Branch misses |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| f3 | 6.94 G | 22.00 G | 2.70 G (39%) | 588 M | 15.7 M | 342 M | |
| f4 | 7.17 G | 24.68 G | 2.14 G (30%) | 660 M | 359 M | 1,455 M | |
| f6 | 6.25 G, 6.31 G | 22.28 G | 1.64 G (26%) | 456 M, 504 M | 13.7 M, 18.1 M | 343 M | 1.97 M, 1.95 M |
| f7 | 6.26 G, 6.28 G | 23.32 G | 1.40 G (22%) | 457 M, 506 M | 16.0 M, 12.3 M | 469 M, 470 M | 1.93 M, 2.11 M |

- A batch is 150 to 170 vector operations on a chain of about 95 cycles, and the hash's steps wait for one another,
  so the vector scheduler filled and batches ran one at a time (44% of l8p's cycles had dispatch stalled for it). The
  mix loop's branch was not it: 18 misses a read.
- Cutting the rows by mask registers before the transpose shortened the chain (l8p → f3: libc 71,000 → 66,600).
- Prefetching the names two batches ahead and skipping the columns of the kinds a batch lacks took libc to 59,700 and
  libstdc++ from 227,500 to 215,700 (f3 → f6).
- Loading the next batch before hashing the one in hand lets the loads, cuts and transpose run while the steps wait.
  With the batch kept on the stack (f4, f5) libstdc++ gained 13% but libc and the small libraries lost: 64-byte stores
  in flight held up the names' 64-byte loads (`stli_other` 15.7 M → 359 M). With the batch in ten registers (f7)
  libstdc++ gains 14% and nothing loses.

## Tests

`f7tests.sh` ran the merged form's tests on the 9700X's own libraries and runtime (`lr-f7/tests.txt` and the logs
beside it), `test-import --cross-check` among them, which compares `libc.so.6`'s, the loader's and `libgcc_s.so.1`'s
exports and references with readelf's. The frozen digest of the 20,000 changed libraries' reads
(`0x1a14d22f44eada7d`, 8,131 of them read) is the one `lr-l8p/test-import.log` has, from the last form with both
readers, whose test compared every changed copy's read with the entry-at-a-time reader's.
