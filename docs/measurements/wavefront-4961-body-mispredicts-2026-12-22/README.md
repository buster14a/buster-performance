# What lowers the mispredicts in function bodies (#4961, 2026-12-22)

Ryzen 7 9700X, CPU 2, pinned clang 23.1.4, buster main `0b259eb`. It follows
[the ceiling record](../wavefront-4961-ceiling-2026-12-21/README.md), which left `FUNC_BODY`'s mispredicts as the largest
item: 376 K of the 643 K on `sqlite3.c`.

**Answer.** No local change to the lowerer lowered them for a gain. Nine were built, all with identical objects but one: the
mispredicts move to the next branch, or the instructions that replace them cost as much. One mechanism does lower them on
the hardware, one jump for several tokens at a time, by 27 to 40% of the syntax mispredicts on `sqlite3.c`, but only when
the whole lowerer works that way; bolted onto today's structure it gives 1.6 to 2.9% of the skeleton's time. What the search
did find is a build flag: `-fno-pie`, 0.4% faster on average, 0.5 to 0.7% on five of seven corpora
([buster#5820](https://github.com/buster14a/buster/issues/5820)).

## Where they are

[`census/`](census): IBS samples of cold runs, three rounds, by branch and source line, for all seven corpora
(`sites-*.txt`), and instructions, mispredicts and calls by function (`budget-*.txt`).

- On `sqlite3.c` the first 20 branches of the lowerer hold 165 K of its 404 K, and nearly all ask what the next token is:
  does the statement start with a name (24 K), is the operand a name (17 K), does a postfix follow (17 K), is it an `if`
  (12 K), is a reduction due (10 K), is it a call (10 K).
- `wf_eval_expr` runs 164 instructions an operand on `sqlite3.c`. 46% of its instructions are register copies, spills and
  reloads, pushes and pops, and address loads (`evaluator-*.txt`).

## What one costs

- A branch with nothing to wait for completes 6 cycles after dispatch. In the lowerer the median is 11: a token's load adds
  5, and a role or operator table behind it 5 more (`waits-sqlite.txt`).
- `FUNC_BODY` on `sqlite3.c` adds up: 376 K misses x (14 cycles of refill + 12 to resolve) = 9.8 M, 49.6 M instructions at
  dispatch width, a third of them through the 4-wide decoders = 8.2 M, 208 K L1I misses x 14 = 2.9 M, stalls 0.9 M: 21.8 M
  against 22.0 M measured. The split is a fit, not a measurement. On `sqlite3.c` it predicted the results below to within
  about 0.2 M cycles.
- So here a million instructions cost about 0.17 M cycles and 5 K mispredicts about 0.15 to 0.2 M.

## What was built in the lowerer

`experiments/experiments.diff` holds all of them behind bits of one flag, `BUSTER_WF_FBX`; `experiments/stages.txt` has every
row. Objects are identical on `sqlite3.c`, `shell.c`, Lua, `raddbg_main.c`, `radbin_main.c` and `lnk.c`, but for the first.
Changes against the same tree without the bit, `sqlite3.c` / `raddbg_main.c`:

| Change | mispredicts K | instructions M | `FUNC_BODY` M cycles |
| --- | ---: | ---: | ---: |
| No shortcut for `x = 1;` and `x = y;` (it tests 21 K statements to win about 1.5 K); changes the output | -3.7 / -4.0 | +0.31 / +0.57 | +0.10 / +0.28 |
| One path for a name or an integer operand, value selected | -4.5 / -5.5 | +1.21 / +3.59 | +0.25 / +0.67 |
| The same for simple call arguments | -2.2 / -2.7 | +0.26 / +0.06 | -0.05 / +0.08 |
| Closing braces without branches on the frame's kind | -4.7 / -4.6 | +0.35 / +0.59 | -0.10 / +0.10 |
| Live-register mask in one vector step | -1.7 / -0.5 | +0.03 / +0.05 | -0.05 / +0.17 |
| One jump on a statement's first token | +6.5 / +0.7 | +0.24 / +0.38 | +0.35 / +0.09 |
| Token kinds at a fixed address, mean of three placements | +0.6 / -0.8 | -0.41 / -0.75 | -0.18 / -0.31 |
| A register window of four tokens with their roles, loaded ahead, same | +6.4 / +8.6 | +1.09 / +3.87 | +0.21 / +1.11 |
| Kind and roles in one 16-bit load, same | +5.6 / +6.8 | +1.04 / +2.53 | +0.24 / +0.83 |

One placement's repeats differ by 0.1 to 0.2 M cycles on `sqlite3.c`, so the first six rows are level or worse, not gains.

- **Merging two outcomes moves the mispredict.** The name and integer tests hold 24 K on `sqlite3.c`; one path for both saves
  4.5 K. "Is it an integer" also told the predictor that no postfix follows, so the next branches miss instead.
- **Resolving earlier needs a register the evaluator does not have.** The window cuts its mean wait from 11.7 to 9.9 cycles
  (`experiments/waits.txt`) and pays for it in spills.
- **The fixed-address kinds gain only when warm.** In cold processes they are 0.14% slower on average
  (`experiments/fixed-kinds-cold.txt`).

## One jump for several tokens

[`skeleton/`](skeleton): one pass over the engine's own body tokens, the same work a token, the next step chosen in different
ways. The symbols are strings of tokens learned by greedy pair merges on the *other* corpora. `skelall.txt` has every arm.

Syntax mispredicts a token, and cycles a token:

| | `sqlite3.c` | `raddbg_main.c` | Lua |
| --- | ---: | ---: | ---: |
| tests in the lowerer's order | .420, 37.7 | .191, 30.9 | .330, 35.7 |
| a handler per (state, class) | .406, 35.6 | .203, 29.2 | .330, 33.2 |
| 64 symbols that start at an operand and stay in the statement | **.306, 32.7** | **.154, 27.8** | **.241, 30.7** |
| 256 such symbols | **.254, 31.6** | **.125, 27.1** | **.200, 30.0** |
| one jump through a stub, then today's tests | .373, 38.7 | .183, 32.3 | .294, 36.7 |
| handlers for the frequent operands and statements inside today's tests, own copies of the work | .359, 41.3 | .174, 32.2 | .300, 37.2 |
| the same calling shared work (its own base: 38.8, 32.2, 36.5 cycles) | .357, 37.7 | .174, 31.7 | .300, 35.9 |

- Symbols that go past a statement's end are worth less than symbols that stay inside.
- The gain needs every token to go through a symbol. That is a lowerer in continuation-passing form: statements, conditions,
  arguments, indices and expressions on one explicit stack, with shared steps called from small stubs. Handlers with their own
  copies of the work lose more to the instruction cache than they save.
- Bound for such a rewrite on `sqlite3.c`: 62 to 90 K fewer mispredicts, 5 cycles a token in the skeleton, 2.7 M of 44.6 M
  cycles, 6%; 3% on `raddbg_main.c`, 2% on Lua. Its instructions would not fall by much: design E' of the ceiling record had
  every operation known in advance and still ran 150 an operand.

**Correction.** The skeleton of the ceiling record chained each token's work to the two before it, which costs 30 cycles a
token even with every branch predicted and so hid part of a mispredict's price. Here the work does not wait on earlier
tokens (23 cycles). Both versions are in `skelall.txt`. The verdict on the generated call script
([buster#5735](https://github.com/buster14a/buster/issues/5735)) stands and is clearer: 41.9 cycles a token against 35.6 for
threaded handlers, where the chained work read 41.6 against 38.4. The mispredict counts do not depend on the work.

## `-fno-pie`

`buster-wf-cc` is linked at a fixed address but compiled as position-independent code, so each table lookup loads the table's
address first. [`fno-pie/`](fno-pie): cold processes, `wf_bench --pair --copies 4 --reps 13`, ratio to today's flags at five
hot-section placements; objects of all seven corpora identical.

| | 0 | 16 | 32 | 48 | 1040 | mean |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| `sqlite3.c` | 0.988 | 0.991 | 0.998 | 0.991 | 0.997 | 0.993 |
| `radbin_main.c` | 0.993 | 0.993 | 0.997 | 0.991 | 0.994 | 0.993 |
| `shell.c` | 0.990 | 0.995 | 0.996 | 0.994 | 0.995 | 0.994 |
| `lnk.c` | 0.993 | 0.996 | 0.997 | 0.994 | 0.995 | 0.995 |
| `raddbg_main.c` | 0.991 | 0.998 | 0.997 | 0.994 | 0.999 | 0.996 |
| musl, 1,336 units | 0.999 | 0.995 | 1.001 | 1.000 | 1.001 | 0.999 |
| Lua, 33 units | 1.000 | 1.000 | 1.000 | 1.005 | 0.998 | 1.000 |

Mean of the 35 cells 0.996. Instructions fall by 1.3% on `sqlite3.c` and 1.1% on `raddbg_main.c`. The two other drivers
built from the engine agree (`fno-pie/other-drivers/`): `buster-wf-opt --wf-opt -O2` gives the same objects, status and
messages on all 1,374 units and is faster in nine of nine cells, 0.979 to 0.998, on the units it accepts; `buster-wf` gives the
same objects. The four LLVM options of
[buster#5819](https://github.com/buster14a/buster/issues/5819) still gain on top of it: mean 0.997 over 21 cells
(`fno-pie/four-flags-on-top.txt`).

## A false lead: the name table's growth threshold

On `raddbg_main.c` one branch of `wf_intern_resolve_t1_mask_cold` misses 28 K times and waits 58 cycles for each. The table of
9 to 24 byte names grows at 75% full. A lower threshold took 2 to 3% off the warm stages of `lnk.c` and `radbin_main.c`, but
repeated compiles in one process fill the table further than one compile does. In cold processes those two never reach
even 60%, and on `raddbg_main.c` growing costs more than it saves, +0.5 to +0.9% (`name-table/threshold.txt`). Read cold
processes before believing a warm table result.

## To run it again

`scripts/` holds the harness; `corp.sh`, `pair.sh`, `stages.sh`, `build.sh`, `lock.sh` and `rawsum.py` are in the
[ceiling record's `scripts/`](../wavefront-4961-ceiling-2026-12-21/scripts). The traces the skeleton reads are made with
`buster-wf --record FILE.wfr`. `ibscold.sh` needs `buildg.sh`'s driver with line tables, whose `.text` is identical to the
shipped one's.
