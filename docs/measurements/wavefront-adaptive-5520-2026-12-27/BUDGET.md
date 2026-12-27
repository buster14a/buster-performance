# The separate SQLite budget

On [the original driver revision](https://github.com/buster14a/buster/commit/e03e5b4b8ae2d7c0ab72d426a5515a7af3f5996f)
the stock optimizer took **197.42 million cycles**, 54.48 million below
#5520's fixed 251.9 million at `2f5b6515f`. These numbers use the
9,507,037-byte amalgamation, host headers, x86-64, CPU 2 and a standalone
object. Each row is a mean over 15 fresh processes under perf on the
9700X. All counters ran 100% of the time. The [verification log](data/budget.log)
records the speedtest1 verification hash and object SHA-256 for each.
See [commands](REPRODUCE.md#separate-sqlite-budget).

| Arm | M user cycles | M kernel cycles | M total | User instructions/token | User branch misses/token | User IPC |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| [Stock -O2](data/main.budget) | 187.53 | 9.89 | 197.42 | 572.45 | 3.749 | 2.10 |
| [Control](data/p0.budget) | 188.89 | 9.81 | 198.71 | 573.34 | 3.753 | 2.09 |
| [p1](data/p1.budget) | 142.06 | 8.79 | 150.85 | 435.77 | 2.868 | 2.11 |
| [p2](data/p2.budget) | 162.67 | 9.19 | 171.86 | 487.37 | 3.266 | 2.07 |
| [p3](data/p3.budget) | 176.91 | 9.93 | 186.84 | 527.02 | 3.557 | 2.05 |
| [p4](data/p4.budget) | 184.42 | 9.80 | 194.22 | 552.86 | 3.683 | 2.07 |
| [p5](data/p5.budget) | 186.51 | 9.68 | 196.19 | 566.45 | 3.695 | 2.09 |

Totals use unrounded counts. For normalization I used the [previous census
of this input and host headers](../wavefront-opt-whole-6092-2026-12-27/budget/census)
of 689,270 expanded tokens, 542,731 in bodies. The current stock run used
394.57 M user instructions. Eight instructions per cycle at that count
would require 71.56 cycles/token. At 25.6–35 cycles per miss, the 2.584 M
user branch misses represent 96–131 cycles/token in isolation. Kernel work
added 14.36 cycles/token. The first two estimates overlap. The earlier
[cache measurements](../wavefront-opt-whole-6092-2026-12-27/BUDGET.md)
cover the 32 KiB L1I, op cache and L2 data events on a different revision.
This run did not remeasure them or establish a hardware floor.

The capture decision plus compiler layout change cost 0.89 user
instructions/token in the control. Its object matched stock exactly.
That 1.29 M total cycle difference at one compiler placement is on
the scale of p5's 1.23 M apparent saving versus stock. The larger
reductions mostly track fewer retired instructions at similar IPC.
The savings on the compiler side have to be weighed against the
[program results](README.md). These separate sequential runs cannot
establish small deltas, and do not replace the eight-placement compiler
gate. The scoreboard's object timer uses a different target and headers.
