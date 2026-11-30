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
