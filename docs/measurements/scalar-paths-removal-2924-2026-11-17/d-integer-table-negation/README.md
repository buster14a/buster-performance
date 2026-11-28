# Negated integer literals in initializer tables

The old batch reader decoded up to sixteen small magnitudes together, then sent each negated value through ordinary integer-literal parsing and unary negation. On the production Tier 1 debug build the instrumented reader encountered the following number of eligible negated literals.

| Corpus | Integer table lanes | Eligible negated lanes |
| --- | ---: | ---: |
| fixture | 23,556 | 13,987 |
| lua | 513 | 0 |
| sqlite | 9,790 | 439 |
| musl | 31,188 | 1 |

The candidate reads the sign with the spelling and applies signed negation, range checks and sign extension in vectors. Other spellings retain the original literal reader. The comparison executes both batch functions with the same checker state, checks the result, all written bytes, surrounding canaries, and scratch marks, and requires rejected batches to leave the destination intact. Each cell sums the median of five paired core-cycle samples for each batch in the full input, after warmup, with 31 calls per side. The 41 sizes for each family include every tail from 128 to 159, and neighbors of 256, 512 and 1,024.

| Input family | No slower than the old batch | Median ratio | Maximum ratio |
| --- | ---: | ---: | ---: |
| char | 41/41 | 0.225 | 0.238 |
| charbad | 40/41 | 0.421 | 1.015 |
| long | 41/41 | 0.789 | 0.858 |
| ordinary | 41/41 | 0.902 | 0.926 |
| short | 41/41 | 0.201 | 0.216 |
| uchar | 41/41 | 0.354 | 0.368 |
| unsignedbad | 41/41 | 0.735 | 0.766 |

Of the 287 populated Tier 1 debug comparisons, 286 won. The signed-char out-of-range input with 131 elements used 1.5% more cycles. Across 539 input files in each of two compilation modes, the original and candidate objects and both compiler streams matched. All 1,078 initialized globals also matched Clang byte for byte, including zero-filled objects. The complete checker passed 838,461 checks.

All 2,742 ordinary debug objects and both compiler streams matched. Five paired rounds of three complete compiles measured these changes in user cycles.

| Tier | Lua | SQLite | musl |
| --- | ---: | ---: | ---: |
| tier0 | +0.181% | -0.208% | +0.261% |
| tier1 | -0.117% | -0.147% | -0.008% |

[Raw native counters, source census, compiler manifests, test inputs and implementations](signed-table-values.tar.xz)
