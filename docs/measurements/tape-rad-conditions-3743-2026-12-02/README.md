# `#if` lines of simple terms (the RAD Debugger's units on the 9700X), and the pull request's tree

buster#3743's seventeenth round, on the sixteenth's tree (`xlns`:
[`xlns-full.patch`](../tape-rad-xlists-3743-2026-12-02/scripts/xlns-full.patch) on main fd2663b8f). Release builds for
`znver5`, timed under the 9700X's lock on CPU 2, five rounds at each of eight placements
([`bp-ab2.sh`](../tape-rad-plans-3743-2026-12-02/scripts/bp-ab2.sh); `bp-shifts.sh`, `bp-build.sh` and `ab-sweep.py`
in [tape-rad-directives](../tape-rad-directives-3743-2026-12-02/scripts/)).

## A condition's cost

gdb counted the directives' work in `raddbg_server_main.c` ([`hits2.py`](scripts/hits2.py)): `front_condition` 1,743
calls (each with `front_line_expand`), `front_skip` 1,859, `front_lex_line` 4,316, `front_include` 809. Four `#if`
lines single-stepped whole ([`count_if.py`](scripts/count_if.py): the 301st, 602nd, 903rd and 1,204th calls), before
([local/count-if-xlf.txt](local/count-if-xlf.txt)) and after ([local/count-if-if5.txt](local/count-if-if5.txt)):
1,755, 2,294, 2,846 and 2,281 instructions, most in `front_lex_core` (591-716), the engine (`front_engine`,
`front_next`, `front_emit`, 400-660) and `front_evaluate` (102-340); then 282, 462, 691 and 414.

Of the 1,485 `#if` and `#elif` lines in the files `raddbg_server_main.c` includes (a regular expression's count, with
skipped groups' lines), 231 are a name or a number, 194 `defined X`, 48 `!defined X`, 13 `!NAME`, 113 `NAME op
NUMBER`, 262 `defined`s joined by `||` or `&&`, 134 a `__has_...` or `...PREREQ` macro, and 490 other.

## The change

`front_condition_simple` ([`if1-full.patch`](scripts/if1-full.patch), the measured build; the pull request's code adds
the 8-byte test of `defined` and makes 0 or 1 of `!!`): terms joined by `||` and `&&`, each a name, an integer or
`defined NAME`, `!` before it and a comparison after it, read straight from the line; anything else is the full
path's.

`if1` against `xlns`, eight placements ([`measure-if1.sh`](scripts/measure-if1.sh),
[summary](9700x/sweep-if1/summary.txt)):

| unit | user cycles before | after | | instructions before | after | |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| `metagen_main.c` | 44.87 M | 44.68 M | -0.43% | 135.017 M | 133.866 M | -0.85% |
| `raddbg_server_main.c` | 50.81 M | 50.48 M | -0.65% | 149.550 M | 148.344 M | -0.81% |
| `radbin_main.c` | 80.02 M | 79.81 M | -0.27% | 240.358 M | 239.112 M | -0.52% |
| `lnk.c` | 99.01 M | 98.76 M | -0.25% | 277.973 M | 276.504 M | -0.53% |
| `raddbg_main.c` | 294.26 M | 294.00 M | -0.09% | 1,076.004 M | 1,074.512 M | -0.14% |
| the five | 568.97 M | 567.73 M | -0.22% | | | |
| Zydis alone | 81.91 M | 81.62 M | -0.36% | 383.360 M | 383.049 M | -0.08% |
| `sqlite3.c` | 67.07 M | 66.32 M | -1.12% | 164.508 M | 162.527 M | -1.20% |

Every unit's object is one hash from both builds ([objects](9700x/sweep-if1/objects.txt)). The host was busier
during this sweep than the others (`lnk.c`'s kernel cycles 17.6 M for 13.8 M), for both builds alike.

## Tests

- **test-tape**: the lazy unit "conditions read straight from their lines" ([`conditions-program.c`](scripts/conditions-program.c)
  with [`conditions-header.h`](scripts/conditions-header.h) as `lazy.h`; clang 23.1: 4473335568911 at -O0, at -O2 with
  -fwrapv and under UBSan) and "a condition with an octal number's digit 8" (must leave).
- **Fuzzing** ([`conds_fuzz.py`](scripts/conds_fuzz.py)) against `xlns`'s compiler, with `-w` and without: seeds
  161-164 on the first build found 8 units different ([local/cfuzz-161.log](local/cfuzz-161.log) and the others,
  [local/differ](local/differ/)): `!!5LL > 3L`, `!!LL >= 2`, `!!0X1f <= 1` and `!!9223372036854775807 != ...` read
  `!!x` as `x`. With `!` making 0 or 1, seeds 161-168 found none of 20,000 ([local](local/)).
- **Faults** planted one at a time ([local](local/)): C1 (`&&` read as `||`) and C3 (a name that is no macro read as 1)
  failed the first program. C2 (`!` applied after the comparison), C4 (a digit past an octal number's taken) and C5
  (`>=` read as `>`) passed it, so it took `!HEX == 1`, `!ZERO < 2`, each comparison at equality, `!!HEX > 1` and the
  octal unit; each then failed. (A first C5, `>=` taken as `>` and its `=` left, fell back to the full path and changed
  nothing: such a line isn't simple.)

## The pull request's tree

Rounds 15, 16 and 17 on main d1b96d917 (#3953's merge, whose front is `lcfinal`'s): [`r17final.patch`](scripts/r17final.patch),
[`measure-r17final.sh`](scripts/measure-r17final.sh), [9700x/measure-r17final.log](9700x/measure-r17final.log).
`sqlite3.c`'s `--tape -c` reads 162,529,652, 162,530,938 and 162,529,795 user instructions under `perf stat` on CPU 2,
and CI's own step a median of 162,529,043 (-1.829% of 165,556,276), which `tools/ci/compile-instructions-tape.txt` now
holds. Every RAD unit, Zydis alone and `sqlite3.c`, plain and `-g`, compiles to the same bytes as with main's front,
none leaving the path. The instrumented count (`tools/ci/compile-count.sh check`, local, against d1b96d917) moves
`sqlite3.c`'s tape compile from 23,770,126 to 23,204,365 (-2.380%), stated in `compile-count/tape`.
