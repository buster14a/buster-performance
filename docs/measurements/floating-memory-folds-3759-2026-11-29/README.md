# Floating memory operands on the BURS selector (buster#2829, PR #3759)

Main `3c81242b` (base) against PR #3759's head `afd64b81` (head) on benchpress, the Ryzen 7 9700X, CPU 2, each run under the 9700X lock. `base.sha`, `head.sha` and `compilers.sha256` identify the trees and the Release compilers built from them. The kernel timings are still running; this revision records the programs.

## What the change does to the programs' code

`program-function-diff.txt` lists every function that differs, with instruction addresses, relocation addends and `int3` padding normalized away. `scripts/function-diff.py` produces it. `programs/objects.sha256` holds the object hashes.

- speedtest1 (the frozen sqlite3.c with speedtest1.c, one unit): 30 of 1,420 functions change at each target, from 16,159 to 16,113 instructions (16,163 to 16,117 at x86-64). Every changed function is shorter or the same length. `sqlite3VdbeExec` is unchanged.
- Lua 5.4.8: 6 functions change. In `lvm.o`, `luaV_execute` loses 3 instructions and `luaV_equalobj` 1. In `ltable.o`, `luaH_get`, `luaH_getstr` and `luaH_next` lose 1 each. In `lstrlib.o`, `str_unpack` is the same length (a frame load folded into `cvtss2sd`, with its `xorps`).
- The folds that change them are floating comparisons reading memory (`vucomisd (mem)`) and precision changes reading memory.

## speedtest1

speedtest1 is linked with clang behind 0, 16, 32 and 48 bytes of padding, the same way for both builds. Each of the 16 executables gave the verification hash `1248168 a7fa3957840af6d608d53fcdd57a125b35385b9d1e813739` (`programs/speedtest1-verification.txt`). `time-runs` then ran 8 interleaved runs of each executable after a warm-up.

| Target | Base user cycles | Head user cycles | Paired change, mean over placements [95% t] | Instructions |
| --- | ---: | ---: | ---: | ---: |
| znver5 | 716.39 M | 716.69 M | −0.02% [−0.78%, +0.74%] | −0.024% |
| x86-64 | 716.18 M | 717.26 M | +0.03% [−0.52%, +0.59%] | −0.024% |

## Lua

Lua's 33 objects are linked by clang in twelve recorded orders, the same for both builds: the Makefile's, then 11 shuffles chosen before any timing (`scripts/lua-orders.txt`, `scripts/lua-orders-more.txt`). Every executable's output for each of the five scripts matched clang -O0's. `time-runs` ran 12 interleaved runs of each executable after a warm-up (`programs/time12-*.txt`; the first four orders' 16-run pass is `programs/time-*.txt`). The table gives the mean over the twelve orders of the paired log ratio, with a 95% t interval over the orders (`scripts/summarize-programs.py`, `programs/summary.txt`).

| Script | znver5 | x86-64 |
| --- | ---: | ---: |
| arithmetic | +0.11% [−0.49%, +0.71%] | −0.61% [−1.41%, +0.20%] |
| calls | +0.94% [+0.21%, +1.67%] | +0.52% [−0.54%, +1.60%] |
| closures | −0.42% [−1.74%, +0.91%] | −0.80% [−2.17%, +0.60%] |
| strings | +1.09% [−0.08%, +2.27%] | +0.01% [−0.99%, +1.02%] |
| tables | −0.30% [−0.87%, +0.28%] | −0.63% [−1.35%, +0.10%] |

Retired instructions are within ±0.035% on every script. The changed float paths barely run in these scripts.

Only znver5's `calls` has an interval that excludes zero. Two follow-up experiments tested whether that is the code or its layout, by linking one object from the other build (`scripts/phase6.sh`, `scripts/phase7.sh`; `programs/time-mix*-calls-znver5.txt`). All four builds in each retire exactly 514.489 M instructions.

| calls.lua at znver5, against base over 12 orders | Paired change [95% t] | Lower in |
| --- | ---: | ---: |
| head | +1.13% [+0.18%, +2.09%] | 3/12 |
| head with base's `lvm.o` | +1.12% [−0.48%, +2.75%] | 4/12 |
| base with head's `lvm.o` | +0.56% [−0.43%, +1.56%] | 6/12 |
| head (second run) | +0.62% [−0.01%, +1.25%] | 4/12 |
| head with base's `ltable.o` | +4.30% [+3.51%, +5.10%] | 0/12 |
| base with head's `ltable.o` | +4.86% [+3.47%, +6.25%] | 0/12 |

The difference doesn't follow `lvm.o`. Combining one build's `ltable.o` with the other build's remaining objects costs `calls.lua` 4–5% at every order, with the same instructions and the same code in each object. This program's time moves several percent with the relative placement of its objects alone. The head's +0.6% to +1.1% on this one script is within that sensitivity, not a cost of the folded instructions.
