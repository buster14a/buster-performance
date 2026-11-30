# K2 role packets that exceed the first rounds

[Issue #3442](https://github.com/buster14a/buster/issues/3442) and
[draft PR #3797](https://github.com/buster14a/buster/pull/3797).
The baseline is `3bb011a9cd4d301ef862f07e300fdecdb4798e7f`.
The census found no unresolved K2 packets across the ordinary Lua, SQLite,
and musl compiler inputs. Repeated attributes, typedef casts and prefix
increments reached the previous scalar loop in 162, 102 and 42 packets.
Repeated unary minus, dereferences and parenthesized groups did not.

The experiments passed the native parser suite. Each row is the median
cycles per token from a locked `benchmark-parser --only vector-k2` run
on the indicated chained input.

| Input | Baseline | Wider rounds | Indexed typed copies | Prefix propagation |
| --- | ---: | ---: | ---: | ---: |
| Attributes | 27.812 | 18.860 | 19.714 | 18.887 |
| Casts | 32.204 | 23.135 | 25.281 | 23.278 |
| Increments | 30.378 | 46.336 | 51.319 | 6.834 |

The baseline differs slightly between pairs. The prefix propagation
series measured baselines of 28.478, 32.202 and 30.830, respectively.
That variant applies a carry across consecutive increments and decrements.
The deletion uses the same operation in the existing rounds and continues
to convergence. The native parser suite passed on the deletion. A per-width
sweep and tree comparisons are part of the ongoing qualification.

The first width sweep used 16 placements of each chain and tested every
chain length from one to 64. In total, 176 of 192 medians met parity.
All tested lengths from nine through 64 beat the baseline across the
three shapes. Short-width misses reached 1.75% for attributes, 2.06% for
casts and 6.99% for increments. The scoped removal remains in draft.

Revision `caeef1f243abd8ae16f200787c09d913b0f5fdc6` retains the original
histogram footprint and adds a direct fixture that forces extra rounds.
It checks mixed prefix and postfix operator roles across packet boundaries.
The native suite passed and rejected a mutation that inverted the role
saved for the rest of the run. The compact revision's repeated width
measurement adds a same-binary control.

The compact revision cleared 185 of 192 cases against the mean of the two
same-binary medians. The short misses were one attribute length, four cast
lengths and two increment lengths. Their worst median changes were
+0.164%, +0.242% and +4.593% respectively. The experiment that biases the
first-round loop's branch cleared 184 cases. It improved all attribute
cases, while the worst cast and increment changes were +2.121% and
+1.154%. Neither met the strict width gate.

All three chained inputs produced identical printed trees and diagnostics.
The compact revision also matched all 2,742 objects and both output
streams across the Lua, SQLite and musl compiles with default and all
Tier 1 passes.

The six interleaved whole-compiler comparisons reduced median user
cycles by 0.207% to 0.388%. Median wall time fell in five workloads.
Default SQLite wall time changed by +0.037%, within the same-binary
spread. The complete compiler results leave the short-width misses
as the outstanding performance gate.
