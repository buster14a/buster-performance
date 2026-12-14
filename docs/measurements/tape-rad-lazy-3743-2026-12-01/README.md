# A system header's function-like macros read where they are first used: the RAD Debugger's units on the 9700X

[buster#3911](https://github.com/buster14a/buster/pull/3911) records a function-like `#define` in a system header without reading its line, and reads the line where the macro is first used. Every one of the RAD Debugger's five Linux units includes `<immintrin.h>`, which defines 2,460 function-like macros of which a unit uses a few. Over eight code placements the five units compile in 146.05 ms where they took 153.27 (-4.7%; `metagen_main.c` -7.9%, `raddbg_server_main.c` -8.4%), every object the same bytes.

The units are the frozen bundle of [tape-rad-9700x-2026-12-01](../tape-rad-9700x-2026-12-01/) (raddebugger `5b0d5f6`), compiled from `raddebugger/build` with its `options.sh`. "Before" is `main` at `76a77abcd` with [buster#3883](https://github.com/buster14a/buster/pull/3883), [buster#3900](https://github.com/buster14a/buster/pull/3900) and [buster#3904](https://github.com/buster14a/buster/pull/3904) ([its record](../tape-rad-files-3743-2026-12-01/)); "after" is that tree with this change. Release builds for `znver5`, timed under the 9700X's lock on CPU 2.

## What `<immintrin.h>` costs

A unit of that one line costs 23.60 M user cycles and 76.5 M instructions on the 9700X ([`bp-tiny.sh`](scripts/bp-tiny.sh), 60 processes); an empty unit 0.45 M. It brings 166 files and 3.25 MB: 5,189 inline functions, 1.22 MB of comments, and 3,567 `#define`s, 2,460 of them function-like (597 KB, most spliced over several lines). 2,404 of the 2,460 qualify for deferral; the others have a `#` (30), a quote (11), a `/` (10), `__VA_` (4) or a `%` (1).

## On the 9700X

**The change as it goes**, against the tree before ([`measure-lazy3.sh`](scripts/measure-lazy3.sh)):

| unit | default placement, before | after | | eight placements, before | after | |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| `metagen_main.c` | 12.43 ms | 11.75 ms | -5.4% | 13.58 ms | 12.51 ms | -7.9% |
| `raddbg_server_main.c` | 13.80 ms | 13.13 ms | -4.9% | 15.15 ms | 13.87 ms | -8.4% |
| `radbin_main.c` | 21.35 ms | 20.49 ms | -4.0% | 23.05 ms | 21.48 ms | -6.8% |
| `lnk.c` | 24.35 ms | 23.55 ms | -3.3% | 26.91 ms | 25.26 ms | -6.1% |
| `raddbg_main.c` | 72.59 ms | 71.55 ms | -1.4% | 74.59 ms | 72.93 ms | -2.2% |
| the five | 144.51 ms | 140.46 ms | -2.8% | 153.27 ms | 146.05 ms | -4.7% |
| `sqlite3.c` | 13.26 ms | 13.36 ms | +0.8% | 13.97 ms | 13.83 ms | -1.0% |

Twelve rounds at the default placement ([readings](9700x/ab-final/runs.tsv), [summed](9700x/ab-final/summary.txt)); five rounds at each of eight placements, each figure the mean of the placements' medians ([readings](9700x/sweep-final/runs.tsv), [summed](9700x/sweep-final/summary.txt)). User cycles over the eight placements: the five units 719.58 M to 694.87 M (-3.4%). The `<immintrin.h>` unit: 19.18 M cycles and 59.8 M instructions ([before and after](9700x/immintrin-final/)). `sqlite3.c` runs 162.908 M instructions for 162.587 M (+0.2%), inside `tools/ci/compile-instructions-tape.txt`'s half percent.

**Three forms were measured**, each against the same tree before:

- **First** ([default placement](9700x/ab-first/), [eight placements](9700x/sweep-first/), [the `<immintrin.h>` unit](9700x/immintrin-first/)): every qualifying `#define` deferred, in a user's file too, its line checked by a byte loop calling `memchr` for each byte. The five units -1.4% in time over eight placements, but user cycles +0.45%: `raddbg_main.c` +1.2% (14 M more instructions) and `sqlite3.c` +2.4% (4.0 M more). A user's file uses most of its macros, so each was scanned and then read; and the scan cost more than it saved. The `<immintrin.h>` unit -6.7%.
- **Second** ([default placement](9700x/ab-second/), [eight placements](9700x/sweep-second/), [the unit](9700x/immintrin-second/), [profiles](9700x/profile-second/)): a system header's only, the line scanned 64 bytes a step by a class table and masks. The five units -4.4% over eight placements, user cycles -3.4%; the `<immintrin.h>` unit -19.3%; `sqlite3.c` +0.3 M instructions.
- **As it goes**: the name and `(` checked before the line's bytes, so that an object-like macro's line is never scanned. The same within noise.

**The objects are the same**: every run compiles each unit by both builds first and hashes the objects (`objects.txt` in each run); all agree but `lnk.c`'s, which embeds `__TIME__`. The five units' `-g` objects and `sqlite3.c`'s were compared apart, in a cloud container: the same.

## Tests

- **`test-tape`'s lazy macros**: a system directory with a header the front reads and one it maps. The program "function-like macros read where they are first used", whose definitions in its own file are read at once, has them split between the two headers and must give the same result (176): uses in an `#if`, in another's body and as another's argument, a body naming a macro defined after it, one defined twice the same, one undefined and defined again, one put away and given back, one asked of `#ifdef` and never read, one of no parameters, a line spliced three times, one whose splice is its line's 64th byte (the scan's carry across blocks), and two never used. A comment over two lines in a macro's line must be read at once. Four units must leave: a spaced splice, a header's macro defined again with another body in the unit's file, one used with an argument too few, and an unused one whose `#` stringifies no parameter. `test-tape` passes under MemorySanitizer.
- **The fuzzer** ([`macros_fuzz.py`](scripts/macros_fuzz.py)): random units of function-like and object-like definitions in a system header (some with the bytes that keep a line from being deferred, `#`, `##`, comments, quotes, `%`, `__VA_ARGS__`, a variadic or repeated parameter, an unbalanced body), redefinitions, `#undef`, `push_macro` and `pop_macro`, and uses in code, in `#if` and as arguments, some with an argument too many or too few. Each is compiled by the tree before and the tree after, with `-w` and without: the reason for leaving, the exit status, what is printed and the object must be the same. 6,000 units of the final form ([outputs](fuzz/)), 3,661 written by the path, none differ. (The first form's 5,000, its definitions in the unit's own file, are there too.)
- **Faults**: 17 planted in the final form, one at a time, each run against `test-tape` and 300 fuzzer units ([first](faults/final-1.txt), [second](faults/final-2.txt), [the scripts](scripts/)). 12 are caught, four of them only once the tests above were added for them (a line's 64th-byte splice, a spaced splice, a comment over two lines, an unused bad `#`). Five change nothing observable: the emitter's lookup not reading a macro (it always follows the fast expansion's lookup, which has read it); the line read with the unit's first file's bounds (the line lexer reads to the newline whatever its cursor's end); the line read into the directive's own line sink (nothing reads that sink once its tokens are made); an object-like macro's line taken as lazy (its record is filled from its own tokens when read); and a user's file's macros deferred too (only cost). The first form's campaign is [there too](faults/first-form.txt).
- **The differential** (`test-tape --differential`, the correctness inventory's two rows): every one of `tests/`'s 5,061 files and c-testsuite's 220 has the verdict it had.

## Files

- `9700x/`: each form's runs (`runs.tsv`, `objects.txt`, the host's state before and after, `summary.txt`), the `<immintrin.h>` unit's `perf stat` and profile before and after (`immintrin-*`), and profiles of `metagen_main.c` and `raddbg_main.c` on the second form.
- `fuzz/`, `faults/`: the outputs named above.
- `scripts/`: what ran.
