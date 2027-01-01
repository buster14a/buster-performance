# Function bodies are half prediction on sqlite3.c, a third on RAD, and the rest is work

Measured on 1 January 2027 on the 9700X for [buster#4961](https://github.com/buster14a/buster/issues/4961), by the method of [design.md](design.md): each
function repeated in the source, so that the same lowering runs up to eight times in a row. `buster` at `9d4cb47a9b`, clang 23.1.4, 20 to 32 runs of each input
in 3 or 4 holds.

| `FUNC_BODY` | `sqlite3.c` | `lnk.c` | `raddbg_main.c`, every third function |
| --- | ---: | ---: | ---: |
| first run, M cycles | 20.9 | 23.1 | 20.4 |
| sixth run | 10.7 | 14.7 | 13.8 |
| **sixth over first** | **0.51** | **0.64** | **0.68** |
| M instructions, first and sixth | 51.9, 51.5 | 63.9, 63.1 | 60.7, 60.0 |
| K mispredictions, first and sixth | 281, 9 | 228, 14 | 186, 20 |
| cycles saved for a misprediction saved | 37 | 39 | 40 |
| cycles a body token once predicted | 19.5 | 31.8 | 31.1 |
| instructions a body token | 95 | 138 | 137 |

What that means for a whole cold compile (mispredictions of the original's bodies times their price; cold times from the
[record of 30 December](../../wavefront-0c-after-6826-4961-2026-12-29/README.md)):

| | `sqlite3.c` | `lnk.c` | `raddbg_main.c` |
| --- | ---: | ---: | ---: |
| bodies, M cycles and K mispredictions | 21.6, 293 | 25.5, 262 | 66.3, 571 |
| **perfect prediction of bodies would save at most** | 10.9 M, **23%** | 10.3 M, **15%** | 22.6 M, **12%** |
| the work that stays | 10.7 M, 23% | 15.2 M, 23% | 43.7 M, 23% |

- **Both halves need an answer.** A design that only predicts better can't take more than these shares, and no known mechanism gets near them. On RAD the larger
  part of the bodies is instructions: 1.45 times as many a token as on `sqlite3.c`.
- **Price a misprediction in bodies at 37 to 40 cycles,** not at 26 to 35. That is what came back here for each one that went away, refill and cold loads included.
- **The cost is flat from the fifth run on,** and the eighth on `sqlite3.c` is no lower.
- **The predictor forgets a function over some dozens of others.** With up to 8 functions between, nine tenths of the second run's gain are left on `sqlite3.c` and
  `lnk.c` and three quarters on `raddbg_main.c` (0.66, 0.76 and 0.83 of a first run). With up to 64 it is half, and a third on `raddbg_main.c` (0.82, 0.86, 0.93),
  where two functions that aren't repeated stand between any two that are.
- **`rd_view_ui` doesn't learn.** It has 90 K tokens, and its sixth run costs 0.89 of the first. What a function repeats inside is predicted anyway, and the rest is
  too long ago after one pass.

## The question of design.md

`b6 / b1`, the sixth run of declarations, loops, `switch`, `case` and jumps over their first:

| | ratio | 90% interval | odd and even runs | cycles a token, first and sixth | simple tokens |
| --- | ---: | ---: | ---: | ---: | ---: |
| `sqlite3.c` | 0.65 | 0.52 to 0.70 | 0.65, 0.65 | 66, 43 | 32, 12 |
| `lnk.c` | 0.56 | 0.51 to 0.66 | 0.55, 0.57 | 61, 34 | 50, 29 |
| `raddbg_main.c` | 0.58 | 0.42 to 0.68 | 0.60, 0.55 | 58, 34 | 52, 30 |

**By the rule written down before, it is not decided on any unit:** neither prediction (0.5 or less) nor work (0.7 or more). The guess made before, about 0.6, was
right. But the question was the wrong one. On both RAD units these tokens act like the simple ones: the same share goes, and they cost little more. So there is no
separate slow part that December's replay missed. On `sqlite3.c` they are dearer, predicted or not.

**For the designs:** pick one for bodies if it lowers instructions and mispredictions together, or instructions alone on RAD. Leave out those whose only gain is
better prediction, unless they say why they get a third of it.

## Checks and limits

- **Controls.** A copy far behind everything costs 0.97, 0.95 and 0.97 of the original, per instruction. Without that correction `lnk.c` reads 0.907 and misses the 0.95
  asked for: 97 of its functions are `always_inline` and can't be repeated, and hold 5% of its instructions.
- **The runs do the same work:** their instructions are within 0.5% of each other.
- **The object** with all copies kept is the original's byte for byte on `sqlite3.c` and `lnk.c`. On `raddbg_main.c` it has the same functions, five of them with another
  size: a function with thread-local data keeps its whole prologue when a flush falls into it.
- **RAD had to be measured twice.** In a preprocessed unit everything is one file, and `buster` lowers unused static functions there that it skips when they come from an
  `#include`: 924 in `lnk.c`, 1,001 in `raddbg_main.c`. The first run had them and is not used. `hide.py` marks them `inline`, which leaves 6 and 28 functions too many.
- **RAD's headers** are Ubuntu 24.04's, not the corpus's own, and `__alignof` is replaced (buster#6842). Some 30 functions, hashes most of them, have another size than
  from the original file.
- **One build, one code placement.** The ratios compare runs of one program, so a placement shifts both sides. Absolute cycles may move by a percent or so.
- **`--perf-stages` counts a warm process.** The cold times in the second table are from a build of two days before.
- **The linear fit is rough.** The tables by group in `tables.txt` show its data without it.

## Files

`results/UNIT/`: `runs.tsv` (hold, input, stage, M cycles, M instructions, K mispredictions of each run), `groups/groups.tsv`, and `tables.txt`, which
`./fit.py results/UNIT` prints. `sqlite3k7` is `sqlite3.c` with seven copies. `results/sha256.txt` has the programs and inputs, `results/holds.txt` the ends of the
holds, with the two dropped RAD units of the first run. `holds.sh` is the second run's.
