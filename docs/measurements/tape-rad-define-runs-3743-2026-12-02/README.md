# A run of `#define` lines, a new name's bytes, a plan's room (the RAD Debugger's units on the 9700X)

buster#3743's fifteenth round, on #3953's tree: main fd2663b8f (#3952's merge) with
[`lcfinal.patch`](../tape-rad-lazy-comments-3743-2026-12-02/scripts/lcfinal.patch), built as `lcfinal`. Release builds
for `znver5`, timed under the 9700X's lock on CPU 2, five rounds at each of eight placements
([`bp-ab2.sh`](../tape-rad-plans-3743-2026-12-02/scripts/bp-ab2.sh); `bp-shifts.sh`, `bp-build.sh` and `ab-sweep.py`
in [tape-rad-directives](../tape-rad-directives-3743-2026-12-02/scripts/)).

## Where the front's cycles were

- **By symbol** ([`profile-lc2.sh`](scripts/profile-lc2.sh), [9700x/prof-lc2](9700x/prof-lc2/), on #3953's tree):
  outside the lexer (`front_lex_text` 22-27%) and the generator, `front_segment` was 6.6% of `metagen_main.c` and 7.9%
  of `raddbg_server_main.c`, the engine (`front_engine`, `front_substitute`) 5-7% of each unit, and `tape_cc_refill`
  (`front_resolve` and `front_expand_fast`, inlined) 3.4-6%.
- **By source line** ([`measure-srcline2.sh`](scripts/measure-srcline2.sh),
  [`measure-srcline3.sh`](scripts/measure-srcline3.sh), [9700x/srcline2](9700x/srcline2/), a build with debug
  information): `front_segment`'s cycles were spread over the directives' work, the most on the identifier table's
  probe of each new name (`c_tape_base.c:750`, 0.71% of `raddbg_server_main.c`). In `raddbg_main.c`,
  `front_plan_use_plain`'s count of a plan's markers at every use (`c_tape_front.c:8010-8012`) was 0.6% of the unit's
  cycles. `__memmove_avx512_unaligned_erms` was 0.9-1.6% of each unit.
- **One `#define` line, single-stepped** ([`make_consts.py`](scripts/make_consts.py)'s header of 4,000 constants,
  [`count_lazy.py`](scripts/count_lazy.py)): 464 to 554 instructions a line on `lcfinal`'s Release build
  ([local/count_lazy.txt](local/count_lazy.txt), the trace [local/trace-lcfinal.txt](local/trace-lcfinal.txt)): the
  directive's name and dispatch some 78, ten vector constants set up again, the line's scan 43, the name's hash and
  probe 30, the new name's insertion 66 with a call of `memcpy`, the macro's record 70, and `front_segment`'s loop and
  its look for the next directive 57.
- **`memmove`'s callers** ([`memmove_callers.py`](scripts/memmove_callers.py), [local/memmove.txt](local/memmove.txt)),
  the first 4,000 calls in `raddbg_server_main.c`: `tape_ident_insert` 2,197 (29,510 bytes, 13 a call),
  `front_line_expand` 325, `tape_intern` 314, `front_define_from` 289.

## The change

[`dr1-src.patch`](scripts/dr1-src.patch) on #3953's tree ([`dr1-full.patch`](scripts/dr1-full.patch) on fd2663b8f):

- `front_directive`'s `#define` case takes the next line itself where it starts with `#define` and a space or a tab
  (`front_define_next`).
- `tape_ident_insert` stores a name of 63 bytes or fewer, with its terminating zero, as one 64-byte store.
- `front_plan_use_plain` bounds its room by the plan's length times the arguments' span plus one.

The same line now runs 328 to 435 instructions, in the Release build ([local/count_lazy2-release.txt](local/count_lazy2-release.txt))
as in the Develop one ([local/count_lazy2.txt](local/count_lazy2.txt), [local/trace-dr1.txt](local/trace-dr1.txt)).

Against `lcfinal`, eight placements ([`measure-dr1.sh`](scripts/measure-dr1.sh), [summary](9700x/sweep-dr1/summary.txt)):

| unit | user cycles before | after | | instructions before | after | |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| `metagen_main.c` | 44.89 M | 44.68 M | -0.47% | 136.267 M | 135.790 M | -0.35% |
| `raddbg_server_main.c` | 51.04 M | 50.70 M | -0.67% | 151.294 M | 150.339 M | -0.63% |
| `radbin_main.c` | 80.75 M | 80.48 M | -0.33% | 244.478 M | 243.703 M | -0.32% |
| `lnk.c` | 98.66 M | 98.32 M | -0.34% | 281.120 M | 280.217 M | -0.32% |
| `raddbg_main.c` | 295.62 M | 293.94 M | -0.57% | 1,089.756 M | 1,080.690 M | -0.83% |
| the five | 570.96 M | 568.12 M | -0.50% | | | |
| Zydis alone | 82.28 M | 81.66 M | -0.75% | 388.985 M | 383.418 M | -1.43% |
| `sqlite3.c` | 67.19 M | 67.02 M | -0.25% | 165.557 M | 165.117 M | -0.27% |

The five units' time: 117.55 ms to 117.03 ms. Every unit's object is one hash from both builds but `lnk.c`'s, which
prints `__TIME__` (`lnk_config.c`): the sweep's object check compiled its sixteen objects across a second's turn, and
both builds wrote both hashes ([objects](9700x/sweep-dr1/objects.txt)).

## Tests

- **test-tape**: the lazy units "a system header's run of #define lines in every form" (clang 23.1: 209 at -O0, at -O2
  with -fwrapv and under UBSan) and "a system header's run of #define lines with a #defineX in it" (must leave).
- **Fuzzing** ([`lazy_fuzz2.py`](scripts/lazy_fuzz2.py): [`lazy_fuzz.py`](../tape-rad-lazy-comments-3743-2026-12-02/scripts/lazy_fuzz.py)
  with a tab after `define`, white space before and after the `#`, a header whose last line has no newline, and runs
  of `#define` lines in the unit's own file), against #3953's compiler, seeds 101-104, 2,500 units each, with `-w`
  and without ([local](local/)): none differ.
- **Faults** planted one at a time, each failing test-tape ([local](local/)): F1, any byte taken after `#define`
  (found by the `#defineX` unit); F3, the cursor left one byte early; F4, a name's last byte dropped from its copy.
