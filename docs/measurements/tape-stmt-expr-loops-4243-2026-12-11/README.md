# buster#4243: loops inside statement expressions on the tape path (2026-12-11)

The tape path compiles a statement expression's statements in an engine that runs inside the expression machine
(`tape_cc_stmt_expr_statements`). It took blocks, declarations, expressions, `if` and `do`. Every other statement
left the unit for the full pipeline: `while`, `for`, `break`, `continue`, `switch`, `goto`, labels, `return` and
`asm`.

The change is [`raw/stmt-expr-loops-1351a6b0b.patch`](raw/stmt-expr-loops-1351a6b0b.patch): `1351a6b0b`, on the
transparent-union slice `7c29e501a` ([its record](../tape-transparent-unions-4243-2026-12-11/)), on main
`4ec7c5080` with the two #3817 slices. It takes `while`, `do` and `for`, with `break` and `continue` that stay inside
the statement expression (`c_tape_stmt_loops.c`):

- **Before a loop**, the values of the expression around it leave their registers, as before an `if` or a `do`.
  Otherwise a call in the body would spill them on its own path, again each time around.
- **`while (C) S`:** `C`'s start is the loop's top. Its false jumps and the breaks are the exits, and `S` ends with a
  jump back to the top, where a `continue` jumps too.
- **`do S while (C);`:** a `break` jumps past `C`, and a `continue` to `C`'s start.
- **`for (I; C; E) S`:** `I` is read as a statement, in the `for`'s own scope. `E` is placed after `C`, behind a jump
  around it into `S`, and ends with a jump back to `C`. `S` ends with a jump back to `E`, where a `continue` jumps too.
  No token is read twice.
- **The sequence check** (`c_tape_sequence.c`) reads each clause of a loop as a full expression of its own.

**Still leaving:**
- a `break` or `continue` that would leave the statement expression;
- a loop whose condition is the constant false;
- `goto`, labels, `switch`, `return` and `asm` inside a statement expression.

## The statement-expression units of `tests/` (`raw/census-before.tsv`, `raw/census-loops.tsv`)

`raw/statement-expression-units.txt` lists the 26 units of `tests/` that compile without an error and whose first leave,
on the transparent-union slice, was the statement expression's. Each was compiled with `-c` and the gnu17 corpus
flags, and its first leave recorded (`BUSTER_TEST_TAPE_BAILS`):

| First leave | Before | With the loops |
| --- | ---: | ---: |
| a statement the engine doesn't compile | 26 | 17 (`switch`, `return`, `goto`, a label, `asm`) |
| a `break` or `continue` out of the statement expression | | 5 |
| a discarded statement-expression value from a system header's macro (`-Wunused-value`) | | 1 |
| **written by the tape path** | **0** | **3** |

The written three are `tests/checker/constant-expressions/0091.c`, `0092.c` and
`tests/checker/programs/nested-statement-regions-and-loop/nested-statement-regions-and-loop.c`.

The `-Wunused-value` unit is `tests/ci/build-budget.c`, at glibc's `CPU_AND`/`CPU_OR` (`<sched.h>`). Their `for`
loops no longer stop it earlier. Clang drops this warning inside a system header's macro, and the path's check
doesn't, so the unit leaves (wider, as before for any statement expression).

## G2: sqlite3.c's plain `-c` (9700X)

`scripts/g2.sh` on the 9700X under its lock: `measure-compile --runs 3` medians of user instructions, three orders,
pinned to CPU 2, each compiler a Zen 5 bundle build (`scripts/zen5-build.sh`). sqlite3.c has no statement expression,
and its object is byte-identical in every build:

| Run | main `4ec7c5080` | `7c29e501a` | the loops | Against `7c29e501a` |
| --- | ---: | ---: | ---: | ---: |
| `raw/g2-loops.txt` (the first working form, `27ddfa36a`) | 181,234,200 | 181,233,029 | 181,233,254 | +225 |
| `raw/g2-loops2.txt` (`1351a6b0b`) | 181,234,200 | 181,233,018 | 181,233,229 | +211 |

`27ddfa36a` differs from `1351a6b0b` in tests, comments and the guide only.

## Checks

On `1351a6b0b` (`raw/local-checks-1351a6b0b.txt`), Develop build unless named:

- **test-tape `--cross-check`:** 344 programs, 1,427 refusals. The new program `tests/tape/stmt-expr-loops/loops.c`
  runs against clang's value at the four window sizes. Its counters and sums are the function's own locals, read
  after the statement expression. It covers values of the expression around a loop, calls in a loop's body, a `do`'s
  and a `while`'s `continue`, nested loops and statement expressions, and comma conditions.
- **Eight new refusal rows:** a `break` and a `continue` out of a statement expression, a constant-false loop, a
  `goto`, a `switch` (in place of the old `for` row), and `-Wunsequenced` in a `for`'s three clauses and a `while`'s
  condition (`raw/u1.c` to `raw/u4.c`).
- **The fixture's `.text`** is the same by `--tape-pipe` (the object byte-identical), by `-g`, and by `-S` assembled by
  clang.
- **test-assembly-output:** 257 checks, 0 failures.
- **CI's five tape rows** by the Develop, ASan and MSan builds: all pass, 0 sanitizer reports, 0 units differing from
  `--no-tape`.
- **`check-call-graph`:** 0 cycles.
- **The qualification** (`tools/ci/selfhost.c`) in a container: `units=50 smoke=14 probes=5 comparisons=10
  executions=10`, all 50 units by the tape path.

**Nine planted faults** (`scripts/faults.py`, `scripts/run-faults.sh`, `raw/faults-1351a6b0b.txt`), each built alone
and checked on the fixture's value against clang -O0's and on the four `-Wunsequenced` probes. All nine are caught:

- a `while`'s or `for`'s `continue` made a `break`;
- a `for`'s step without its jump back to the condition;
- a `do`'s `continue` sent to its body's start;
- a loop's exits sent to its top;
- no spill before a loop: caught only by the fixture's calls inside loops, added for it;
- a `for`'s condition, a `while`'s condition, and a `for`'s step not read by the sequence check;
- a `do`'s breaks sent to its body's start.
