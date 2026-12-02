# System headers' lazy `#define` lines with comments, and defined again (the RAD Debugger's units on the 9700X)

buster#3743's fourteenth round, on #3952's tree: main dbfdcc07e with
[`final1.patch`](../tape-rad-plans-3743-2026-12-02/scripts/) (built as `final1`; main fd2663b8f, #3952's merge, has the
same front). Release builds for `znver5`, timed under the 9700X's lock on CPU 2, five rounds at each of eight
placements ([`bp-ab2.sh`](../tape-rad-plans-3743-2026-12-02/scripts/bp-ab2.sh); `bp-shifts.sh`, `bp-build.sh` and
`ab-sweep.py` in [tape-rad-directives](../tape-rad-directives-3743-2026-12-02/scripts/)); every sweep checks that each
unit's object is the same bytes from every build (`objects.txt`).

## Where the `#define` lines went

A census build ([`census8.patch`](scripts/census8.patch) on `final1`, [`measure-census8.sh`](scripts/measure-census8.sh),
[9700x/census8-out](9700x/census8-out/)) sorts each unit's `#define` lines by how the front took them, with the TSC
ticks each class took: `lazy` (recorded unread, `front_define_lazy`), `simple` (`front_define_simple`'s one-token
bodies), and lines lexed at once, in a system header or the unit's own files, with a block comment on the line or
without. On `final1`, `metagen_main.c`:

| class | lines | ticks | per line |
| --- | ---: | ---: | ---: |
| lazy | 6,474 | 973,909 | 150 |
| simple | 826 | 314,434 | 380 |
| lexed, system, comment | 195 | 229,343 | 1,176 |
| lexed, system, other | 537 | 651,819 | 1,213 |
| lexed, user, comment | 9 | 15,463 | 1,718 |
| lexed, user, other | 703 | 907,882 | 1,291 |

[`census9.patch`](scripts/census9.patch) prints every system-header line read at once ([9700x/census9-out](9700x/census9-out/);
the printing inflates its ticks). The class "comment" is a line with a `/` that the simple path didn't take either:
glibc's constants (`__WNOTHREAD 0x20000000 /* Don't wait on children of other threads in this group */`), X11's
`keysymdef.h` in `raddbg_main.c`, and a few strings with a URL (`__VERSION__`). Lines of one token and a comment, as
`elf.h`'s `EI_MAG0 0 /* File identification byte 0 index */`, were the simple class's: on lc1 (below)
`raddbg_server_main.c`'s simple class falls from 2,812 lines to 189. Of the 537 other lines in `metagen_main.c`, 323
hold a string (the predefines' formats,
`__INT16_FMTd__ "hd"`), 145 are the first lines of spliced ones (clang's intrinsics' `__DEFAULT_FN_ATTRS \`, whose
attributes name their target by a string), 38 paste (`__INT64_C(c) c##L`) and 3 stringify: a lazy line refuses those.

## The change

- **lc1** ([`lc1-src.patch`](scripts/lc1-src.patch), [`measure-lc1.sh`](scripts/measure-lc1.sh),
  [9700x/sweep-lc1](9700x/sweep-lc1/)): the lazy line's scan passes a block comment that closes on its line
  (`front_lazy_comment_end`: 64 bytes a step, printable ASCII and tabs, no `/*` inside). On lc1
  ([`census10.patch`](scripts/census10.patch), [9700x/census10-out](9700x/census10-out/)) `metagen_main.c` records
  7,280 lines unread (806 more), `raddbg_server_main.c` 10,804 (2,796 more) and `raddbg_main.c` 19,634 (4,526 more).
  Against `final1`: the five units' user cycles -0.32%, `raddbg_main.c` +0.02%.
- **lc2** ([`lc2-src.patch`](scripts/lc2-src.patch), [`measure-lc2.sh`](scripts/measure-lc2.sh),
  [9700x/sweep-lc2](9700x/sweep-lc2/)): `raddbg_main.c`'s window manager header includes `<X11/keysym.h>`, which
  includes `keysymdef.h` (2,105 `#define` lines, no guard), and then `keysymdef.h` itself. A `#define` of a name that
  is a macro was read at once and compared with the macro, whose line was read for that; in a system header clang
  compares none (the path leaves under `-Wsystem-headers`), so a `#define` of a lazy macro not read yet replaces it
  unread, lazily.

lc2 against `final1`, eight placements ([summary](9700x/sweep-lc2/summary.txt)):

| unit | user cycles before | after | | instructions before | after | |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| `metagen_main.c` | 45.20 M | 44.94 M | -0.57% | 137.398 M | 136.267 M | -0.82% |
| `raddbg_server_main.c` | 51.84 M | 51.05 M | -1.53% | 154.116 M | 151.294 M | -1.83% |
| `radbin_main.c` | 81.14 M | 80.76 M | -0.47% | 245.374 M | 244.478 M | -0.37% |
| `lnk.c` | 99.27 M | 98.74 M | -0.53% | 282.260 M | 281.120 M | -0.40% |
| `raddbg_main.c` | 298.26 M | 296.19 M | -0.69% | 1,099.654 M | 1,089.756 M | -0.90% |
| the five | 575.71 M | 571.68 M | -0.70% | | | |
| Zydis alone | 82.41 M | 82.37 M | -0.05% | 389.059 M | 388.985 M | -0.02% |
| `sqlite3.c` | 67.30 M | 66.93 M | -0.55% | 166.439 M | 165.557 M | -0.53% |

The five units' time: 118.59 ms to 117.88 ms.

## The pull request's tree

[`lcfinal.patch`](scripts/lcfinal.patch) on main fd2663b8f ([`measure-lcfinal.sh`](scripts/measure-lcfinal.sh),
[9700x/measure-lcfinal.log](9700x/measure-lcfinal.log)): `sqlite3.c`'s `--tape -c` reads 165,557,460, 165,556,762 and
165,557,600 user instructions under `perf stat` on CPU 2, and CI's own step (`measure-compile --runs 3`) a median of
165,556,276 (-0.531% of 166,439,968), which `tools/ci/compile-instructions-tape.txt` now holds. Every RAD unit, Zydis
alone and `sqlite3.c`, plain and `-g`, compiles to the same bytes as main's front (`final1`), none leaving the path.
The instrumented count (`tools/ci/compile-count.sh check`, local, against fd2663b8f) moves `sqlite3.c`'s tape compile
from 23,970,878 to 23,770,126 (-0.837%), stated in `compile-count/tape`.

## Tests

- **Fuzzing** ([`lazy_fuzz.py`](scripts/lazy_fuzz.py)): random system-header `#define` lines (comments after, before
  and inside the body, two, empty, unclosed, nested, with a backslash, a quote or bytes past ASCII, followed by a
  splice; bodies of numbers, names, divisions, strings, splices), macros used, unused, `#undef`'d, used in `#if`,
  defined again in the header or in the unit's file, the header included twice. Each unit is compiled by main's
  compiler before #3952 (dbfdcc07e's tree, #3951's head e12bfa568) and the change's, with `-w` and without: the
  reason for leaving, the status, what is printed and the object. Seeds 71-74 against lc1 and 81-84 against lc2, 2,500
  units each ([local](local/)): none differ. The plan-use fuzzers of the rounds before
  ([`invoke_fuzz.py`](../tape-rad-plans-3743-2026-12-02/scripts/invoke_fuzz.py), seeds 91-93, 4,500 units;
  [`lists_fuzz.py`](../tape-rad-engine-3743-2026-12-02/scripts/lists_fuzz.py), seed 94, 1,500) against lc2: none.
- **test-tape**: the lazy units "a system header's macros whose lines have block comments" (clang 23.1: 65351 at -O0,
  at -O2 with -fwrapv and under UBSan) and "a system header's macros defined again" (65327).
- **Faults** planted in lc2's redefinition, each failing test-tape ([local/test-fault-A.log](local/test-fault-A.log),
  [local/test-fault-B.log](local/test-fault-B.log)): A, the name's kind not restored (`front_undefine` left out)
  before the new record, failed the first lazy unit (a `#define` the front doesn't take); B, the new line dropped,
  failed the new unit (a call of something that isn't a function).
