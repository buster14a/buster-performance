# C++ text and declarations: X1's measurements (buster#6135)

X1 is the first step of C++ in the wavefront engine. `buster-wf-cxx` reads a unit's text into its token tape and builds the
index of its declarations. It compiles nothing yet. This record holds the checks against clang, the timings and the scripts
of both. The design is `docs/cxx-rust-frontends.md` in buster, the guide `docs/commands/cxx.md`, and X0's record
[`cxx-rust-x0-6135-2026-12-23`](../cxx-rust-x0-6135-2026-12-23) has the units and the prototype that X1 is compared with.

| Passes when | Result |
| --- | --- |
| Tokens equal clang's | Yes, in all 17 units of X0: 10,602,765 tokens |
| Declarations equal clang's | Yes, in the same units: 174,284 rows, none missing and none extra |
| The text costs at most 38.5 user cycles a token (1.25 times X0's 30.8) | **34.1**, 34.0 to 34.2 over eight code placements |
| C's objects are identical, C's speed within 1% | `buster-wf-cc` is the same file as main's, and so are the objects of the other three C programs |
| A tiny unit gets no 2 MiB page for the tables | It gets none: six pages for an empty file with the index and without it, all for the engine's own set-up |

## Speed

[`results.md`](results.md) has every unit. Whole fresh processes on the Ryzen 7 9700X (Linux 6.18.50, `perf` 7.2.9), pinned to
one core, under the machine's lock, nine runs for each figure after one that isn't counted. Medians of eight code placements.

| | Text, user cycles a token | Kernel, M cycles over 17 units | Page faults over 17 units |
| --- | ---: | ---: | ---: |
| X0's prototype | 34.5 | 111.2 | 16,374 |
| X1 | 34.1 | 99.2 | 3,622 |

- **It is the text stage only.** `buster-wf-cxx` writes the tape and compiles nothing.
- **By unit** the text costs 25.5 cycles a token (`<ranges>`) to 45.4 (pugixml). Six units cost more than in the prototype:
  pugixml (45.4 against 37.1), APInt, fmt, SimplifyCFG, Verifier and, by 0.1, json. The other eleven cost less.
- **30.8 and 34.5 are the same prototype.** The first is the text stages alone, by their own counters. The second is the
  whole process, as X1's 34.1 is. The limit was set from the first, so it is the harder comparison.
- **The index** costs 283 cycles for each declaration, with 783 instructions and 3.0 mispredicts: 1.9 M cycles on the
  containers unit and 2.6 M on llvm's. The design had guessed 0.6 and 0.7.
- **Small units:** an empty file takes 0.16 ms, a `<cstdio>` program 0.45 and `<vector>` 1.16, each with the index.
- **The budget.** [`budget.md`](budget.md) is X0's with X1's three measured rows: 10.2 ms for the containers unit and 19.1
  for llvm's, where it said 10.6 and 19.7.

The timed binaries (`sha256.txt`) are buster#6234 after its merge with buster#6214. Two earlier versions gave 34.0 and 33.8
cycles a token. The very first run counted `taskset`'s own start in each process, about 60 page faults, and was thrown away.

## Compared with clang

clang is 23.1.8 (`8bd1f7f0e771`), as in X0. buster's `tools/wavefront/wf_cxx_check.c` compares tokens, and the plugin
[`declarations/decls.cpp`](declarations/decls.cpp) prints clang's declarations in the driver's form.

| Check | Result |
| --- | --- |
| Keywords, predefined macros and feature queries in 12 dialects (`--facts`) | 288 words, 1,388 answers, all equal |
| 217 spellings in every place that a macro can put them, 67 conditions (`--places`) | 1,936 units, none different |
| Random units (`--generate`), with macro calls over several lines | 16,000 from four seeds, all equal |
| Fixtures (`--fixtures`), with clang 23.1.4 as well | 25, six of them refused by both compilers |
| The same checks, and X0's 17 units, in an ASan and UBSan build | no report |
| 22,000 damaged programs in that build (`declarations/damage.py`, seeds 6, 7 and 8) | no crash, no hang |

**Whole libraries** (`libraries/compare.py`):

| Set | Units that clang accepts | Equal | Tokens | Declarations |
| --- | ---: | ---: | ---: | ---: |
| First: Boost, abseil, Eigen, range-v3, GoogleTest, Catch2, oneTBB, LLVM, clang, libstdc++ 13, 14 and 15, libc++ 18 | 207 | 203 | 158,026,176 | 2,827,374 |
| Second: one unit for each of 66 packages | 65 | 65 | 33,108,867 | 591,533 |

The first set's differences were fixed as they showed, so it says little about code that X1 hasn't seen. The four units that
aren't equal are libc++'s, which the driver refuses: its headers use `_Pragma("push_macro")`. The second set was chosen
when the first had passed. **At the first try, 52 of its 65 units were right** ([`results-2-before.txt`](libraries/results-2-before.txt)).
The others:

| Unit | What was wrong |
| --- | --- |
| Cap'n Proto, CGAL, OpenCV, Protobuf, SOCI, VTK, Xerces, and five of those below | `__LINE__` in a macro call over several lines had the call's first line. For one that is written on a later line, gcc and clang agree on another number (buster#6237, C has it too) |
| Qt | `<QtCore>` found the directory of that name before the file, and read it as an empty header (buster#6217, C has it too) |
| PCL | its lists of point types filled a table, and the unit was refused |
| libtorrent, Imath | names brought by a using-declaration were not followed to what they name, so functions were taken for variables |
| Imath | `R (C::*name)() const` was refused |
| Ogre, pybind11 | no error: a typedef behind `__attribute__((...))` starts there for the driver, and for clang sometimes there and sometimes behind it. Both now print the place behind it |

**What isn't counted as a difference:**

- **`struct A { struct B *b; };`** also declares `B`, beside `A`. The index has no row for it, by design. Where a later
  declaration mentions `B` first, it gets the row that clang gave the member ("named in a class first").
- **boost-wave** holds `__TIME__`, so it is equal only when both compilers run in the same second.
- The plugin leaves out what clang makes up by itself: implicit instantiations, static assertions, empty declarations.

**A correction.** Until the review of buster#6234 the checker took a number a little lower than clang's for a line number, and
accepted it. That would have passed ordinary mismatches, and it hid the fault in the table's first row: this record first said
59 of 65. No difference in tokens is accepted now, and all results here are from the strict checker.

**In C.** The comparisons showed thirteen bugs that C's text stages have too: buster#6197, #6198 (five), #6207, #6208, #6212,
#6213 (two), #6217 and #6237. `buster-wf-cxx` gets eight right. It shares #6198's five, and the older #5913 and #5916.

## Files

| File | Is |
| --- | --- |
| `build.sh`, `sha256.txt` | builds the driver at the eight placements. The timed binaries' hashes |
| `time.sh`, `report.py`, `out/`, `results.md` | the timing, its raw output, and the tables |
| `budget.py`, `budget.md` | the design's budget with X1's rows |
| `declarations/` | the plugin, the comparison of X0's units (`units.sh`), the maker of the frozen lists (`fixtures.sh`), and the damaged programs (`damage.py`) |
| `libraries/` | the comparison, the packages with their hashes, the second set's headers, and each unit's result |
| `facts/` | the three scripts that write buster's `cxx_clang_facts.h` from clang's answers, and the names that they ask about |

## Running it again

```sh
declarations/units.sh DRIVER decls.so                   # X0 is X0's corpus, FLAGS its corpus/flags.sh
WORK=DIR libraries/compare.py DRIVER second             # its head says what DIR holds; 40 s on four cores, the first set 5 min
./build.sh BUSTER_TREE bin1                             # then on the 9700X, one hold of its lock each:
exclusive.sh ./time.sh text                             # and index, tiny, pages
./report.py out > results.md && ./budget.py ../cxx-rust-x0-6135-2026-12-23 out > budget.md
```
