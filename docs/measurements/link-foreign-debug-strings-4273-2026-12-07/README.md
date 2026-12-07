# link-foreign merges `.debug_str` and `.debug_line_str`, Ryzen 7 9700X, 7 December 2026

Measurements for one change to buster's `link-foreign` under
[buster#4273](https://github.com/buster14a/buster/issues/4273), item 2's second bullet: the selected objects'
sections of debug strings are merged, each distinct string once, as GNU ld, lld, mold, wild and bald write them,
where link-foreign had concatenated them (328 MB of `.debug_str` against 12 MB for the issue's 128 C++ objects):
[buster#4444](https://github.com/buster14a/buster/pull/4444).
Timed on benchpress under the exclusive lock against main `ed4b2de1c622c838d749fb7e71db563cf09137c7`, on the
inputs, command lines and harness of
[link-foreign-kernel-4273-2026-12-06](../link-foreign-kernel-4273-2026-12-06/) (see its METHOD.md), with two
additions that this change needed (below, "Method"). `patches/f2.patch` is the change as timed,
`patches/f4.patch` the same code with the tests the mutants asked for, and `patches/f5.patch` the pull request's
diff (f4 with its comments and documentation as committed); `scripts/run-own.sh` and `scripts/run-strings-final.sh`
are the timed runs.

## Result

Median wall milliseconds of whole processes, 11 to 31 links a configuration. `main` is main, `head` the change and
`headn` the change with `--no-merge-debug-strings`. "Fastest other" is the fastest of bald (`--no-incremental
--cache=0`), wild, mold and lld in the same list. Every link of every list succeeded.

The outputs, bytes (`results/f2-sizes.tsv`): `.debug_str` is the size every other linker writes, on every input.

| Input | main | head | lld | `.debug_str`: main | head | lld |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| 128 C++ objects `-O2 -g` | 777,610,688 | 461,456,512 | 461,396,608 | 327,909,461 | 11,962,313 | 11,962,313 |
| 512 C objects `-O2 -g` | 123,626,400 | 120,673,072 | 120,653,288 | 3,909,900 | 991,389 | 991,389 |
| buster's 45 objects, static `-g` | 209,332,240 | 201,040,816 | 199,965,896 | 9,809,891 | 1,607,458 | 1,607,458 |
| SQLite `-O2 -g` | 5,114,928 | 5,107,208 | 5,093,392 | 120,367 | 113,031 | 113,031 |
| RAD Debugger unit, `-O0 -g` | 8,175,080 | 8,175,080 | 8,163,528 | 436,267 | 436,267 | 436,267 |

### Each link over its own configuration's last output (`results/f2-own`)

What a rebuild does: link-foreign writes over an existing output in place.

One lane, CPU 2:

| Input | main | headn | head | head / main | fastest other |
| --- | ---: | ---: | ---: | ---: | --- |
| hello, PIE | 0.566 | 0.459 | 0.519 | -8.2% | wild 1.639 |
| SQLite `-O2 -g` | 1.979 | 1.691 | 2.114 | +6.8% | bald 5.366 |
| RAD Debugger unit, `-O0 -g` | 3.006 | 2.696 | 2.803 | -6.7% | bald 7.849 |
| 512 C objects `-O2` | 57.31 | 57.44 | 57.39 | +0.1% | bald 89.38 |
| 512 C objects `-O2 -g` | 85.83 | 86.88 | 93.20 | +8.6% | bald 130.7 |
| buster's 45 objects, static `-g` | 62.91 | 63.50 | 69.42 | +10.4% | bald 111.0 |
| 128 C++ objects `-O2` | 51.53 | 51.43 | 51.32 | -0.4% | bald 44.15 |
| 128 C++ objects `-O2 -g` | 207.2 | 213.3 | 240.9 | +16.2% | bald 269.4 |

Default lanes:

| Input | main | headn | head | head / main | fastest other |
| --- | ---: | ---: | ---: | ---: | --- |
| hello, PIE | 1.097 | 1.018 | 0.967 | -11.9% | wild 2.777 |
| SQLite `-O2 -g` | 2.086 | 2.064 | 2.408 | +15.4% | wild 4.749 |
| RAD Debugger unit, `-O0 -g` | 3.031 | 2.922 | 3.001 | -1.0% | wild 6.721 |
| 512 C objects `-O2` | 27.10 | 27.02 | 27.18 | +0.3% | wild 26.28 |
| 512 C objects `-O2 -g` | 39.70 | 39.41 | 41.07 | +3.5% | bald 40.91 |
| buster's 45 objects, static `-g` | 38.23 | 38.40 | 39.99 | +4.6% | bald 48.95 |
| 128 C++ objects `-O2` | 21.33 | 21.43 | 21.41 | +0.4% | bald 14.17 |
| 128 C++ objects `-O2 -g` | 90.08 | 106.5 | 85.02 | -5.6% | wild 85.75 |

The rows under 4 ms move with the harness more than with the change: the configurations run in a rotating order, a
binary that follows another binary starts cold (`main` after lld, `head` after `main`) and one that follows itself
warm (`headn` after `head`, the same executable), about 0.06 ms apart. `link-foreign --time` of the hello link is
0.18 ms for the three alike (`scripts/hello-probe.sh`), and of the SQLite link 1.17 → 1.33 ms, its strings' merge
0.19 ms (`results/f2-phases`). The C++ `-g` link on its lanes has two modes about 18 ms apart in every one of
link-foreign's configurations (`main`: 87 to 91 and 104 to 107; `head`: 80 to 85 and 99 to 104), so its medians move
between runs by which mode has the more links.

### With no output there (`results/f2-fresh`, `scripts/fresh.py`)

A clean build's link: the output is removed before each link, outside the timed part.

One lane, CPU 2:

| Input | main | headn | head | head / main | fastest other |
| --- | ---: | ---: | ---: | ---: | --- |
| 512 C objects `-O2 -g` | 93.32 | 95.56 | 101.9 | +9.2% | bald 142.4 |
| buster's 45 objects, static `-g` | 74.96 | 74.46 | 80.13 | +6.9% | bald 123.3 |
| 128 C++ objects `-O2 -g` | 245.6 | 244.4 | 261.0 | +6.3% | bald 306.5 |

Default lanes:

| Input | main | headn | head | head / main | fastest other |
| --- | ---: | ---: | ---: | ---: | --- |
| 512 C objects `-O2 -g` | 43.83 | 45.25 | 46.86 | +6.9% | bald 41.04 |
| buster's 45 objects, static `-g` | 48.83 | 49.02 | 51.09 | +4.6% | bald 52.73 |
| 128 C++ objects `-O2 -g` | 146.8 | 144.6 | 125.1 | -14.8% | wild 88.69 |

The other linkers' times with no output there are their times over an output (wild 88.7 and 85.8, mold 92.1 and
91.3, bald 92.8 and 90.7 on the C++ `-g` link); link-foreign's on its lanes are 40 to 57 ms longer (125.1 against
85.0, main 146.8 against 90.1): a new file's pages are allocated inside `pwritev`, a lane at a time under the
file's lock. That is the next thing to change for this link, and not this change's.

### What the merge is, in the phases (`results/f2-own-phases`, `link-foreign --time`, ms)

| C++ `-g` link | resolve | convert (debug) | write (chunks) | whole |
| --- | ---: | ---: | ---: | ---: |
| main, one lane | 49.7 | 50.1 (32.9) | 142.9 (140.5) | 242.8 |
| head, one lane | 49.5 | 115.8 (98.7) | 104.6 (102.6) | 270.8 |
| main, default lanes | 9.0 | 15.5 (7.5) | 72.1 (71.6) | 97.1 |
| head, default lanes | 10.5 | 34.3 (25.9) | 41.2 (40.7) | 86.1 |

The merge reads the 333 MB of strings once: 244 M cycles of one core in `foreign_debug_strings_merge` (48 ms; `perf
record`, `results/f2-perf`; 229 M in `results/e5-perf`), of which finding the strings' starts is a quarter and waits
for memory, plus the first touch of those bytes' pages, which the write took before. The write is then 316 MB
shorter, and each reference to a string is two reads through its section's map where it was an addition
(`executable_chunks`: 188 M cycles in main, `results/e6-perf`, 251 M here). On one lane that is more than the shorter write gives back where the
output's pages exist already (+34 ms), and less of a loss where they are new (+15 ms); on the lanes the merge is 18
ms and the write 31 ms shorter. The C programs' strings are short and mostly their own (420,000 strings in 3.5
MB, 107,000 distinct), so their links read the strings and have 3 MB less to write.

## Lists whose configurations share an output path (`results/f2`, as the records before)

| Input | 1 lane: main | head | head / main | default lanes: main | head | head / main |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| SQLite `-O2 -g` | 1.812 | 1.909 | +5.3% | 1.965 | 2.075 | +5.6% |
| RAD Debugger unit, `-O0 -g` | 2.868 | 2.674 | -6.8% | 2.677 | 2.771 | +3.5% |
| 512 C objects `-O2 -g` | 86.95 | 94.35 | +8.5% | 40.26 | 41.45 | +3.0% |
| buster's 45 objects, static `-g` | 64.65 | 71.13 | +10.0% | 39.23 | 41.69 | +6.3% |
| 128 C++ objects `-O2 -g` | 227.7 | 251.7 | +10.6% | 114.0 | 115.7 | +1.5% |

With one path, a link writes over the output of the configuration before it in the rotation. The outputs were one
size until this change; now `head`'s C++ link follows `main`'s and frees 316 MB of its file first (about 26 ms:
its links are 85 to 94 ms after an output of its own size and 112 to 120 after `main`'s), and `main`'s follows
lld's and allocates as much. So these lists compare `main` and `head` on neither's own terms, and the tables above
are the ones to read; `scripts/mklists.py --own` writes lists with a path a configuration.

## Method

- **`mklists.py --own`**: each configuration writes its own output path, so that every timed link writes over its
  own configuration's last output.
- **`fresh.py`**: a list's configurations in rotation with the output removed before each link; wall time from
  `subprocess.run` (a vfork and an exec more than linkbench's, the same for every configuration).
- `try.sh LABEL PATCH TEST...` applies a patch to main, builds Develop, runs the tests, builds Release and keeps the
  executable; `perf-one.sh` records a configuration of a list; `sizes.sh` links every configuration once for its
  output's size; `sanitize.sh` builds with ThreadSanitizer and AddressSanitizer and runs the linker's tests;
  `mutants.py` applies each mutant of its list, builds and runs `test-foreign --cross-check`.

## What was tried on the way (lists with a shared output path; the C++ `-g` link, ms)

| Variant | 1 lane | default lanes | in |
| --- | ---: | ---: | --- |
| main | 231 to 233 | 125 to 131 | every run |
| e1: two reads of the strings (hashes and a count of the distinct ones for the table's size; then the insertions) | 297 | 124 to 127 | `results/e1`, `results/e2` |
| e2: one read, a table that grows; the map as the starts, a bit a byte, and the strings before each 64 bytes | 265 to 274 | 108 to 121 | `results/e2`, `e4`, `e5` |
| e4: the map as each string's start and place, and the strings before each 128 bytes; a bucket's strings in turn | 245.7 | 102.3 | `results/e4` |
| e5: a bucket's strings compared sixteen at once | 247.0 | 104.4 | `results/e5` |
| e6, f1: the same, the loop over every lane | 246 to 254 | 103 to 116 | `results/e6`, `results/f1` |
| f2: a name's one section kept whole, the tables' hashes halved and reused, the first table by an estimate | 251.7 | 115.7 | `results/f2` |

- The prototype (`proto/strmerge.c`, `results/proto-strmerge*.txt`): the two reads took 42 and 44 ms on one core
  for the C++ objects' 333 MB (3,157,404 strings, 139,928 distinct in 11,978,766 bytes), 101 ms in all, and 27.6 on
  8 threads; the C objects' 420,555 strings (107,536 distinct), 8 to 11 ms.
- e2's map was 63 MB to write for the C++ link (and three reads from memory a reference); the index and the
  strings are 36 MB and two. On one lane the stores of the starts and the ranks were a fifth of the merge
  (`results/e2-perf`).
- The RAD Debugger's unit (one object, 436 KB of 24,600 strings, each once) took 2.84 → 3.48 ms on one lane and
  2.79 → 3.69 on its lanes with its one section merged (`results/f1`): 0.61 ms for 24,600 strings, most of it the
  tables' new pages (3.3 MB for a table that grew once). A link's one section of a name is now kept whole (2.87 →
  2.67 and 2.68 → 2.77, `results/f2`), a slot's hash is kept as its low half and its array reused for the larger
  table's moves and for the places, and the first table is sized by an estimate.
- On its lanes link-foreign spends a quarter of the C++ link's cycles waiting for the output file's lock (`osq_lock`
  24.8%, `rwsem_spin_on_owner` 6.4% in `results/e4-perf/synthcpp_g.mt.e4.symbols.txt`), as before this change.

## Checks

- `results/try-f5.*`, the pull request's diff: `test-foreign --cross-check` (foreign DWARF: 6,608 checks, 0
  failures), `test-executable`, `test-dynamic`, `test-static`, `test-foreign-corpus`, `test-check-debug`,
  `test-debug`, `test-link`, `test-object-writer`, `test-call-graph` and the compiler's own check of its sources
  with `-Wall -Werror`.
- `results/sanitize-f5.*`: `test-foreign --cross-check`, `test-executable` and `test-dynamic` built with
  ThreadSanitizer and with AddressSanitizer and UBSan: no report.
- `results/mutants-f4.txt` and `results/mutants-f5.txt` (`scripts/mutants.py`: each mutant applied to the code, a
  Develop build, `test-foreign --cross-check`): 47 mutants of the merge, the plan's choice of what is merged, the
  check and the writer's two paths through the maps; 44 fail the tests (`slots-not-moved` in the second file: its
  first form didn't build). Three pass them, and write the same output as the code:
  - `kept-base-not-reset`: a lane's kept strings are its sections' in order, and the sections' places in the block
    are one after another, so the place carried from the section before is the next one's;
  - `budget-of-grown-table-forgets-inserted`: a grown table then fills to five eighths before it grows again,
    which is slower and no more;
  - `tag-not-compared`: every string of a probed slot is compared by its bytes, which the tag only spares.
  The first run (`results/mutants-f2.txt`, against `patches/f2.patch`'s tests) had nine more pass: the exact
  path's own-symbol addends (two), an own symbol's addend taken into its place, a value past its four bytes, the
  bytes' compare stopped at 64, and sections merged in spite of their relocations, alignment, character width or
  flags. `patches/f4.patch` added the fixtures and the 80,000 strings that fail them. That run's
  `hash-of-first-64` (a string's first 64 bytes hashed alone) is slower and no more, and isn't in the later list:
  on those 80,000 strings it would only be slow. Four of its mutants didn't build as first written.

## Files

- `patches/`: `e1`, `e2`, `e4`, `e5`, `e6`, `f1`, `f2` as timed, each against main `ed4b2de1c`; `f4` is `f2`'s
  code with the later tests, and `f5` the pull request's diff.
- `results/main2`, `results/main2-phases`: main alone against bald, wild, mold and lld, before the change.
- `results/LABEL`, `results/LABEL-phases`, `results/LABEL-perf`: linkbench's rows, `link-foreign --time`, and
  `perf report` by symbol and by line; `lists/f2` and `lists/f2-own` the last runs' lists (the others are
  `mklists.py`'s of the same inputs with their labels). `summarize.py` and `linkbench` are the kernel record's.
- `proto/strmerge.c`: the standalone prototype of the two-read merge.
