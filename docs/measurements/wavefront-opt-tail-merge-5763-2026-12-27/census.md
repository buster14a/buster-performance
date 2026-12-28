# Counting identical allocated tails

These counts answer two questions. The first is how much repeated work remains in [#5681](https://github.com/buster14a/buster/issues/5681)'s experiment. The second is how much reaches the encoder in an ordinary optimized build.

## Two views of the same inputs

The test front end writes version 5 WFIR for every function it builds (`dump`). I used both the old [census](https://github.com/buster14a/buster-performance/blob/59c3f46de23dbc87cc343736746559345f09fe6d/docs/measurements/wavefront-opt-5681-edge-tail-call-census-2026-12-21/scripts/census_5681.c) with the include paths and loader signature updated, and [an independent count](kit/census.h). They agree on the totals and named functions. `wf_opt_b2_test --verify` checked each dump.

For the second view (`count`), the same counter sees each function in `buster-opt -O2 --opt-strict --opt-verify -c` after successful allocation and emission. This captures the driver's inlining decisions, including the copies in the caller, while they are still visible. It leaves out definitions that need no standalone code. In particular, RAD goes from 3,455 functions in the dump to 1,484 emitted symbols. Every observed object matched its uninstrumented counterpart byte for byte. The two populations differ even where a function name occurs in both. Use the second view to explain object sizes.

| View | Unit | Functions | Allocated rows | Separate moves | Matches | Shared | Share | To return | To common successor |
|---|---|---:|---:|---:|---:|---:|---:|---:|---:|
| Dump | SQLite | 2,544 | 207,818 | 614 | 1,210 | 3,600 | 1.727% | 2,328 | 1,272 |
| Dump | lvm | 32 | 8,006 | 33 | 109 | 695 | 8.645% | 78 | 617 |
| Dump | raddbg | 3,455 | 637,684 | 1,046 | 4,447 | 17,183 | 2.690% | 2,864 | 14,319 |
| Driver | SQLite | 1,692 | 224,059 | 684 | 1,161 | 3,669 | 1.633% | 2,324 | 1,345 |
| Driver | lvm | 23 | 8,306 | 33 | 101 | 674 | 8.083% | 57 | 617 |
| Driver | raddbg | 1,484 | 596,168 | 1,654 | 1,636 | 5,573 | 0.932% | 744 | 4,829 |

Within each function, take reachable one-successor blocks ending in `JMP` and no-successor blocks ending in `RET`. Remove `NOP`, `PARAM_IN` and `MOV_UNDEF` from the compared body. For jumps, drop the jump, append its separate edge moves except undefined moves and group by successor. For returns, include the return and group together. Sort each group backwards by the **entire 16-byte allocated row**. Sum the common suffix lengths of adjacent entries, counting only lengths of at least two. For example, 25 identical sequences of eight contribute 192 ops. This counts repeated suffixes once per additional copy. It says nothing about whether an actual jump into a copy would save bytes or preserve placement.

The denominator follows #5681's count of allocated rows (excluding parameters and undefined moves) plus separate moves. The B2 summary's `edge` includes moves already flagged in the row stream. Adding all 3,000 / 148 / 6,687 reported for the dumps would count those twice. Discard the legacy program’s byte estimates when comparing sizes.

| Shared row kind | SQLite dump | lvm dump | RAD dump | SQLite driver | lvm driver | RAD driver |
|---|---:|---:|---:|---:|---:|---:|
| Edge move flag | 14 | 76 | 50 | 22 | 76 | 37 |
| Spill store or reload | 66 | 2 | 84 | 111 | 1 | 160 |
| Materialized constant or address | 929 | 85 | 3,354 | 984 | 85 | 431 |

These classifications overlap. For example, an edge can include a reload.

## What changed since the issue

I reran the old SQLite and Lua census at `bff2643` and on the two sides of [#6103](https://github.com/buster14a/buster/pull/6103), which changed how B1 carries names across blocks. The parent comparison isolates that merge. Other changes between these snapshots also moved the totals. I have no comparable old RAD dump here. The old compiler refused `_Complex` in this host's system headers.

| Functions in the dump | `bff2643` | `768a7d2e6` | `626b6db2c` | `488a56cc0` | Driver at `efa06771c` |
|---|---:|---:|---:|---:|---:|
| SQLite | 6,855 | 6,335 | 3,255 | 3,600 | 3,669 |
| `sqlite3VdbeExec` | 2,476 | 2,470 | 69 | 58 | 86 |
| `yy_reduce` | 614 | 379 | 394 | 406 | 387 |
| lvm | 1,243 | 800 | 695 | 695 | 674 |
| `luaV_execute` | 1,133 | 708 | 610 | 604 | 604 |
| `rd_frame` | — | — | — | 404 | 574 |

For `sqlite3VdbeExec`, #6103 alone took shared rows marked as edge moves from 2,417 to 4, and spills or reloads from 2,062 to 14. The old estimate of a large saving in the interpreter mostly counted work the compiler has since removed. None of the candidates changes its 46,049-byte function size.

## Dispatch and layout

All three trials leave any function with an address-taken label, indirect branch or indirect targets alone. The broader rules also exclude jumps into a block ending in a switch table or an indirect branch. This matters even if two predecessor blocks currently end with **direct** jumps. Combining their fetches into a common path would force any future dispatch duplication to undo the merge.

In both views `luaV_execute` has 78 direct ways into one computed-goto dispatch block. All 78 have the same eight fetch opcodes. Compare [their complete allocated rows](census/fetch-count.tsv) and the [dump](census/fetch-dump.tsv). Register choices split them into groups of 52, 25 and 1. For example, the last edge move into register 15 reads register 2 in the first group and register 0 in the others. The preceding load uses different address registers in the two smaller groups. The repeats account for `(51 + 24) × 8 = 600` of the 604 repeated rows in the function. The source's threaded dispatch currently lowers to **one** indirect jump. [The object check](kit/dispatch.c) compares the whole 23,501-byte body, the six local direct calls by destination symbol, 252 relocations and 83 label offsets. Only the displacements of the six verified calls are normalized. The normalized bytes and metadata agree for all four objects. The start in `lvm.o` moves from 7,616 to 7,552 / 7,376 / 7,360, so placement can still affect Lua.

The issue's assumption about jumps does not hold after layout. Of 22,369 SQLite one-way jumps, 14,124 fall through. Lua has 432 of 756 and RAD 34,424 of 51,260. A tail that used to jump may need **two** jumps after sharing if its new owner also jumps. A return has no jump to spend. A block entered by fallthrough cannot disappear just because its predecessors' branch targets have been redirected.

[The bounds calculation](kit/bounds.h) sorts again after protecting dispatch and grouping by loop depth and K-RA call hazard. Removing pairs from the first sort would miss entries newly adjacent in a heat class. Equal depth and hazard mean equal static weight. They cannot establish equal runtime frequencies. The last three columns count **blocks**, each eligible for whole-return aliasing with an unlimited table. They keep entry blocks, return labels with incoming edge work, page-end guards, blocks in cycles and all potential fall-ins in place.

| Driver | Shared rows after dispatch exclusions | Same heat, jumps | Same heat, returns | Prior owner, 2–4 rows | Either order, 2–4 | Either order, any length ≥2 |
|---|---:|---:|---:|---:|---:|---:|
| SQLite | 3,669 | 1,305 | 2,212 | 398 | 416 | 419 |
| lvm | 70 | 13 | 55 | 4 | 5 | 9 |
| raddbg | 5,539 | 4,659 | 736 | 64 | 65 | 72 |

A label that must stay can serve as the owner. If none must stay, at least one must still supply the code. A single forward pass also keeps the first copy even if a later copy must stay. The 16-slot trial gets 384 / 4 / 60 of 398 / 4 / 64 forward matches. Even unlimited lookups in both directions and longer comparisons would only raise these counts to 419 / 9 / 72.

## File formats

The [census](census/) files are tab-separated. Each row begins with a tag and function name. `4294967295` as a target denotes a return.

* `fn` gives reachable blocks, allocated rows, separate edge moves, stubs, jumps, outgoing fallthroughs, returns, address-taken blocks, indirect jumps, ways into indirect dispatch, protected function, matching adjacent pairs, shared rows, shared return rows, edge moves, spills/reloads, constants/addresses, equal-depth rows, equal-heat rows, whole-block rows, rows before dispatch, switch cases and callee-saved registers. The equal-depth and equal-heat columns here describe the original adjacency only.
* `pair` gives two block indices, destination, return flag, the two depths, the two call hazards, the two outgoing fallthroughs, the two possible incoming fallthroughs, protected function, dispatch destination, the sequence lengths, common length and shared opcodes.
* `limit` gives the rows outside the dispatch exclusions, the re-sorted jump and return counts at equal heat, then pairs of block and row counts for the three whole-return columns.
* `merge` in [bytes](bytes/) gives source and owner blocks, destination, shared length, both sequence lengths, both ranks, depth, label alias and extra hop. Rank 3 falls into the destination, 2 has a possible fall-in and 1 is entered by a branch. The short trial leaves the owner rank at zero.
