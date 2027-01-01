# The kill experiment of parts 1 and 2: both pass

Run on 1 January 2027 on the 9700X, with `count/` as it stands at `278ce48010`, built with clang 23.1.4 against `buster` `9d4cb47a9`. Each number is the median of 11 fresh
processes on CPU 2, in one hold. The recordings were made anew and have the token counts of the design's.

| cycles a body token | `sqlite3.c` | `lnk.c` | `raddbg_main.c` |
| --- | ---: | ---: | ---: |
| chain: stream, leaves, rounds, calls, registers, split, kernels, press | 14.1 | 13.8 | 13.5 |
| **with the marks** | **16.0** (15.6 to 16.3) | **16.3** (16.1 to 16.6) | **15.8** (15.6 to 16.0) |
| what the design expected | 15.2 | | 16.2 |
| **kill number of part 1** | **20** | | |
| jumps by lists and local declarations together | **3.9** | 3.7 | 3.2 |
| kill number of part 2 | 5 | | |
| instructions, mispredictions a body token, with the marks | 47.2, 0.034 | 48.2, 0.048 | 48.7, 0.038 |
| the same micro-ops as today, in statements without an operator that leaves | 99.3% | 95.9% | 91.8% |

**What it changes in the budget.** Part 1 costs 0.4 M cycles more than planned on `sqlite3.c` and 0.6 M less on `raddbg_main.c`. Part 2 needs 3.9 cycles and the stream's share, where 3.5
were planned, so it saves about 0.6 M instead of 0.9 on `sqlite3.c`. The whole comes to about **41 M cycles on `sqlite3.c`** (47.2 today, 1.26 GB/s) and about **175 M on `raddbg_main.c`**
(187.8 today).

**What it doesn't show.** The passes ran alone, on recordings. Three things are still assumed or missing:

- **Operators that leave** for today's functions: 0.033 a body token on `sqlite3.c` and 0.091 on `raddbg_main.c`. They hold 1.2 and 9.3 M cycles of the planned budget, and nobody has
  measured them. They decide how much RAD gains.
- **Which names are types, and the types of casts** came from the recording.
- **The passes inside the compiler**, with the lexer and the encoder around them in the caches, and objects that are identical.

So the next experiment is the design's second one: let today's functions lower the operators that leave, from the same program, compare whole functions, and time that on `raddbg_main.c`.

`results-9700x/` has every run's two lines, one full output for each program, and all outputs in `raw.tar.xz`.

**Later:** the second experiment failed, see [RESULT-2.md](RESULT-2.md). It also found that these recordings had no types for casts, so fewer operators leave than the numbers above say; the times here stand.
