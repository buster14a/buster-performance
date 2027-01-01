# The second kill experiment: operators that leave their kernel. It fails on both programs

**NO-GO.** Lowering an operator that leaves its kernel with today's function costs **303 cycles on `sqlite3.c`** (kill number 220) and **246 on `raddbg_main.c`** (kill number 115), handover included.
With that in the budget, the design needs about **45.2 M cycles for `sqlite3.c`** (47.2 today, 40.5 planned) and about **193 M for `raddbg_main.c`** (187.8 today, 175.1 planned). RAD would get slower.

Run on 1 January 2027 on the 9700X with `count/` as in `e54eb570af`, built with clang 23.1.7 against `buster` `9d4cb47a9`. Each number is the median of 11 fresh processes on CPU 2; runs without and with the
handover took turns under the lock. Nothing in the compiler was changed.

| marks, chain and leaving operators together | `sqlite3.c` | `lnk.c` | `raddbg_main.c` |
| --- | ---: | ---: | ---: |
| body tokens | 542,731 | 480,067 | 1,444,775 |
| cycles a body token without the handover | 16.5 (16.3 to 17.1) | 17.0 (16.8 to 17.2) | 16.4 (16.3 to 16.6) |
| **with it** | **26.7** (26.6 to 27.2) | **39.7** (39.5 to 41.0) | **38.9** (38.6 to 39.2) |
| instructions, mispredictions a body token without | 49.6, 0.037 | 50.7, 0.051 | 51.1, 0.040 |
| with | 67.1, 0.164 | 101.4, 0.313 | 107.6, 0.268 |
| **the handover, M cycles** | **5.51** | **10.91** | **32.42** |
| planned | 1.2 | | 9.3 |
| operators that leave in the budget | 18,200 | 44,700 | 131,700 |
| **cycles for each of them** | **303** | 244 | **246** |
| kill number | 220 (4.00 M) | | 115 (15.15 M) |
| each chunk timed right after itself, so that caches and predictors know it | 4.77 M | 9.61 M | 29.82 M |

The last row is the best case for cold code, and it is above both limits too. Two earlier runs, before the last corrections, gave 5.21 and 5.57 M, and 31.15 and 32.64 M.

I divide by the budget's number of operators, because the kill numbers were set with it. The program hands over fewer: 12,160, 33,967 and 104,598, elements of static lists included. For each of those it is 453, 321 and 310 cycles.

## Why it costs that much

- **Mispredictions: 69,000 on `sqlite3.c` and 330,000 on `raddbg_main.c`,** 3.8 and 2.5 for each operator of the budget, where I had planned 1.1 and today's functions have 0.8 to 0.9. At 37 cycles each they are nearly half of the cost on `sqlite3.c` and over a third on
  `raddbg_main.c`. My explanation, which I didn't test on its own: an operator comes without its neighbours in the source, so the branches of today's functions see a mix of cases that nothing announces.
  Predictors that start cold explain only a small part, since the second run over the same chunk is just 8 to 13% cheaper.
- **Only half of the cycles are today's functions.** Samples on Zen 4 here give them 50% on `sqlite3.c` and 52% on `raddbg_main.c`. The arguments of calls take 18% and 21%, operands, saves and results 29% and 22%, lists in braces 3% and 6%.
  If all of that were free, `raddbg_main.c` would still need about 16.8 M cycles, more than its limit; `sqlite3.c` would need about 2.8 M, less than its limit.
- **Calls are the largest kind**, and on `raddbg_main.c` lists in braces are the second:

| M cycles (number; cycles each) | `sqlite3.c` | `raddbg_main.c` |
| --- | ---: | ---: |
| calls | 1.01 (1,283; 788) | 8.34 (23,259; 358) |
| what waits over a call, and its saves | 0.37 | 1.09 |
| binary operators | 0.63 (2,714; 231) | 2.89 (18,470; 156) |
| assignments | 0.37 (1,018; 362) | 2.07 (12,318; 168) |
| `?:`, `&&` and `\|\|` as values, elements of lists | 0.38 (3,973; 95) | 2.73 (33,752; 81) |
| constants, strings and names without a value | 0.54 (810; 672) | 1.27 (2,463; 515) |
| prefix operators and casts | 0.21 (900; 233) | 0.42 (6,802; 62) |
| conditions, indexes, members, arguments, `++`, `op=` | 0.30 | 0.94 |
| before the first round: `sizeof`, the walk over lists | 0.42 | 7.37 |
| sum (the rest is in ranks, leaves, calls and press) | 4.24 | 27.12 |

**Nothing that I can name brings it under the limits with room to spare.**

- *Without any work for lists and `?:`* `raddbg_main.c` keeps 22 M.
- *Second kernels* for binary operators, assignments, prefix operators, `op=`, `?:` and lists, if they took every such operator and cost nothing, would leave 3.8 M on `sqlite3.c` and 24.1 M on `raddbg_main.c`; without the work for lists as well, 16.7 M. So `sqlite3.c` would pass by
  0.2 M at the very best, and RAD would not, unless kernels took most of its 23,259 calls too, which leave mainly because of structures by value and arguments that are computed.
- *Giving the whole statement to today's walk* instead of the operator: the statements with an operator that leaves hold 21% of the body tokens on `sqlite3.c` and 68% on `raddbg_main.c` **(C)**. At today's average of about 33 and 35 cycles a token for expressions, that is 3.8 and 34 M before
  the first misprediction for going there and back, 6,300 and 30,400 times.
- *Only functions in which nothing leaves*: 10% of the body tokens on `sqlite3.c`, 1% on `raddbg_main.c`. That could save 0.9 M cycles at most on `sqlite3.c`.

## The early check, and why it was too low

Before anything was built I sampled today's compiler on the 9700X ([`leave/`](leave)). My prediction was 95 cycles an operator on `raddbg_main.c` (75 to 130) and 75 on `sqlite3.c` (55 to 110).

| today's functions alone | `sqlite3.c` | `raddbg_main.c` |
| --- | ---: | ---: |
| M cycles | 1.47 | 15.17 |
| cycles an operator | 82 | **115** (114.9 over the 132,050 operators counted, 115.2 over the budget's 131,700) |
| without strings, builtins and vectors | | 106 |
| stop number | 220 | 115 |

On `raddbg_main.c` that is the stop number itself, with a sampling error of 1.5%. I went on, since it was a toss-up and the handover would decide it. It should have counted as a warning: in the handover today's functions run 38.6 M instructions on `raddbg_main.c`, and 13.4 M of them are in helpers that the early
check had booked to the walk or to work that stays **(C, sampled here)**.

## Is it the same code?

Whole functions are compared with today's micro-ops: every statement of every sort, registers and places included, without jumps and labels, which RESULT-1's program compares on its own (1,190 of 1,195, 736 of 747 and 908 of 1,050 functions the same).

| **(C)** | `sqlite3.c` | `lnk.c` | `raddbg_main.c` |
| --- | ---: | ---: | ---: |
| **functions with the same micro-ops throughout** | **70.4%** of 2,533 | **28.9%** of 1,616 | **23.5%** of 2,406 |
| of those with an operator that leaves | 846 of 1,558 | 323 of 1,416 | 352 of 2,067 |
| functions that differ for one cause / for several | 447 / 303 | 420 / 729 | 553 / 1,288 |
| statements the same | 97.5% | 83.6% | 80.9% |
| statements with an operator that leaves the same | 80.1% | 56.2% | 51.5% |
| micro-ops in those (expressions, `if`, `while`, `return`), mine and today's | 51,169 / 50,949 | 89,216 / 87,683 | 296,719 / 305,283 |

The last row is why I trust the cost although many functions differ: the work is the same within 3%. What differs is mostly order and registers, and correcting it between the first and the last run didn't make it cheaper.

The causes, by the functions that differ for one of them only:

- `sqlite3.c`: calls 67, `?:` 57, computed arguments 44, an expression in which nothing leaves 43, constants and names 29, indexes 28, `&&` as a value 22.
- `lnk.c`: calls 78, `sizeof` 54, an expression in which nothing leaves 54, computed arguments 53, `&&` as a value 21, `?:` 20.
- `raddbg_main.c`: an expression in which nothing leaves 129, computed arguments 61, calls 47, initial values 41, `return` 39, `sizeof` 35, `?:` 22.

**Not lowered at all**, so their cost is missing above: calls of always-inline functions (276 on `lnk.c`, 479 on `raddbg_main.c`), statement expressions with the `assert` macros built on them, `sizeof` of types that only the function knows, and what depends on a value that none of these gave. On `sqlite3.c` and
`raddbg_main.c` that is 6% and 3% of the calls that leave, 11% and 6% of the conditions, 19% and 15% of the (few) single arguments, 13% and 9% of the row with `?:` and lists, and at most 3% of every other kind.

## What the first experiment had wrong

Its recordings had no types for casts. The data of a cast's `)` was a place in the source, so the kernels let more casts leave than needed, and what came after them. With the types from the engine's own tables 9,937 operators leave for a cause of their own on `sqlite3.c` instead of 14,566, and 93,803 instead of 97,774 on
`raddbg_main.c`; statements without an operator that leaves hold 61.0% of the body tokens on `sqlite3.c` instead of 56.1%. The times of RESULT-1 stand.

## What the handover does (`count/leave.h`, `leave_call.h`, `leave_full.h`, `engine.c`)

- The compiler itself is built as a library (`lib.sh`), compiles the same source first and hands over its engine: the real types, members, signatures, symbols and constants. It stands at other addresses, so no predictor or cache knows the functions when the chain starts.
- A kernel sets a bit for each operator it leaves, as before. Behind the kernels of a round's kind, those operators are collected, their operands' values and planned registers are set up as today's function expects them, it is called, and its micro-ops go to the operator's row. More than four go to a side buffer, which the
  press reads at a marker in the row. The result goes on into the later rounds.
- A call's arguments, what waits over it, its saves and its result are written for all ABI classes; the code for the rarest is taken from today's `wf_emit_call_full_cold`.
- **Not timed**, because a compiler would have it already or the recording lacks it: loading the chunk's tokens and values, the types of casts, which name has which value, and where a `for`'s three expressions begin. That makes the measured cost too low, not too high.

## What it changes in the budget

[`count/budget.py`](count/budget.py) prints it. Million cycles:

| | `sqlite3.c` | `raddbg_main.c` |
| --- | ---: | ---: |
| today | 47.2 | 187.8 |
| planned, without part 3 | 40.6 | 178.3 |
| parts 1 and 2 as measured in RESULT-1 | +0.7 | −0.6 |
| operators that leave: measured instead of planned | +4.1 | +20.4 |
| today's functions for elements of lists in bodies, which the measured number contains | −0.2 | −4.9 |
| **new total** | **45.2** (−4%) | **193.3** (+3%) |
| without that credit | 45.4 | 198.1 |
| level with today at | 412 cycles an operator | 204 |

The plan without part 3 held 1.4 and 12.0 M for these operators. Part 3's second kernels aren't built, so they are left out.

**Still assumed** in these totals: telling type names from other names (0.2 and 0.5 M); names, scopes and slots, counted but never timed on the 9700X (0.6 and 1.5 M); that lexer, encoder and the rest cost what they cost today when they stand around the new passes; and that the objects can be made identical, which
costs more, not less.

## What I would do next

**No build.** What is left on `sqlite3.c`, 2.0 M cycles or 4%, rests on several new passes that have to work together with identical objects, and RAD pays for it.

- The only slice that doesn't need the chain is **part 2, jumps and local declarations by lists**, in front of today's walk. Its passes take 3.9 cycles a body token on `sqlite3.c` and the stream's share, where today takes 5.2 (RESULT-1): about 0.6 M cycles, 1.3%. What the walk must do to skip that work isn't counted. I would
  count that first, and build it only if at least 1% remains.
- The chain would be worth another look only if the share of operators that leave fell to less than half on RAD. Calls and lists in braces decide that; of the groups that part 3 had chosen, constants and `?:` are
  too small.

`results-2-9700x/` has every run's line, the medians by kind, one full output for each program, the comparison of whole functions, the two earlier runs and all outputs in `raw.tar.xz`.
