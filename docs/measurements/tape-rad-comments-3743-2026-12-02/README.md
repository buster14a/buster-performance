# Line comments in the runs of plain blocks (the RAD Debugger's units on the 9700X)

buster#3743's twenty-fifth round, on #3958's tree (`fast6`: main 539c558f8 with
[`fast4-src.patch`](../tape-rad-lexer-3743-2026-12-02/scripts/fast4-src.patch),
[`num2-src.patch`](../tape-rad-numbers-3743-2026-12-02/scripts/num2-src.patch) and
[`fast6-src.patch`](../tape-rad-prefetch-3743-2026-12-02/scripts/fast6-src.patch)). Release builds for `znver5`, timed
under the 9700X's lock on CPU 2, five rounds (ten in the last sweep) at each of eight placements.

## Why

Round 24's annotates put the general block loop at 18%, 26% and 35% of `front_lex_text` in `raddbg_main.c`, `lnk.c` and
`metagen_main.c`. `front_lex_plain` took no block with a `/`, and the RAD Debugger's own code has a comment line every
few lines (`//-` notes, `////` rules), so most of the general loop's blocks there held a `//` or started inside one.

## The forms

Each patch applies to `fast6`'s tree and touches `c_tape_front.c` alone.

- `fast8` ([`fast8-src.patch`](scripts/fast8-src.patch)): `front_lex_plain` masks a block's line comments as the
  general loop does (from each line's first `//` to its newline, and from the block's start where one is open, the carry
  going to the next block and to and from the general loop) and takes their bytes out of the words, the punctuators and
  the events with `& ~line_comment`. A `/*`, a `*/` outside the comments, a splice (a backslash with only white space
  before its newline, or one the block's end may hide) and the text's end (the zeros past it are events, which a comment
  would hide) stay the general loop's. The general loop calls it for a block with no event before its first `/`.
- `fast9` ([`fast9-src.patch`](scripts/fast9-src.patch)), the pull request's: and not for a block with a `/*`. The
  census ([`census-r25.patch`](scripts/census-r25.patch), [local/census.txt](local/census.txt)) found `fast8`'s calls
  returning at once 57% of the time (3,698 of `metagen_main.c`'s 6,470; 10,536 of `sqlite3.c`'s 18,760), nearly all at a
  block with a `/*`; `fast9`'s return at once 373 and 56 times, and take the same blocks.
- `fast10` ([`fast10-src.patch`](scripts/fast10-src.patch)): `fast9` with a comment's bytes given zero codes (one
  masked move) instead of the masks, so that a block with no comment pays nothing for them.
- `fast12` ([`fast12-src.patch`](scripts/fast12-src.patch)): the block's work in one always-inline function,
  instantiated twice: `front_lex_plain` as `fast6`'s for blocks with no `/` (its code `fast6`'s again), and a second
  function for runs with comments, called where the first stopped at a block with a `//`. (A first try with both kinds
  of block in one loop put nine of its values on the stack at every block's start, and its count and place in a vector
  register.)

## The sweeps

User cycles against `fast6`; [`measure-fast8.sh`](scripts/measure-fast8.sh),
[`measure-fast9.sh`](scripts/measure-fast9.sh), [`measure-fast10.sh`](scripts/measure-fast10.sh),
[`measure-fast12.sh`](scripts/measure-fast12.sh) and [`measure-final25.sh`](scripts/measure-final25.sh), whose summaries
are in [9700x](9700x/):

| unit | `fast8` | `fast9` | `fast10` | `fast12` | `fast9`, ten rounds | `fast12`, ten rounds |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| `metagen_main.c` | -0.32% | -1.13% | -0.88% | -1.18% | -1.52% | -1.13% |
| `raddbg_server_main.c` | -0.16% | -1.13% | -0.90% | -1.05% | -1.36% | -1.14% |
| `radbin_main.c` | -0.36% | -1.12% | -0.60% | -0.68% | -1.08% | -0.74% |
| `lnk.c` | -0.73% | -1.09% | -0.81% | -0.78% | -0.96% | -0.60% |
| `raddbg_main.c` | -0.17% | -0.15% | +0.12% | +0.03% | -0.20% | -0.14% |
| the five | -0.17% | -0.45% | -0.22% | -0.29% | -0.49% | -0.37% |
| Zydis alone | +0.86% | +0.86% | +0.58% | +0.67% | +0.91% | +0.40% |
| `sqlite3.c` | +1.28% | +0.12% | -0.30% | +0.33% | -0.20% | +0.51% |

(`fast9`, `fast10` and `fast12` were each measured in their own sweeps with `fast6`; the three-way sweeps also had
`fast9`, and these columns are each tree against the same sweep's `fast6`.) `fast10` ran as many instructions as `fast9`
but 0.25 to 0.7% more cycles on the RAD units: the zeroed codes wait on the comment's mask, which waits on the carried
comment, and every mask of the block waits on them. `fast12`'s `front_lex_plain` is `fast6`'s loop again (but for its
registers), and Zydis alone ran 0.7 M fewer instructions than with `fast6`, yet 0.4% more cycles: part of the cost is
not the loop's (the general loop's code changed around its new call). The pull request takes `fast9`, better on the five
in every sweep and on `sqlite3.c` than `fast12`, and one loop. Instructions with `fast9` against `fast6` (ten rounds):
`metagen_main.c` -1.86%, `raddbg_server_main.c` -1.77%, `radbin_main.c` -1.38%, `lnk.c` -1.25%, `raddbg_main.c` -0.26%,
Zydis alone +0.38% (its 182,145 plain blocks, with no comment, pay some 7 instructions each for the masks), `sqlite3.c`
+0.25%.

Every unit's object is one hash from every build of each sweep (`objects.txt`; `lnk.c` prints `__TIME__`, and in two
sweeps its hash changed once, between one run and the next, for every build alike).

## Tests

- **Objects** (Develop builds, local, round 21's
  [`obj-local.sh`](../tape-rad-lexer-3743-2026-12-02/scripts/obj-local.sh)): every RAD unit, Zydis alone and
  `sqlite3.c`, plain and `-g`, the same bytes as `fast6`'s with `fast8`, `fast10`, `fast12` and the pull request's tree
  ([local/objects-r25.log](local/objects-r25.log)).
- **test-tape** passes ([local/test-tape-r25.log](local/test-tape-r25.log)). Its line comments, units that ended right
  after the comment, had the text's end (an event) in the comment's blocks, which the general loop then took: they now
  run a second time with a function after them (comments of 0 to 69 bytes, and from 64 places), and a line comment that
  the general loop opens (a block comment before it in its block) runs on into a run of plain blocks, after 0 to 69
  bytes of indentation.
- **A fuzzer of line comments** ([`comment_fuzz.py`](scripts/comment_fuzz.py)) compares each unit's verdict, status,
  output and object between two builds, with `-w` and without: comments holding every event the loop masks (quotes, `#`,
  backslashes, `@`, backticks, bytes past ASCII, `??/`), `*/`, `/*`, `//`, `///`; comments that end in a splice (with
  white space before its newline or not), in CR LF, at the unit's and the header's end with no newline; `//` after
  tokens, inside expressions and directives, at the text's start; division and `/=` in every spacing, `*//`, `/ *p`,
  `x/**/y`. Against `fast6`'s build, none of 6,000 units differed with the pull request's tree (seeds 509 and 510), nor
  of 6,000 each with `fast8`, `fast10` and `fast12` ([local](local/)). Round 21's two lexer fuzzers found none of 3,000
  with each.
- **Faults** ([`plant_r25.py`](scripts/plant_r25.py), [`faults_r25.sh`](scripts/faults_r25.sh),
  [local/faults-r25.log](local/faults-r25.log)): seventeen faults planted one at a time in the pull request's tree, each
  built and run through test-tape and both fuzzers (300 units each). test-tape fails with fourteen (C15 hangs until its
  timeout), and the comment fuzzer finds the same fourteen. One of them, C9 (the call passes no open comment in), passed
  test-tape until its case of a comment that the general loop opens and a run goes on with; the fuzzers found it at
  once. Three are equivalent: C11 (with no block comment open, a `*/` outside the line comments lexes as `*` and `/`
  either way), C16 (the letters' mask: a sign after a letter is a punctuator, never in a comment) and C17 (a comment as
  white space for a line's first token: a comment ends at a newline, where that test starts again).

## The pull request's tree

The instrumented count with rounds 21, 22, 24 and 25 moves +0.886% against main 7d7620708
([local/compile-count-r25b.log](local/compile-count-r25b.log)), stated as +0.89 (round 25 +0.48: the plain loop's blocks
are counted more). CI's own step on the 9700X ([`count-fast9.sh`](scripts/count-fast9.sh),
[9700x/count-fast9.log](9700x/count-fast9.log)) reads 158,429,487 tape instructions for `sqlite3.c` (`fast6`
158,027,662, +0.25%), inside the band of #3958's 158,127,280 (+0.19%), which stays. (The trees there are main 539c558f8
with the patches, whose own baseline file is older: its FAILED lines are against that.) `check-call-graph` passes.
