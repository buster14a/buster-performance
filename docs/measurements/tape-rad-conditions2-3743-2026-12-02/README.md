# `#if` lines the simple reading leaves (the RAD Debugger's units on the 9700X)

buster#3743's eighteenth round, on #3954's tree (`r17final`:
[`r17final.patch`](../tape-rad-conditions-3743-2026-12-02/scripts/r17final.patch) on main d1b96d917). Release builds
for `znver5`, timed under the 9700X's lock on CPU 2, five rounds at each of eight placements
([`bp-ab2.sh`](../tape-rad-plans-3743-2026-12-02/scripts/bp-ab2.sh); `bp-shifts.sh`, `bp-build.sh` and `ab-sweep.py`
in [tape-rad-directives](../tape-rad-directives-3743-2026-12-02/scripts/)).

## What the simple reading left

A census build ([`census.patch`](scripts/census.patch), never committed) printed each condition that
`front_condition_simple` left to the full path (lexed, expanded by the engine, evaluated):

| unit | the simple reading ([local/census-if-*](local/)) | its blanks C's ([census-if2-*](local/)) | and the tokens' reading ([census-v2-*](local/)) |
| --- | ---: | ---: | ---: |
| `metagen_main.c` | 917 | 707 | 422 |
| `raddbg_server_main.c` | 939 | 716 | 427 |
| `radbin_main.c` | 1,004 | 735 | 442 |
| `lnk.c` | 1,046 | 782 | 472 |
| `raddbg_main.c` | 1,279 | 883 | 531 |

- **Carriage returns.** The RAD Debugger's own files end their lines with `\r\n`; the simple reading's blanks were
  `' '` and `'\t'`, so the `\r` before each newline made every condition there (`#if COMPILER_MSVC`, `#if OS_WINDOWS`)
  the full path's. Its blanks are now `front_is_blank`'s.
- **Parentheses and the other operators**, comments after the condition and splices: such a line's tokens are now
  made straight from its text (`front_condition_tokens`) as the expansion would give them, and handed to
  `front_evaluate`. What the full path still reads is mostly a function-like macro (`__GLIBC_USE (ISOC23)`,
  `__GNUC_PREREQ (4, 6)`), a builtin (`__has_extension`, `__has_include`) or a macro of several tokens. The third
  column is the tokens' reading's first build, which read every line that way; the pull request's tries the simple
  reading first, and the tokens' reading takes every line it takes.

## A condition's cost

[`count_if.py`](../tape-rad-conditions-3743-2026-12-02/scripts/count_if.py) single-steps four whole `#if` lines in
`raddbg_server_main.c` (its 301st, 602nd, 903rd and 1,204th calls of `front_condition`), all simple:

| build | instructions | |
| --- | --- | --- |
| round 17's simple reading | 282, 462, 691, 414 | [count-if-if5.txt](../tape-rad-conditions-3743-2026-12-02/local/count-if-if5.txt) |
| the pull request's (the simple reading, its blanks C's) | 274, 456, 687, 408 | [local/count-if-r18.txt](local/count-if-r18.txt) |
| the tokens' reading alone | 592, 1,048, 1,470, 1,005 | [local/count-if-v2.txt](local/count-if-v2.txt) |

About twice the instructions on the simple reading's own lines, so the tokens' reading comes second: alone it measured
no gain (below).

## The sweeps

`r18` is the tokens' reading alone, every line through it ([`r18-full.patch`](scripts/r18-full.patch),
[`measure-r18.sh`](scripts/measure-r18.sh), [summary](9700x/sweep-r18/summary.txt)); `r18b` the pull request's
compiler, the simple reading first and the tokens' reading for what it leaves
([`r18b-full.patch`](scripts/r18b-full.patch), [`measure-r18b.sh`](scripts/measure-r18b.sh),
[summary](9700x/sweep-r18b/summary.txt)). The pull request's tree differs from `r18b-full.patch` only in
`c_tape_test.c` (two conditions added to the test unit, below).

| user cycles | `r17final` | `r18` | | `r17final` | `r18b` | | instructions, `r18b` |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| `metagen_main.c` | 45.61 M | 45.39 M | -0.48% | 44.94 M | 44.81 M | -0.28% | -0.84% |
| `raddbg_server_main.c` | 51.69 M | 51.57 M | -0.24% | 50.99 M | 50.90 M | -0.18% | -0.78% |
| `radbin_main.c` | 80.55 M | 80.55 M | -0.01% | 80.07 M | 79.95 M | -0.15% | -0.52% |
| `lnk.c` | 99.59 M | 99.84 M | +0.25% | 98.88 M | 98.86 M | -0.02% | -0.47% |
| `raddbg_main.c` | 295.80 M | 295.41 M | -0.13% | 294.29 M | 294.07 M | -0.07% | -0.16% |
| the five | 573.24 M | 572.76 M | -0.08% | 569.17 M | 568.59 M | -0.10% | |
| Zydis alone | 81.87 M | 82.05 M | +0.22% | 81.84 M | 81.61 M | -0.28% | -0.07% |
| `sqlite3.c` | 66.75 M | 66.83 M | +0.12% | 65.96 M | 65.97 M | +0.02% | -0.30% |

The host was busier during `r18`'s sweep (`metagen_main.c`'s kernel cycles 11.6 M for 10.0-10.2 M in `r18b`'s), for
both builds alike. Every unit's object is one hash from both builds of each sweep
([r18](9700x/sweep-r18/objects.txt), [r18b](9700x/sweep-r18b/objects.txt); `lnk.c` prints `__TIME__`, so its objects
match only within the same second, and each build writes both of its hashes).

## Tests

- **test-tape**: the lazy unit "conditions read straight from their lines" (round 17's, with parentheses, the
  arithmetic, shift and bitwise operators, unary `-` and `~`, `?:`, an unsigned difference that wraps, comments between
  and after the tokens, a splice, a line ending in a carriage return, and `defined` of a macro beside parentheses;
  clang 23.1: 74473603987983 at -O0, at -O2 with -fwrapv and under UBSan) and "a condition with a splice inside a name"
  (must leave, as "a line splice inside a token").
- **Fuzzing** against the sixteenth round's compiler (`xlns`'s, before either reading of conditions), with `-w` and
  without, each unit's verdict, status, stderr and object compared: [`conds_fuzz2.py`](scripts/conds_fuzz2.py) (round
  17's [`conds_fuzz.py`](../tape-rad-conditions-3743-2026-12-02/scripts/conds_fuzz.py) with parentheses around terms
  and groups, the arithmetic, bitwise and shift operators, `?:`, unary `-`, `+` and `~`, comments and splices between
  tokens, a splice inside a name, and lines ending in a carriage return), seeds 171-178 against the tokens' reading
  alone (20,000 units, [local/c2fuzz-171.log](local/c2fuzz-171.log) and the others) and seeds 181-184 against the pull
  request's (10,000, [local/c2fuzz4-181.log](local/c2fuzz4-181.log) and the others); `conds_fuzz.py`, seeds 185-186
  against the pull request's (5,000, [local/cfuzz4-185.log](local/cfuzz4-185.log)). None differ.
- **Faults** planted one at a time in the tokens' reading:
  - V1, `defined`'s operand expanded as a macro: fails "conditional compilation" and the conditions' unit on the tokens'
    reading alone ([local/test-fault-V1.log](local/test-fault-V1.log)). The simple reading, first in the pull
    request's build, takes `defined X` itself, so the unit took two lines that only the tokens' reading takes, with
    `defined` of a macro beside parentheses (`defined(ONE) && (HEX & 1)`, `defined ONE && (ONE) && defined(SYS_TWO)`);
    planted in the pull request's build, the fault fails the unit ([local/test-fault-V1b.log](local/test-fault-V1b.log)).
  - V2, a splice inside a name taken for white space: fails the splice unit ([local/test-fault-V2.log](local/test-fault-V2.log)).
  - V4, a comment ended at its first `*`: fails the conditions' unit ([local/test-fault-V4.log](local/test-fault-V4.log)).
  - V8, `%` read as `/`: fails it with another value ([local/test-fault-V8.log](local/test-fault-V8.log)).
  - V3, `<<=` read as `<<` and its `=` left: passes ([local/test-fault-V3.log](local/test-fault-V3.log)). What follows,
    `=` then an operand, makes no line `front_evaluate` takes either way, so both builds hand the line to the full
    path.

## The pull request's tree

Round 18's three commits on main 8d965b7b1 (#3954's merge, whose tree is #3954's head 96173ce13): its compiler code is
`r18b-full.patch`'s. On that tree test-tape passes ([local/test-tape-r18-rebased.log](local/test-tape-r18-rebased.log))
and so does `check-call-graph` ([local/callgraph-r18.log](local/callgraph-r18.log)). The instrumented count
(`tools/ci/compile-count.sh check`, local, against 96173ce13; [local/compile-count6.log](local/compile-count6.log))
moves `sqlite3.c`'s tape compile from 23,204,365 to 23,298,351 (+0.405%), within half a percent, so the change states
nothing; the full pipeline's is 39,583,623 on both. `sqlite3.c`'s real tape instructions move -0.30% in `r18b`'s sweep
(162.530 M to 162.045 M), within half a percent of `tools/ci/compile-instructions-tape.txt`'s 162,529,043, which stays.
