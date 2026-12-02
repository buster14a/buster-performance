# Runs of plain blocks (the RAD Debugger's units on the 9700X)

buster#3743's twenty-first round, on main 539c558f8 (#3957's merge, `m539`). Release builds for `znver5`, timed under
the 9700X's lock on CPU 2, five rounds at each of eight placements ([`bp-ab2.sh`](../tape-rad-plans-3743-2026-12-02/scripts/bp-ab2.sh);
`bp-shifts.sh`, `bp-build.sh` and `ab-sweep.py` in [tape-rad-directives](../tape-rad-directives-3743-2026-12-02/scripts/)).

## Where the lexer's cycles go

After #3957 the tape lexer (`front_lex_text`) was 26% of `raddbg_main.c`'s user cycles and 20 to 24% of the other
units' ([9700x/annotlex-raddbg_main/report.txt](9700x/annotlex-raddbg_main/report.txt)).

- **What it reads** ([`census-lookups.patch`](scripts/census-lookups.patch), local Develop build;
  [local/census](local/census/)): `raddbg_main.c` lexes 30.9 MB of text in 458,365 blocks into 5,445,331 tokens, of
  them 1,179,329 names and 1,467,827 numbers; Zydis's amalgamation (11.9 MB) and `raddbg.meta.h`'s embedded files
  (6.3 MB) are most of it. 1,355,854 of the numbers are `0x` and eight digits or fewer, 1,300,700 of them four bytes
  long (`0x0b`). `metagen_main.c` lexes 4.6 MB: 59,916 blocks, 380,415 tokens, 186,684 names, 12,673 numbers.
- **By line** ([`annot-lex.sh`](scripts/annot-lex.sh): `r20g`, main with debug information; [`bp-annot.sh`](scripts/bp-annot.sh);
  [`lines2.py`](scripts/lines2.py) maps the annotate's addresses to `front_lex_core`'s lines with addr2line): in
  `raddbg_main.c` the block loop has 43% of the lexer's cycles, the name lookups 34% (37% with the long names' rest
  compare), the number conversion 7% (and `front_lex_number`, 3.35% of the unit, apart).
- **Instructions and branches** ([`bp-lexmiss.sh`](scripts/bp-lexmiss.sh), [9700x/lexmiss](9700x/lexmiss/)): each
  part's share of the lexer's instructions is its share of the cycles, in both units: 3.6 instructions a cycle all
  over. 67% of the lexer's mispredictions in `raddbg_main.c` (58% in `metagen_main.c`) are the name lookups': 20% of
  the lookups miss their pair of slots and walk the slots after it (17% found there); the table holds 70,768 names in
  131,072 slots, 86% of them in their pair, 9% in the next.
- **The block loop's common way** (the annotate's instructions from the loop's head to its back edge, a block without
  an event or a comment): 334 instructions, 95 of them loads and stores of the stack and 29 moves between mask and
  general registers. The loop's state for comments and events, and the masks it keeps across its event's branch, are
  more than the registers hold.

## A first try that lost (`lex1`)

The name lookups and the number conversion in functions of their own, a hexadecimal int converted without a call
([`lex1-src.patch`](scripts/lex1-src.patch), [`measure-lex1.sh`](scripts/measure-lex1.sh),
[9700x/sweep-lex1](9700x/sweep-lex1/summary.txt)): `raddbg_main.c` +1.51%, the five +0.87%, every unit slower. The
number function was 75 instructions a number on its common way, against some 36 before.

## The change

`front_lex_plain` ([`fast4-src.patch`](scripts/fast4-src.patch), the pull request's): runs of plain blocks (no comment
open at the block's start, no `/`, no event, no digraph, no number that is more than its word, no pairs that overlap)
in a function of its own, called where the general loop's next block passes the first, cheap test. Its loop keeps its
state in registers. Its digraph test is `front_digraph`'s in vector form: with a call of `front_digraph` in the loop
(the function's first draft) every vector register went to the stack, the tables too. The
first form (`fast3`) took 237 instructions a block, 49 of them the stack's; the pull request's (`fast4`) writes a block's
places and kinds as soon as their masks are made, kept only if the block is plain: 221, 31 the stack's.

Plain runs ([`census-plain.patch`](scripts/census-plain.patch), [local/census](local/census/)): in `raddbg_main.c`
398,468 of the function's blocks in 20,114 calls (83% of the blocks plain, runs of 20); `metagen_main.c` 32,300 in
4,277 (47%, 7.5); `sqlite3.c` 38,967 in 8,297 (45%, 4.7), where a call's cost (the caller's 25 vector constants made
again, the run's state to memory and back, some 80 instructions) is what its blocks save.

## The sweeps

Against `m539`, eight placements ([`measure-fast3.sh`](scripts/measure-fast3.sh), [`measure-fast4.sh`](scripts/measure-fast4.sh);
summaries [fast3](9700x/sweep-fast3/summary.txt), [fast4](9700x/sweep-fast4/summary.txt)):

| unit | `m539` | `fast4` | | instructions | `fast3` |
| --- | ---: | ---: | ---: | ---: | ---: |
| `metagen_main.c` | 44.36 M | 44.10 M | -0.59% | -1.88% | -0.55% |
| `raddbg_server_main.c` | 50.23 M | 49.85 M | -0.76% | -1.91% | -0.70% |
| `radbin_main.c` | 78.98 M | 78.50 M | -0.61% | -1.91% | -0.63% |
| `lnk.c` | 96.66 M | 96.03 M | -0.65% | -2.09% | -0.60% |
| `raddbg_main.c` | 290.56 M | 283.48 M | -2.44% | -4.27% | -2.06% |
| the five | 642.10 M | 628.64 M | -2.10% | | -1.83% |
| Zydis alone | 81.32 M | 76.70 M | -5.68% | -6.16% | -5.04% |
| `sqlite3.c` | 66.08 M | 66.33 M | +0.38% | -1.32% | +0.66% |

(user cycles; `fast3`'s column is its own sweep against `m539`.) `sqlite3.c`'s rise is inside its placements' spread
(65.45-67.28 M before, 65.75-66.87 M after); its profile at one placement ([m539](9700x/sweep-fast4/sqlite-m539.report),
[fast4](9700x/sweep-fast4/sqlite-fast4.report)) has the lexer's share where it was: `front_lex_text` 20.08% before,
17.19% and `front_lex_plain` 2.94% after. Every unit's object is one hash from both builds of each sweep
([fast3](9700x/sweep-fast3/objects.txt), [fast4](9700x/sweep-fast4/objects.txt)).

## Tests

- **Objects** ([`obj-local.sh`](scripts/obj-local.sh), Develop builds, local): every RAD unit, Zydis alone and
  `sqlite3.c`, plain and `-g`, compile to the same bytes with main's compiler and each form, none leaving the path.
- **test-tape** ([local/test-tape-r21.log](local/test-tape-r21.log)): no program or refusal had a digraph. Now each of
  `<:`, `:>`, `<%`, `%>` and `%:` after 0 to 69 bytes of indentation (every place of a block, and across a block's end)
  must be refused, with a function after it: the text's end is an event, and in its block the general way finds the
  digraph (the test's first form had no function, and the fault D2 passed it, [local/test-fault-D2b.log](local/test-fault-D2b.log)
  is the second form failing D2). A unit with a `<` before a space, a `?:` and remainders at the same places must be
  compiled, with clang's values.
- **Fuzzing** against main's compiler, with `-w` and without, each unit's verdict, status, stderr and object compared:
  [`lex_fuzz.py`](scripts/lex_fuzz.py) and [`lex_fuzz2.py`](scripts/lex_fuzz2.py) (tables of numbers of every shape,
  names of 1 to 90 bytes, literals with escapes and prefixes, both kinds of comments, splices, CR LF, tabs, runs of
  punctuators, member access, arrows, bit-fields, `...`, floating constants with signs, digraphs, directives after runs
  of plain text of every length); `fast4`: seeds 307 and 313, 3,000 units ([local](local/)); `fast3`: 305, 306, 311,
  312, 6,000; `lex1`: 303 and 304, 3,000 (seed 301's units, of the fuzzer's first form, all left the path). #3954's
  invocations' (seed 320) and X-macro lists' (321) fuzzers, 1,200 units on `fast4`. None differ.
- **Faults** ([`plant_r21.py`](scripts/plant_r21.py), [`faults_r21.sh`](scripts/faults_r21.sh);
  [local/faults-r21.log](local/faults-r21.log), [local/faults-r21b.log](local/faults-r21b.log)), one at a time in
  `front_lex_plain`: a pair carried over the block's end lost (C1), the letter before a block lost (E1), the arrow's
  kind (A1), the ellipsis (P1), `<<=`'s kind (S1), a number's end place (W1), the line's start carried (L1), a point
  before a digit (N1), `%:` (D3): the fuzzers find each at once. `:>` and `%>` (D1) and a `<` at a block's last byte
  before a `:` (D2) pass the fuzzers; the new test fails both.

## The pull request's tree

Round 21's commits on main 539c558f8: test-tape passes. CI's own step on the 9700X
([9700x/count-fast4.log](9700x/count-fast4.log)) reads 158,127,280 tape instructions for `sqlite3.c` (main 160,238,563,
-1.32%), which `tools/ci/compile-instructions-tape.txt` now holds. The instrumented count (`tools/ci/compile-count.sh
check`, local) moves `sqlite3.c`'s tape compile from 22,898,140 to 23,204,553 (+1.34%: the plain loop's blocks are more
counted blocks, as its instructions are fewer), stated as +1.34 in `compile-count/tape`.
