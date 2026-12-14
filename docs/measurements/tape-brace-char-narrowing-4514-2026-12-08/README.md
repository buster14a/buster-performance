# Tape path: same-width constants in a brace's char elements (buster#4514), 2026-12-08

The tape path left a unit to the full pipeline as `-Wconstant-conversion` where a decimal constant exactly as wide as a
signed character type was a brace's own element (`signed char t[] = { 1, 226 }`, `struct S { signed char a; } s = { 200 }`,
a 40-entry decimal `signed char` table), which clang 23 keeps quiet ([buster#4514](https://github.com/buster14a/buster/issues/4514)).
clang's `isSameWidthConstantConversion` is quiet for a character target where the conversion's context is a `{`, and
`AnalyzeImplicitConversions` gives an initializer list's elements the list's location: written braces, but not an elided
brace's implicit list (which starts at its first element), a designator's sub-object (at the designator) or a comma's
right operand (at the comma). The change marks an initializer's store whose frame's list is written in braces, cancels
the mark for a comma's value, and checks the 16-entry static run of such elements in unsigned char's range.

This record holds the 9700X timing of base and head, the clang probes and the change's gates.

## Timing (`9700x/`)

`9700x/run.sh`: both trees built with `./build.sh --config Release` under the host's lock, then for each input two
warm-up compiles of each binary and 31 alternating pairs (`measure.sh`: the order flips each pair), pinned to CPU 2,
each counted by `perf stat -e task-clock,cycles,instructions`, one lock hold per input: the method of
[tape-hex-bit-patterns-4406-2026-12-08](../tape-hex-bit-patterns-4406-2026-12-08/README.md), with 31 pairs instead of 15.
`paths.tsv` has which path wrote each object (`readelf -p .comment`) and whether base's and head's are the same bytes;
`context.log` the load and busiest processes before and after each input's hold; `lock.log` the waits for the lock;
`binaries.sha256` the two binaries, `revisions.txt` their trees.

- base: `cc041060f` (main), head: `86c810f94` (the PR's commit).
- Inputs: SQLite 3.53.2's `sqlite3.c` and `shell.c` with test-sqlite's `-D` options (`inputs.sha256`), the RAD
  Debugger bundle's `raddbg-assets.c` and its five units (`metagen` to `raddbg`) as
  `tape-claude-ky3spc/raddebugger-tape-5b0d5f6/options.sh` gives them, and two generated tables of 1,048,576 decimal
  entries `(i * 37 + 11) % 256`, as `signed char` (`table-schar`, which base leaves and head writes) and as
  `unsigned char` (`table-uchar`, which both write: the control for the 16-entry run's range change).

`9700x/summarize.sh RESULTS.TSV` made `summary.tsv`: medians of task-clock, the median and quartiles of each pair's
head/base ratio, the change of the mean instructions. No compile exited nonzero.

| input | base ms | head ms | paired head/base−1 (median, IQR) | instructions |
| --- | --- | --- | --- | --- |
| sqlite3.c | 16.78 | 16.88 | +0.4% (−0.8% .. +1.3%) | +0.023% |
| shell.c | 5.86 | 5.95 | +0.3% (−2.2% .. +3.3%) | +0.043% |
| raddbg-assets.c | 2.03 | 2.00 | +0.0% (−5.8% .. +7.3%) | +0.099% |
| metagen | 10.22 | 10.21 | −0.4% (−1.7% .. +0.9%) | +0.003% |
| raddbg_server | 11.73 | 11.74 | −0.2% (−1.6% .. +1.5%) | +0.039% |
| radbin | 17.80 | 18.02 | +1.2% (−0.1% .. +2.2%) | +0.031% |
| radlink | 21.83 | 21.88 | +0.4% (−0.6% .. +0.9%) | +0.017% |
| raddbg | 55.99 | 56.17 | +0.3% (+0.0% .. +0.5%) | +0.076% |
| table-schar | 305.93 | 3.92 | **−98.7%** (−98.7% .. −98.7%) | −98.675% |
| table-uchar | 3.78 | 3.80 | +0.0% (−3.4% .. +3.2%) | +0.064% |

Every object but `table-schar`'s is the same bytes in base and head, all the tape path's. `table-schar`'s base object
is the full pipeline's (the unit left on its first entry past 127) and head's is the tape path's, through the
16-entry run at unsigned char's speed (3.92 ms against `table-uchar`'s 3.80); the two objects' `.data` and clang's
`-c` object's are the same 1 MiB (`3a814d27…`). The other inputs' instruction changes, under 0.1%, are the binary's
code placement: base wrote each of them on the tape path already, so none holds an element the change keeps, and the
16-entry run's range costs a compare and an add per run (`tape_cc_entry_range`).

## Clang probes (`local/clang-probes/`)

`cases.txt` holds 70 one-line units (tables, members, rows, elided braces, designators of one and two levels, a
scalar's braces at top level and inside an aggregate, `(226)`, `226 + 0`, `+226`, `-(-226)`, an enumerator, `226L`,
a typedef, a union, a bit-field, commas, conditionals, compound literals, locals, the 16-entry run's tables, `short`
and `256`/`-129` controls). `run.sh CLANG HEAD BASE` compiles each with clang's `-fsyntax-only` (a
`-Wconstant-conversion` or `-Wbraced-scalar-init` warning, which the path doesn't say, so such a unit must leave) and
with each binary's `-c --tape` (`BUSTER_TEST_TAPE_BAILS` naming `-Wconstant-conversion`). `result-86c810f94.txt`:
with CI's clang 23.1.4, head matches clang on all 70 (clang warns on 26, which head leaves; of the 44 it keeps quiet,
head leaves none for `-Wconstant-conversion` and base left 36). Develop builds of
`86c810f94` and `cc041060f` in a cloud container, not timings.

Found while probing and left as they are (both buster paths agree with each other, not with clang):

- the full pipeline's exemption (`BUSTER_CHECK_LEAVES_LISTED`) is quiet under brace elision and multi-level
  designators, where clang warns (`struct S { signed char a, b; } s[2] = { 1, 200 }`);
- clang's same-width warning is a plain `Diag`, so it is printed in dead code too (`if (0) c = 226;`), where both
  paths are quiet;
- neither path says clang's `-Wbraced-scalar-init` (`struct S { signed char a; } s = { {200} }`).

## Gates (`local/gates/`)

On a Develop build of `86c810f94` in a cloud container, with CI's clang 23.1.4 and the pinned corpus (`gates.sh`):
`test-tape` (two new programs, 14 new refusals, one moved from 128 to 256), `test-tape-stream -w --expect-taken 951`
plain and with `-fPIC`, `-fpic`, `-fPIE`, `-mavx2`, `-std=c23`, `--fault 0/1/2` and the c-testsuite subset (`--expect-taken 125`),
`test-tape --differential` over `tests` (669 written, 0 differ, `--tape-floor 651`) and c-testsuite (198 of 198),
`--assembly` over `tests` (668, 1 left, `--leave-ceiling 1`), c-testsuite (plain and `-g --tape`), musl (1153) and
SQLite, and `test-sqlite` as `correctness.tests` runs it (`test-sqlite.txt`: both units the tape path's objects,
every build agreeing with clang -O0's). `base-differential-*.txt` are main's (`cc041060f`) differentials: their
per-file verdict lists are the same as head's, so no file of `tests/` or c-testsuite moves and the floors stay.

---
Agent session: [private session](https://claude.ai/code/session_01NNmNQuybCbg144MonFL6SQ)
Model: Anthropic / claude-opus-5-5
