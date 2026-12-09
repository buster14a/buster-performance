# Tape-path bug hunt: shared instructions

Repository: /home/user/buster (a C compiler, "buster"). DO NOT edit anything under src/, docs/, tests/ or tools/;
do not rebuild the compiler; do not commit, push, or post anything to GitHub. This is a read-and-probe hunt.

## What the tape path is
`build/tapehunt/compiler-release -c file.c -o file.o` first tries the "tape path" (src/buster/compiler/c_tape*.c),
a one-pass compiler. A unit it cannot or must not take it "leaves" (bails), and the driver then compiles the unit
with the full pipeline. `--no-tape` forces the full pipeline (the control). The contract
(docs/commands/tape.md, "Strictness (#3820)" and "Compiling with it"):

1. A unit the tape path KEEPS must be one the full pipeline compiles SILENTLY (no error, no warning), and the
   generated program must behave as clang's (`clang -O0`) does. (One exception: -Wshift-op-parentheses, which the
   path prints itself, byte-identical to the full pipeline's text.)
2. Leaving is always allowed (never a bug by itself), but then stderr/exit status must be the full pipeline's.
3. Documented exceptions exist: grep docs/commands/tape.md and docs/tape-path.md before claiming a bug
   (e.g. "Evaluation order": where C leaves the order of evaluation unspecified the path may differ from clang;
   checks documented as "wider" than clang). tape.md is 200 KB: grep it, don't read it whole.

How to tell whether tape kept a unit: `BUSTER_TEST_TAPE_BAILS=FILE compiler -c x.c -o x.o` appends the reason to
FILE when the path leaves; kept units have `readelf -p .comment x.o` containing "buster tape".

## Bug classes wanted (in priority order)
- MISCOMPILE: tape KEEPS the unit and the program's behaviour differs from clang -O0 AND clang -O2 (they must
  agree with each other, else your test has undefined/unspecified behaviour: fix the test). Also not a bug:
  differences that come only from unspecified evaluation order (documented).
- CONTRACT: tape KEEPS a unit for which `--no-tape` prints anything or fails.
- CRASH/HANG: the compiler dies by a signal, asserts, loops, or uses absurd memory on any input (valid or not),
  or exits with a status/stderr different from `--no-tape`'s when it leaves.
- BOTH-ACCEPT / BOTH-SILENT: tape keeps, `--no-tape` is silent too, but clang errors (or warns by default).
  Lower priority (a checker gap shared by both paths), but record them briefly.
- INCONSISTENCY: observable differences between the tape object and the full pipeline's/clang's that matter
  (symbol binding/visibility/type/size, sections, alignment, missing/extra definitions, dependency files,
  -g/-S output oddities), or documentation that contradicts behaviour.

## Tools (in /home/user/buster/build/tapehunt)
- `./th.sh file.c [flags...]` prints one verdict line: kept=yes/no, exit codes t(ape)/n(o-tape)/c(lang),
  a verdict (ok, CONTRACT(no-tape-says), BOTH-ACCEPT(clang-error), BOTH-SILENT(clang-warns), STDERR-DIFF, TAPE-RC=)
  and, if the file has `main(`, a run comparison (run-same, RUNDIFF, LINKFAIL, clang-O0/O2-differ) and the bail
  reason. `KEEP=1 ./th.sh ...` keeps its temp dir (t.o/t.err/t.out tape, n.* no-tape, c.* clang).
  Pass `-w` for run-time probes so warnings don't make the path leave: a probe only tests the tape path's code
  generation if `kept=yes`. If kept=no, read the bail reason and rewrite the probe so the path keeps it.
- `./split.sh batch.txt DIR` splits a text file into DIR/NAME.c at lines `//// NAME`; `./runall.sh DIR [flags]`
  runs th.sh over DIR/*.c and prints the non-ok lines (all lines in DIR.results). Write MANY small probes per
  batch this way (hundreds), each isolating one thing.
- `./csm.sh FIRST LAST [csmith options]` runs csmith seeds against clang -O0 (csmith is installed).
- Example batches already run: wa1.txt, wa2.txt (single-violation probes), rt1.txt, rt2.txt (run-time probes).
- Machine: 4 cores shared with other agents; run at most 2 processes at a time (edit a copy of runall.sh to use
  `xargs -P 2`). Put your probes under build/tapehunt/<your-area>/ and scratch files there too.

## Already found (do not re-report; find NEW ones)
- `struct S { int a; } struct T { int b; } x;` kept by tape; --no-tape: "expected ';' after struct".
- `printf("%n", p)` with `const int *p` kept; --no-tape warns -Wformat.
- `int f(float x) { return x == 16777217; }` kept; --no-tape warns -Wimplicit-const-int-float-conversion.
- Both paths silent where clang warns by default: nested `/*` in a comment (-Wcomment), `scanf("%d", x)` with int x,
  -Wheader-guard, `packed` on a function, -Wsentinel, a trigraph in a string (-Wtrigraphs), `inline int g(void);`
  used but undefined (-Wundefined-inline), -Wvarargs family (va_start's second argument not the last parameter or
  of a promoted type / register; va_arg of char or float), `typedef int F(void); const F f;`, a label followed by
  a declaration or by `}` (C23 extension warnings).

## For every finding
1. Minimise it to a few lines. Re-run it by hand (not only through th.sh) and capture exact commands and output.
2. Vary it a little to learn the boundary (what makes the bug appear or vanish); record 1-3 sibling shapes.
3. Check it is not documented behaviour (grep docs/commands/tape.md docs/tape-path.md) and not an existing issue:
   `gh api -X GET search/issues -f q='repo:buster14a/buster is:issue KEYWORDS' --jq '.items[]|"\(.number) \(.state) \(.title)"'`
   (a few searches per minute at most; read-only). Note any related issue number.
4. If cheap, point at the responsible code (file:line in src/buster/compiler/c_tape_*.c) and say why.
5. Save the repro as build/tapehunt/findings/<area>/<name>.c and append an entry to
   build/tapehunt/findings/<area>.md: class, one-line title, the repro, commands + actual output, expected
   (clang / --no-tape) output, boundary notes, related issue or doc lines, suspected cause.

Your final message: the list of confirmed findings (class, one line each, repro file), then what you covered that
turned up nothing, then leads you could not finish. Be precise and do not report anything you have not reproduced.
