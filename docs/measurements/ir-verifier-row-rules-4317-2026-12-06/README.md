# The IR verifier's one-row rules as masks in the batch (buster #4317), 2026-12-06

[buster14a/buster#4317](https://github.com/buster14a/buster/issues/4317) (from
[#3449](https://github.com/buster14a/buster/issues/3449), Phase D of
[#2924](https://github.com/buster14a/buster/issues/2924)): `ir_check_rows` proves the common rows 16 at a time
(`ir_check_batch`) and sends the others to the exact per-row check, `ir_check_instruction`. This record counts those
rows by rule, and measures one more vector form: the one-row rules alone, as masks in the batch, with calls left to the
exact check. It loses from 512 rows on, so nothing was merged.

## Which rows the batch defers

`census/census.patch` (against main `340a8522a`, not for merge) counts each batch's rows and its deferred rows by rule
and opcode, into the file `BUSTER_CENSUS` names. `-c --tier1 --lanes 1` of `sqlite3.c`, Lua 5.4.8 and musl (the CI
corpus), Develop build, in the session's container; the counts don't depend on the machine.

4,463,135 rows verified; 187,937 (4.21%) deferred:

| Rule | Rows | Share of all rows |
| --- | ---: | ---: |
| `IR_CALL` (87,408, with 214,095 arguments) and `IR_CALL_INDIRECT` (6,164) | 93,572 | 2.10% |
| `IR_LIFETIME` | 44,205 | 0.99% |
| `IR_PARAM` | 39,647 | 0.89% |
| `IR_FEXT` | 4,073 | 0.09% |
| `IR_BITCAST` | 3,730 | 0.08% |
| `IR_CBR` with the predictable hint | 1,277 | 0.03% |
| `IR_BR_INDIRECT` | 523 | 0.01% |
| `IR_FTRUNC` | 516 | 0.01% |
| atomic `IR_LOAD` and `IR_STORE`, `IR_INTRINSIC`, `IR_VCONST`, `IR_FENCE`, the stack's operations | 394 | 0.01% |

A call has 2.45 arguments on average. The one-row rules (lifetimes, parameters, float and bit casts, hinted branches)
are 93,448 rows, 2.09% of all: half of what is deferred.

## The form measured (`r1`)

`gate/r1.patch` proves those one-row rules in `ir_check_batch`: a lifetime's slot and marker and a float cast's
direction as masks; a hinted branch's flag as an exception to the flags' test; a parameter's type by a permute of the
first 64 parameters' types (a gather past them) and a bit cast's widths by `ir_type_widths`, each under a test of the
batch's lanes. `test-ir` passes with it, and its fixture finds exactly the rows of the other rules left to the exact
check. Calls, indirect branches and the rest stay deferred.

The 9700X, Release, under the lock, CPU 2, main `340a8522a` against `r1` (`gate/g1.md`; the scripts are
`ir-verifier-3449-2026-12-06/scripts`' with this directory's `mk.sh`, `gate.sh` and `chain1.sh`). TSC ticks inside
`ir_check_rows` per row, `r1` over main, medians of 5 rounds:

| Function's rows | Calls | Rows | main, ticks per row | `r1` / main |
| --- | ---: | ---: | ---: | ---: |
| under 32 | 8,612 | 139,494 | 30.09 | 0.870 |
| under 128 | 14,882 | 1,077,713 | 12.69 | 0.964 |
| under 512 | 13,678 | 3,426,687 | 10.40 | 1.007 |
| under 2,048 | 4,276 | 4,012,381 | 9.99 | 1.029 |
| under 8,192 | 703 | 2,269,955 | 9.62 | 1.046 |
| larger | 80 | 1,761,200 | 9.83 | 1.040 |
| all | 42,231 | 12,687,430 | 10.46 | 1.016 |

`benchmark-ir-source --only verify` (sqlite3.c's functions): 6.11 ms on main, 6.48 ms on `r1` (medians of 5), and 90.08
against 92.38 instructions per row. `benchmark-ir --only verify`, whose synthetic functions have none of these rows, ns
per instruction (medians of 5):

| Instructions | main | `r1` |
| ---: | ---: | ---: |
| 32 | 9.215 | 9.359 |
| 128 | 2.123 | 2.363 |
| 512 | 1.832 | 2.074 |
| 2,048 | 1.760 | 2.017 |
| 8,192 | 1.766 | 2.022 |
| 32,768 | 1.760 | 2.018 |
| 262,144 | 1.842 | 2.102 |

## What it shows

The same shape as `v4` to `v6` of the earlier record: faster in small functions, where parameters are a large share of
the rows, and slower from 512 rows on. The batch with none of these rows pays for them: 0.26 ns a row on the synthetic
functions, 2.3 more instructions a row on sqlite3.c's. The rules are 2.1% of the rows, so the exact check's whole cost
for them, spread over all rows, is a fraction of an instruction a row, and that is all a vector form may add to the
common batch. Masks and tests in `ir_check_batch` cost more than that, even without calls. No size is routed to a
different implementation (#2924), so the exact check stays these rules' one implementation, as #4317 says, until a form
adds nothing to the batch that has none of these rows.

## Files

- `census/census.patch`: the counting patch.
- `gate/`: `r1.patch`, `mk.sh`, `gate.sh`, `chain1.sh`, `base.commit`, the compilers' SHA-256, `g1.md` (the tables by
  part, size bin and input, and the benchmarks' lines) and `g1-raw.tar.xz` (the tick files and benchmark outputs).
