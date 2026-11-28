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

## Reusing spelling buffers across numeric conversions

The first version writes byte, word and dword results directly to the destination. Its first process run met all 287 sizes. Across three independent processes the median ratio exceeded one at `charbad-131` by 0.020%. The follow-up gives each lane eight bytes for spelling transformations and obtains larger buffers from the existing scratch arena. Every lane retains its spelling until the batch has finished validating.

Both versions matched the original compiler's objects and both output streams across 539 generated sources in each of three runs. The initialized global values also matched Clang. The instrumented batch verified its success flag, destination bytes and canaries and its exact scratch mark on every paired invocation. The production builds passed all 838,461 checker checks on the locked 9700X.

| Family | Direct stores at parity | Per-lane buffers at parity | Buffers median cycle ratio | Buffers slowest cycle ratio |
| --- | ---: | ---: | ---: | ---: |
| char | 41/41 | 41/41 | 0.187 | 0.196 |
| charbad | 40/41 | 41/41 | 0.348 | 0.822 |
| long | 41/41 | 41/41 | 0.772 | 0.789 |
| ordinary | 41/41 | 41/41 | 0.745 | 0.754 |
| short | 41/41 | 41/41 | 0.163 | 0.171 |
| uchar | 41/41 | 41/41 | 0.290 | 0.301 |
| unsignedbad | 41/41 | 41/41 | 0.624 | 0.648 |

A per-size ratio uses the median of three independent compiler runs. Each run sums five-pair median core-cycle measurements over the batches in one source file. Every measurement repeats the individual batch 31 times on both implementations. The individual process results were as follows.

| Variant | Run | Comparisons at parity | Maximum cycle ratio |
| --- | ---: | ---: | ---: |
| Direct stores | 1 | 287/287 | 0.993 |
| Direct stores | 2 | 285/287 | 1.011 |
| Direct stores | 3 | 286/287 | 1.000 |
| Per-lane buffers | 1 | 287/287 | 0.876 |
| Per-lane buffers | 2 | 287/287 | 0.856 |
| Per-lane buffers | 3 | 287/287 | 0.830 |

[All three rounds of per-size counters, conversion checks, executable sources and Clang comparisons](signed-table-packed-and-stack-spellings.tar.xz)

## Complete compiler processes with per-lane spelling buffers

Each version reproduced 2,742 debug objects and both compiler streams at the two optimization tiers. The complete PR build passed 838,461 checker assertions with Clang 23.1.4 and its resource headers. Its regression fixture also exercises independent line-spliced spellings in the same batch and an integer spelling larger than the local buffer. These changes in user cycles use five paired rounds of three compiler processes.

### Direct narrowing stores

| Tier | Lua | SQLite | musl |
| --- | ---: | ---: | ---: |
| tier0 | -0.004% | -0.497% | -0.129% |
| tier1 | +0.080% | -0.084% | +0.030% |

### Direct stores and per-lane spelling buffers

| Tier | Lua | SQLite | musl |
| --- | ---: | ---: | ---: |
| tier0 | +0.099% | -0.093% | -0.229% |
| tier1 | +0.026% | -0.020% | -0.103% |

[Counter samples, output comparisons, tests and measurement scripts](ordinary-compiles-with-spelling-buffers.tar.xz)
