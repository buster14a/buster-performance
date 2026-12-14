# Plans whose expansion holds a `#`, a `__LINE__` or a `__FILE__` (the RAD Debugger's units on the 9700X)

buster#3743's nineteenth round, on #3955's tree (`r18b`:
[`r18b-full.patch`](../tape-rad-conditions2-3743-2026-12-02/scripts/r18b-full.patch) on main d1b96d917). Release builds
for `znver5`, timed under the 9700X's lock on CPU 2, five rounds at each of eight placements
([`bp-ab2.sh`](../tape-rad-plans-3743-2026-12-02/scripts/bp-ab2.sh); `bp-shifts.sh`, `bp-build.sh` and `ab-sweep.py`
in [tape-rad-directives](../tape-rad-directives-3743-2026-12-02/scripts/)).

## What the engine still took

The census build ([`census7.patch`](../tape-rad-plans-3743-2026-12-02/scripts/census7.patch), which still applies)
ranked the engine's entries in `raddbg_main.c` ([local/census-r18-raddbg_main.txt](local/census-r18-raddbg_main.txt))
and in Zydis alone (`#include "third_party/zydis/zydis.h"` then `zydis.c`,
[local/census-r18-zy.txt](local/census-r18-zy.txt)). An entry's ticks include `front_segment`'s lexing of the next
segment where an invocation crosses the segment's end, so rows of tens of thousands of ticks an entry (Zydis's
`ZYDIS_NOTMIN`, 250 entries at 42 K, whose plan works) are mostly those. The engine's own cost was Zydis's
`ZYAN_ASSERT(condition)`, glibc's `assert(condition)`: 495 entries, every use. Its GNU C form has `#expr`, `__FILE__`
and `__LINE__`, and a plan's trial stopped at the builtins (and took a `#` only where the engine reads a list).

An upper bound ([`ndebug-one.sh`](scripts/ndebug-one.sh), [9700x/ndebug](9700x/ndebug/)): `raddbg_main.c` with
`-DNDEBUG` (every assert `((void) (0))`) ran 290.63 M user cycles for 285.04 M; of the difference, about 1.9 M per
compile was the front's samples and 3.2 M the generator's (the asserts' own code).

## The change

[`asrt1-src.patch`](scripts/asrt1-src.patch) on #3955's tree, the pull request's compiler code:

- a plan's trial takes a `__LINE__` or `__FILE__` of a macro's body for a marker whose token each use makes;
- every plan takes a `#` of a marker; a use in the text spells the argument as written, where it holds no macro's
  name and no name the lexer made its macro's one token (`front_raw_as_written`);
- those tokens are made once nothing else can refuse the use, in the trial's order; the line is the invocation's
  `)`'s, the file the one being read;
- a `##` of such a token stops the trial; a list's use leaves them to the engine.

With it ([local/census-asrt-raddbg_main.txt](local/census-asrt-raddbg_main.txt),
[local/census-asrt-zy.txt](local/census-asrt-zy.txt)) `ZYAN_ASSERT`'s engine entries are 82 in `raddbg_main.c` and 65
in Zydis alone (their arguments hold a macro's name); the engine's entries in all 3,608 to 3,025 and 1,004 to 531.
(The census's ticks moved with the cloud machine's load and are no measure.)

## The sweep

`r19` against `r18b`, eight placements ([`measure-r19.sh`](scripts/measure-r19.sh),
[summary](9700x/sweep-r19/summary.txt)):

| unit | user cycles before | after | | instructions before | after | |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| `metagen_main.c` | 44.32 M | 44.38 M | +0.14% | 132.752 M | 132.683 M | -0.05% |
| `raddbg_server_main.c` | 50.16 M | 50.19 M | +0.06% | 147.190 M | 147.094 M | -0.07% |
| `radbin_main.c` | 79.65 M | 79.51 M | -0.18% | 237.870 M | 237.578 M | -0.12% |
| `lnk.c` | 97.62 M | 97.40 M | -0.23% | 275.217 M | 274.799 M | -0.15% |
| `raddbg_main.c` | 292.55 M | 292.05 M | -0.17% | 1,072.746 M | 1,069.780 M | -0.28% |
| the five | 564.30 M | 563.53 M | -0.14% | | | |
| Zydis alone | 81.43 M | 80.89 M | -0.67% | 382.763 M | 380.771 M | -0.52% |
| `sqlite3.c` | 66.83 M | 66.66 M | -0.26% | 162.045 M | 160.779 M | -0.78% |

`metagen_main.c`'s and `raddbg_server_main.c`'s small rises are inside their placements' spread (44.11-44.56 M before
and 44.20-44.61 M after; 49.98-50.40 M and 50.08-50.39 M). `sqlite3.c`'s function-like macros with a `__LINE__` (`SQLITE_CORRUPT_PAGE`, `SQLITE_CORRUPT_PGNO`,
`unixLogError`) take plans now; its object-like ones (`SQLITE_NOMEM_BKPT` and kin, about 465 uses) and Zydis's
`ZYAN_UNREACHABLE` stay the engine's, since a kept expansion is copied as it is. Every unit's object is one hash from
both builds ([objects](9700x/sweep-r19/objects.txt)).

## Tests

- **test-tape**: the lazy unit "plans whose expansion holds a # of a marker, a __LINE__ and a __FILE__"
  ([`unit/unit.c`](scripts/unit/unit.c) with [`unit/lazy.h`](scripts/unit/lazy.h) and [`unit/tail.h`](scripts/unit/tail.h)
  as `lazy_big.h`'s tail; [`unit/main.c`](scripts/unit/main.c) calls `run(5)`). clang 23.1 gives 742523013 at -O0, at -O2
  with -fwrapv and under UBSan, and so do #3955's compiler and this one, with the same object
  ([local/test-tape-asrt2.log](local/test-tape-asrt2.log)).
- **Objects** (Develop builds, local): every RAD unit, Zydis alone and `sqlite3.c`, plain and `-g`, compile to the same
  bytes with #3955's compiler and this one, none leaving the path.
- **Fuzzing** against #3955's compiler, with `-w` and without, each unit's verdict, status, stderr and object compared:
  [`asrt_fuzz.py`](scripts/asrt_fuzz.py) (assert's forms and wrappers, `__LINE__` or `__FILE__` alone, a variadic one,
  `__COUNTER__`, a `__LINE__` pasted and spelled through second macros, a macro defined again; arguments of names,
  numbers, literals with escapes, comments, new lines, splices, macros' names, lazy ones of a system header; uses in
  the unit, a header and a system header; `#line` between), seeds 192-195, 5,000 units
  ([local/afuzz-192.log](local/afuzz-192.log) and the others); #3954's X-macro lists' fuzzer, seeds 196-197, 3,000
  ([local/lfuzz-196.log](local/lfuzz-196.log)), and invocations', seeds 198-199, 2,000
  ([local/ifuzz-198.log](local/ifuzz-198.log)). None differ.
- **Faults** ([`plant_r19.py`](scripts/plant_r19.py), [`faults_r19.sh`](scripts/faults_r19.sh)), one at a time:
  - L1, the line taken where the engine was last (`F->current_end`): the unit leaves the path
    ([local/test-fault-L1.log](local/test-fault-L1.log));
  - S1, an argument spelled as written though the lexer made a name in it its macro's one token: the new unit and the
    program "macros" give other values ([local/test-fault-S1b.log](local/test-fault-S1b.log); its first form left the
    check's function unused, which `-Werror` refused, and its test ran the binary before);
  - F1, `__FILE__` the main file's: the object differs ([local/test-fault-F1.log](local/test-fault-F1.log));
  - S2, the argument's last token left out of its string: three programs fail
    ([local/test-fault-S2.log](local/test-fault-S2.log));
  - P1, a `##` of a `__LINE__` let into the trial: passes ([local/test-fault-P1.log](local/test-fault-P1.log)). At the
    use the paste comes before the line's token is made, fails, and leaves the use to the engine.

## The pull request's tree

Round 19's two commits on main 4d93bf3f9 (#3955's merge, whose tree is #3955's head f6cdd904a): test-tape passes, `check-call-graph` passes
([local/callgraph-r19.log](local/callgraph-r19.log)). The instrumented count (`tools/ci/compile-count.sh check`, local,
against f6cdd904a; [local/compile-count7b.log](local/compile-count7b.log)) moves `sqlite3.c`'s tape compile from
23,298,351 to 23,020,050 (-1.194%), stated as -1.19 in `compile-count/tape`; the full pipeline's is unchanged. CI's own
step on the 9700X reads 160,777,635 tape instructions ([9700x/sqlite3-instructions-r19.txt](9700x/sqlite3-instructions-r19.txt)),
-1.08% of 162,529,043, which `tools/ci/compile-instructions-tape.txt` now holds.
