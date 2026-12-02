# A body's tokens copied as runs (the RAD Debugger's units on the 9700X)

buster#3743's twentieth round, on #3956's tree (`r19`: [`r18b-full.patch`](../tape-rad-conditions2-3743-2026-12-02/scripts/r18b-full.patch)
and [`asrt1-src.patch`](../tape-rad-asserts-3743-2026-12-02/scripts/asrt1-src.patch) on main d1b96d917, the same code
as main 27794e467). Release builds for `znver5`, timed under the 9700X's lock on CPU 2, five rounds at each of eight
placements ([`bp-ab2.sh`](../tape-rad-plans-3743-2026-12-02/scripts/bp-ab2.sh); `bp-shifts.sh`, `bp-build.sh` and
`ab-sweep.py` in [tape-rad-directives](../tape-rad-directives-3743-2026-12-02/scripts/)).

## The cost

`front_substitute`, the engine's substitution of a macro's body, was 2.2% of `raddbg_main.c`'s user cycles. Its general
loop, which every function-like macro takes, went through the body a token at a time: two tests of a `##` beside the
token, one of its kind, a reservation of the expansion's buffer, then the item's tokens copied one by one with a test of
each one's white space. [`count_sub.py`](scripts/count_sub.py) single-stepped 32 calls spread over `raddbg_main.c`
([local/count-sub.txt](local/count-sub.txt)): 82 to 105 instructions for the short ones, 236 to 2,997 for most, 7,981
for one.

## The change

- A run of the body's tokens that are no parameter, no `#` and no `##`'s right operand is copied in one pass with one
  reservation, the first with the white space an empty argument before it left.
- An item's tokens are one `memmove`, then its first token's white space: its parameter's in the body, and an empty
  argument's before it.

A first form ([`subst1-src.patch`](scripts/subst1-src.patch), `r20`) also left a `##`'s left operand to the general way;
the pull request's ([`subst2-src.patch`](scripts/subst2-src.patch), `r20b`) copies it in the run, since the `##` takes
its left operand from the end of what was made either way.

## The sweeps

Against `r19`, eight placements ([`measure-r20.sh`](scripts/measure-r20.sh), [`measure-r20b.sh`](scripts/measure-r20b.sh);
summaries [r20](9700x/sweep-r20/summary.txt), [r20b](9700x/sweep-r20b/summary.txt)):

| unit | `r19` | `r20b` | | instructions | `r20` (first form) |
| --- | ---: | ---: | ---: | ---: | ---: |
| `metagen_main.c` | 44.27 M | 44.02 M | -0.57% | -1.54% | -0.68% |
| `raddbg_server_main.c` | 50.13 M | 49.84 M | -0.59% | -1.45% | -0.52% |
| `radbin_main.c` | 79.58 M | 78.70 M | -1.12% | -2.67% | -0.73% |
| `lnk.c` | 97.44 M | 96.46 M | -1.01% | -2.47% | -0.72% |
| `raddbg_main.c` | 291.70 M | 289.78 M | -0.66% | -1.30% | -0.43% |
| the five | 563.12 M | 558.80 M | -0.77% | | -0.55% |
| Zydis alone | 81.11 M | 80.94 M | -0.22% | -0.26% | -0.15% |
| `sqlite3.c` | 66.54 M | 66.63 M | +0.13% | -0.34% | +0.03% |

(user cycles; `r20`'s column is its own sweep against `r19`.) `sqlite3.c`'s rise is inside its placements' spread
(66.26-66.99 M before, 66.30-66.92 M after). Every unit's object is one hash from both builds of each sweep
([r20](9700x/sweep-r20/objects.txt), [r20b](9700x/sweep-r20b/objects.txt); `lnk.c` prints `__TIME__`, and each build
wrote the same hashes as the other).

## Tests

- **Objects** (Develop builds, local): every RAD unit, Zydis alone and `sqlite3.c`, plain and `-g`, compile to the same
  bytes with #3956's compiler and each form, none leaving the path.
- **test-tape**: a new program, "the white space of expansions a # spells" ([`unit/sp.c`](scripts/unit/sp.c), run(5) by
  [`unit/main.c`](scripts/unit/main.c)): a `#` of expansions through a second macro, with empty arguments at either end
  and in the middle, parameters with and without white space around them, and `##` operands. clang 23.1 gives
  779035812 at -O0, at -O2 with -fwrapv and under UBSan, and so does every build. No program before it spelled an
  expansion's white space ([local/test-tape-subst3.log](local/test-tape-subst3.log)).
- **Fuzzing** against #3956's compiler, with `-w` and without: #3954's invocations' fuzzer (seeds 201-202 on the first
  form, 205-206 on the pull request's, 1,000 units each), its X-macro lists' (203, 207: 1,500 each) and #3956's asserts'
  (204, 208: 1,250 each) ([local](local/)). None differ.
- **Faults** ([`plant_r20.py`](scripts/plant_r20.py), [`faults_r20.sh`](scripts/faults_r20.sh)) on the first form
  ([local/faults-r20.log](local/faults-r20.log)) passed three of four: a run's first token without an empty argument's
  white space (R1), an argument's first token without its parameter's (R3), and a run that takes a `##`'s left operand
  (R2, which changes nothing: the second form makes it the rule). Hence the new program; on the pull request's code
  ([local/faults-r20b.log](local/faults-r20b.log)) all four fail: R1 and R3 the new program, R2 (now a run that starts at
  a `##`'s right operand) two programs that leave at "a ## without its operands", R4 (an argument copied a token short)
  the program "macros".

## The pull request's tree

Round 20's two commits on main 27794e467 (#3956's merge): `check-call-graph` passes
([local/callgraph-r20.log](local/callgraph-r20.log)). The instrumented count (`tools/ci/compile-count.sh check`, local,
against 27794e467; [local/compile-count8b.log](local/compile-count8b.log)) moves `sqlite3.c`'s tape compile from
23,020,050 to 22,898,146 (-0.529%), stated as -0.53 in `compile-count/tape`; the full pipeline's is unchanged.
`sqlite3.c`'s real tape instructions move -0.34% in `r20b`'s sweep (160.779 M to 160.238 M), within half a percent of
`tools/ci/compile-instructions-tape.txt`'s 160,777,635, which stays.
