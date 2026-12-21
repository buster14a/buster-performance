# Census: `inflate.c` on zlib-compressed debug sections, Ryzen 7 9700X, 21 December 2026

What decompressing costs `link-foreign` when its inputs' debug sections are zlib-compressed (`clang -gz`,
`gcc -gz`, GNU as where it compresses by default), and where `inflate.c`'s cycles go. Taken to decide whether
the table design of the decoder in [Rattle's verified zlib](https://github.com/anthropics/rattle/tree/main/rattle/examples/zlib)
(one table entry is two literals or a whole short match, applied without a branch on which) is worth trying in
`inflate.c`. No decoder was changed: this record has the measurements and the arithmetic, not a prototype.

buster was main `a836567588e7a731d50165dfbaa16e4723c20c08`, `./build.sh --config Release` on benchpress with the
9700X job's toolchain (clang 23.1.4; `build/compiler` SHA-256
`1a9092c4477b9447b6547835f2e9ef5f2ca7c24277636b53ae51c8e0c56d8cb2`). Every run was under the exclusive lock, one
hold a script (`scripts/hold.sh`), pinned to CPU 2 where one lane is timed. The reference decoder is the system's
zlib 1.3.2 (`uncompress`). libdeflate isn't installed there and was not measured.

## Findings

- **Decompression is 70–75% of a one-lane `-gz` link.** Compressing the inputs' debug sections takes Buster's own
  link from 7.94 to 26.09 ms and SQLite's shell from 1.97 to 7.89 ms; the outputs are byte-identical.
  The added user cycles are `inflate.c`'s to within 1% (99.7 M added against 100.4 M measured in isolation).
- **With default lanes the cost stays:** 4.61 to 8.07 ms (Buster's objects, 6 lanes) and 1.43 to 4.83 ms (SQLite's
  shell, 2 lanes). A stream decodes on one lane.
- **`inflate.c` decodes these streams at 593–827 MB/s of output, 1.5–1.85× zlib 1.3.2:** 6.7–9.3 cycles a byte,
  25–28 cycles a symbol, 59–65 instructions a symbol at an IPC of 2.3.
- **Branch misses are the largest single cost: 0.38–0.50 a symbol, 1.1–1.2 a match.** At 25.6–35 cycles each
  that is 39–62% of the decoder's cycles. Debug sections compress 2.2–2.8× into short symbols (2.9–4.2 output bytes
  a symbol, matches of 6–9 bytes), and how many literals come before the next match is close to random: 27–35% of
  matches follow no literal, 44–48% follow one or two, 21–29% three or more.
- **Table builds are 3–5%** (12,300–12,900 cycles and 42,600–47,200 instructions for a dynamic block's three
  builds, a block every 24–60 KB of output) **and the Adler-32 0.4–0.8%.** Neither is the lever.
- **Streams under 4 KiB cost 20,000–29,000 cycles each** whatever their size, about what zlib takes (0.82–0.98 of
  its cycles, 1.25–1.8× its instructions). They are 0.3–4% of an input's decoding.
- **A table whose entry is two literals or a whole short match would need 0.72–0.75 of today's lookups,** and 91–94%
  of matches fit one entry. By the arithmetic below that design decodes in an estimated 2.8–4.4 cycles a byte,
  2.1–2.5× today's, which would make the two one-lane links 1.6× and 1.8× faster. That is a model, not a
  measurement.

## Inputs

| Input | Objects | What | Uncompressed, bytes | Compressed (`zl`), bytes |
| --- | ---: | --- | ---: | ---: |
| `sqlite` | 2 | `shell.c` and `sqlite3.c` of the pinned corpus (`/var/lib/buster-9700x/corpora/preprocessor-391e729af658/sqlite`), `clang -O2 -g` | 6,876,456 | 4,876,880 |
| `self` | 10 | the objects of buster's own `build/compiler`, Release (`-O3 -g`) | 22,200,760 | 15,752,792 |
| `tools` | 74 | buster's single-file tools (`tools/*/*.c` that compile alone), `clang -O2 -g -march=znver5`; census only, not linked | 50,657,912 | 36,083,992 |

Each input has three variants of the same objects: `none` (debug sections uncompressed), `zl`
(`llvm-objcopy --compress-debug-sections=zlib`) and `zg` (GNU `objcopy` 2.47, the same option). SQLite was also
compiled with `clang -gz=zlib` (`clang-gz`) and `gcc -O2 -g -gz=zlib` (`gcc-gz`, GCC 16.2.1's DWARF through GNU as).
`clang-gz`, `zl` and `zg` hold the same streams by every count of the census; `gcc-gz` is other DWARF, with longer
matches. `scripts/prep.sh` makes them; `results/inputs.sha256` has every object's hash.

## Links: compressed against uncompressed

`link-foreign` with the clang driver's own `ld` line (`scripts/linkargs.sh`: dynamic PIE for SQLite's shell,
`-static` for buster's objects with `-lm -ldl`), each variant over its own last output on tmpfs, the variants taking
turns. For each input the three variants write the same bytes (`results/link-*.log`: one SHA-256 an input), and
SQLite's shell runs.

One lane (`--lanes 1`, CPU 2), medians of 21 links under `perf stat` (`scripts/link.sh`, `results/link-*-1.tsv`):

| Input | Variant | Task time, ms | User cycles | Kernel cycles | User instructions | User branch misses |
| --- | --- | ---: | ---: | ---: | ---: | ---: |
| `self` | `none` | 7.94 | 29,641,458 | 14,272,088 | 65,322,832 | 227,659 |
| `self` | `zl` | 26.09 | 129,314,277 | 15,189,037 | 300,883,939 | 1,759,126 |
| `self` | `zg` | 25.91 | 129,248,151 | 14,258,041 | 300,886,842 | 1,759,501 |
| `sqlite` | `none` | 1.97 | 5,900,823 | 4,941,324 | 11,088,443 | 48,113 |
| `sqlite` | `zl` | 7.89 | 38,847,612 | 4,851,909 | 88,724,230 | 556,787 |
| `sqlite` | `zg` | 7.85 | 38,758,171 | 4,716,701 | 88,724,294 | 556,519 |

| Input | Added by `zl` | Share of the `zl` link | `inflate.c` alone (census) |
| --- | --- | --- | --- |
| `self` | +18.15 ms, +99.67 M user cycles, +235.6 M instructions, +1.531 M misses | 69.6% of its time, 77.1% of its user cycles | 100.44 M cycles, 235.56 M instructions, 1.535 M misses |
| `sqlite` | +5.92 ms, +32.95 M user cycles, +77.6 M instructions, +0.509 M misses | 75.0% of its time, 84.8% of its user cycles | 33.23 M cycles, 77.64 M instructions, 0.508 M misses |

Default lanes, every CPU, `link-foreign --time`'s own wall time, medians of 15 (`scripts/wall.sh`,
`results/wall-all.txt`; `perf stat`'s `duration_time` read 0 in `results/link-*-all.tsv`, so those lists give
counts only):

| Input | `none` | `zl` | `zg` |
| --- | ---: | ---: | ---: |
| `self` | 4.608 ms, 8 lanes | 8.070 ms, 6 lanes | 8.135 ms, 6 lanes |
| `sqlite` | 1.425 ms, 3 lanes | 4.826 ms, 2 lanes | 4.796 ms, 2 lanes |

A profile of 30 one-lane `zl` links (`perf record -F 20000 -e cycles`, user and kernel, `scripts/profile.sh`,
`results/profile-*.txt`):

| Symbol | `self` | `sqlite` |
| --- | ---: | ---: |
| `inflate_symbols` | 65.27% | 72.72% |
| `inflate_build` | 2.60% | 2.55% |
| `inflate_zlib` (the Adler-32 and the stream's loop, inlined) | 0.97% | 1.03% |

`link-foreign --time` puts 19.36 of the 25.85 ms of `self`'s `zl` link in `convert`'s `debug` step (0.66 of 7.65 ms
for `none`), and 6.40 of 7.72 ms for `sqlite` (0.26 of 1.89).

## The decoder alone

`scripts/census.c` includes `inflate.c` as the linker's units do (main.c's Release flags, `-O3 -march=native`),
takes every `SHF_COMPRESSED` zlib section of a group's objects, and:

- counts the streams' symbols with its own decoder (a full 15-bit table a code), whose output both `inflate_zlib`
  and zlib's `uncompress` must match byte for byte on every stream;
- times `inflate_zlib` and `uncompress` by the size of a stream's output, the two taking turns over warm, written
  output buffers, 11 rounds after one that isn't kept, user-only counters from one `perf_event_open` group
  (cycles, instructions, branches, branch misses) and wall time;
- times `inflate.c`'s Adler-32 over the outputs, and its three `inflate_build` calls for every dynamic block's
  recorded code lengths.

`results/census.tsv` is its output and `results/tables.tsv` the tables below with every group
(`scripts/tables.sh results/census.tsv`). The core ran at 5.52–5.54 GHz.

The streams:

| Group | Streams | In, bytes | Out, bytes | Ratio | Fixed, dynamic blocks | Out a block | Literals | Matches | Out a symbol | Match, bytes |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| `sqlite/zl` | 18 | 1,657,976 | 3,658,048 | 2.21 | 0, 90 | 40,645 | 780,067 | 459,396 | 2.95 | 6.26 |
| `sqlite/gcc-gz` | 16 | 1,816,107 | 5,027,308 | 2.77 | 2, 82 | 59,849 | 719,092 | 482,010 | 4.19 | 8.94 |
| `self/zl` | 90 | 5,233,441 | 11,683,833 | 2.23 | 4, 308 | 37,448 | 2,666,397 | 1,339,420 | 2.92 | 6.73 |
| `tools/zl` | 657 | 12,324,842 | 26,916,459 | 2.18 | 73, 1,050 | 23,968 | 6,069,720 | 3,342,334 | 2.86 | 6.24 |

| Group | Matches after 0 literals | After 1–2 | After 3 or more | Distance under 16 | Length over 32 | Codes over 11 bits |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| `sqlite/zl` | 30.4% | 48.0% | 21.7% | 18.5% | 0.6% | 3,620 |
| `sqlite/gcc-gz` | 35.2% | 43.9% | 20.9% | 7.1% | 2.1% | 1,551 |
| `self/zl` | 27.3% | 44.2% | 28.5% | 19.7% | 1.2% | 4,339 |
| `tools/zl` | 30.1% | 46.2% | 23.7% | 19.9% | 0.7% | 23,774 |

No stream has a stored block. A code longer than `inflate.c`'s 11-bit table (`inflate_decode_long`) is one symbol in
340–920.

The decoders, all of a group's streams:

| Group | Decoder | MB/s out | Cycles a byte | Instructions a byte | IPC | Cycles a symbol | Instructions a symbol | Misses a symbol | Misses a match |
| --- | --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| `sqlite/zl` | `inflate.c` | 608 | 9.08 | 21.22 | 2.34 | 26.8 | 62.6 | 0.411 | 1.11 |
| `sqlite/zl` | zlib 1.3.2 | 390 | 14.20 | 22.08 | 1.56 | 41.9 | 65.2 | 0.974 | 2.63 |
| `sqlite/gcc-gz` | `inflate.c` | 827 | 6.68 | 15.46 | 2.32 | 27.9 | 64.7 | 0.495 | 1.23 |
| `sqlite/gcc-gz` | zlib 1.3.2 | 448 | 12.33 | 18.85 | 1.53 | 51.6 | 78.9 | 1.319 | 3.29 |
| `self/zl` | `inflate.c` | 644 | 8.60 | 20.16 | 2.35 | 25.1 | 58.8 | 0.383 | 1.15 |
| `self/zl` | zlib 1.3.2 | 390 | 14.20 | 21.91 | 1.54 | 41.4 | 63.9 | 0.981 | 2.93 |
| `tools/zl` | `inflate.c` | 593 | 9.33 | 22.08 | 2.37 | 26.7 | 63.1 | 0.406 | 1.14 |
| `tools/zl` | zlib 1.3.2 | 379 | 14.63 | 22.74 | 1.55 | 41.8 | 65.0 | 0.981 | 2.76 |

`inflate.c`'s parts:

| Group | Cycles | Table builds | A dynamic block's builds: cycles, instructions | Adler-32 | Branch misses | Misses at 25.6–35 cycles |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| `sqlite/zl` | 33.23 M | 1.14 M, 3.4% | 12,692, 44,372 | 0.15 M, 0.5% | 508,850 | 39–54% |
| `sqlite/gcc-gz` | 33.56 M | 1.05 M, 3.1% | 12,857, 47,181 | 0.21 M, 0.6% | 595,132 | 45–62% |
| `self/zl` | 100.44 M | 3.91 M, 3.9% | 12,687, 45,504 | 0.49 M, 0.5% | 1,535,165 | 39–53% |
| `tools/zl` | 251.19 M | 12.88 M, 5.1% | 12,267, 42,561 | 1.98 M, 0.8% | 3,817,459 | 39–53% |

By the size of a stream's output:

| Group | Output | Streams | Out, bytes | `inflate.c` cycles a byte | zlib cycles a byte | `inflate.c` / zlib | `inflate.c` cycles a stream |
| --- | --- | ---: | ---: | ---: | ---: | ---: | ---: |
| `self/zl` | under 4 KiB | 23 | 47,159 | 14.30 | 16.85 | 0.85 | 29,318 |
| `self/zl` | 4–64 KiB | 38 | 997,845 | 8.16 | 12.36 | 0.66 | 214,282 |
| `self/zl` | 64 KiB–1 MiB | 26 | 5,948,467 | 8.73 | 14.37 | 0.61 | 1,996,268 |
| `self/zl` | 1 MiB and up | 3 | 4,690,362 | 8.47 | 14.34 | 0.59 | 13,241,158 |
| `tools/zl` | under 4 KiB | 357 | 552,682 | 17.96 | 18.47 | 0.97 | 27,806 |
| `tools/zl` | 4–64 KiB | 221 | 3,907,784 | 9.80 | 14.92 | 0.66 | 173,304 |
| `tools/zl` | 64 KiB–1 MiB | 76 | 19,100,124 | 9.16 | 14.77 | 0.62 | 2,302,167 |
| `tools/zl` | 1 MiB and up | 3 | 3,355,869 | 8.34 | 12.87 | 0.65 | 9,333,855 |

## Table lookups, two designs

`inflate.c`'s fast loop takes one table lookup a literal and two a match, in steps of up to three literals, or the
literals before a match and the match. The census also counts the lookups of a 12-bit table whose entry is one
literal, two literals whose codes fit the 12 bits together, or a whole match (its length's code and extra bits and its
distance's code within the 12 bits, a length of at most 32, and no distance of that code inside the match); any
other match takes two lookups. That is this record's reading of Rattle's `inflate/src/tables.rt`, not its code.

| Group | `inflate.c` steps | `inflate.c` lookups | Two-literal table's lookups | Ratio | Literal pairs | Whole matches | Split matches |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| `sqlite/zl` | 591,003 | 1,698,949 | 1,231,316 | 0.725 | 35,201 | 432,432, 94.1% | 26,964 |
| `sqlite/gcc-gz` | 606,894 | 1,683,196 | 1,214,059 | 0.721 | 28,283 | 440,854, 91.5% | 41,156 |
| `self/zl` | 1,875,637 | 5,345,549 | 3,987,520 | 0.746 | 130,633 | 1,227,396, 91.6% | 112,024 |
| `tools/zl` | 4,460,376 | 12,755,511 | 9,327,396 | 0.731 | 310,371 | 3,117,744, 93.3% | 224,590 |

Few literals pair (their codes are 8.0 bits on average here), so nearly all of the saving is the matches' second
lookup.

## Arithmetic, `self/zl`

Measured rows are marked. The rest are estimates from the counts above, with their assumptions stated.

| | Today | Two-literal table, no branch on an entry's kind | Floor of that design |
| --- | ---: | ---: | ---: |
| Instructions a symbol | 58.8 (measured) | not estimated | |
| Branch misses a symbol | 0.383 (measured) | 0.061: two a split match, one a match over 32 bytes, a long code or a block | 0 |
| Misses at 25.6–35 cycles | 39.3–53.7 M (measured count) | 6.3–8.6 M | 0 |
| The lookups' dependency chain | 37.6 M: 6 cycles a literal (mask, load, shift), 14 a match, 1.5 a step's refill | 28.8 M: 7 cycles a lookup with its refill, 8 more a split match | 23.9 M: 6 cycles a lookup |
| Table builds | 3.9 M (measured) | 9.8 M: assumed 2.5× today's, for the larger entries | not estimated |
| Adler-32 | 0.5 M (measured) | 0.5 M | 0.5 M |
| Total | 100.4 M (measured) | 45.3–47.6 M | |
| Cycles a byte | 8.60 (measured) | 3.9–4.1 | 2.05 for the chain alone |
| Against today | 1 | 2.1–2.2× | |

The same arithmetic gives 2.4–2.5× on `sqlite/zl` (3.7–3.8 cycles a byte), 2.2–2.4× on `sqlite/gcc-gz` (2.8–3.0)
and 2.1–2.2× on `tools/zl` (4.2–4.4). Today's cycles less the misses, builds and Adler-32 leave 42–57 M for a chain
estimated at 37.6 M and for 235.6 M instructions, so today's loop is already near what its lookups allow: the
misses and the lookups' count are what is left to take, and the misses are four to five times the larger.

At those estimates the `self` one-lane link would go from 26.09 to about 16.2–16.7 ms and SQLite's shell from 7.89
to about 4.3–4.4 ms.

## Limits

- Three inputs, all C compiled by clang or GCC at one optimization level each; C++ and `-O0` debug information
  were not measured.
- Only zlib 1.3.2 was measured against. libdeflate, zlib-ng and Rattle's own decoder were not run here; Rattle
  reports its decoder at about 1.5× libdeflate on whole files on a Zen 5 server (its
  [README](https://github.com/anthropics/rattle/tree/main/rattle/examples/zlib), preliminary, other data).
- The census build of `inflate.c` isn't the product's: same flags and source, another placement. Its totals agree
  with what the links add to within 1%.
- The decoder was timed warm, over written buffers. A link's first touch of its output is in the links' numbers,
  not the census's.
- The estimates' assumptions (6–7 cycles a lookup, two misses a split match, builds at 2.5×) are not measured.
  A prototype's gate should be the `zl` links above and this census.

## Reproduce

On benchpress, in `~/buster-fast-bench/inflate-census-claude/` with `scripts/` copied there and buster cloned as
`tree` at the commit above:

```sh
scripts/hold.sh build scripts/build-tree.sh
scripts/hold.sh prep scripts/prep.sh
scripts/hold.sh census scripts/census.sh
scripts/hold.sh linkargs scripts/linkargs.sh
for i in sqlite self; do for l in 1 all; do scripts/hold.sh link-$i-$l scripts/link.sh $i $l 21; done; done
for i in sqlite self; do scripts/hold.sh profile-$i scripts/profile.sh $i; done
scripts/hold.sh wall scripts/wall.sh 15
```

Then `scripts/tables.sh results/census.tsv` and `scripts/links.sh results` print the tables' numbers. The first
`linkargs` and `prep` runs failed on a path each (`results/prep.log` and `results/linkargs.log` are the final
runs').
