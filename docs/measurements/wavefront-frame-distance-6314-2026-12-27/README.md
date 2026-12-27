# Which RAD frame references could use a short displacement?

> **Recovered from a transcript.** The numbers are as the original session reported them and weren't measured again. The tables under `data/`, marked †, are lost, and so are parts of the kit. [What is missing, and the results of two lost passages](RECOVERY.md).

[Compiler issue #6314](https://github.com/buster14a/buster/issues/6314) · [reproduction](REPRODUCE.md) · all source revisions (`data/revisions.tsv`)† · objects and sections (`data/artifacts.sha256`)†

**First candidate for a test after Mod 2** — rank whole static locals by the number of live IR uses per eight bytes. Stop after the prefix that can be cheap to reach. On the [last main before the move](https://github.com/buster14a/buster/commit/26024aa7ff434c8013c06b9e750b89f694c0c2c9), the model saves **16,524 bytes in radbin and 42,645 in radlink** in displacement fields. There is little reason to rewrite spill slots first.

These are projections at fixed instruction selection. The observations below concern relocatable objects and local, single-threaded Callgrind runs. No measured time, cycle saving or change in the [#6092 scoreboard](https://github.com/buster14a/buster/issues/6092) follows from them. The program and compile-time comparisons on the Ryzen 7 9700X belong to a separate post-move qualification.

## Cost to the compiler

Start with the [cold single-core counters](https://github.com/buster14a/buster-performance/blob/79fe69651681305810c01b9e8002a1d3f7a90e37/docs/measurements/wavefront-packed-operands-2026-12-26/README.md) at `c107157f8` on SQLite. The **measured reference** for 689,270 expanded tokens is **67.081 user cycles/token** at 153.575 instructions/token, 2.289 IPC and 0.939 branch misses/token. The retirement-width floor for that instruction count is 153.575 / 8 = 19.20 cycles/token. A miss cost of 25.6–35 gives 24.04–32.86 cycles/token before overlap. The second counter group saw 5.599 L1I tag misses, 9.366 Op Cache misses and 0.239 L2 data read events/token. L1I holds 32 KiB. Cold kernel work added 4.737 cycles/token with the stated exit caveat. The rows overlap and don't sum. This is the unoptimized path, which must keep identical code. It gives no cycle credit to an optimizer change.

The proposed extra work belongs solely to **K-Match at -O2**. The trace (`data/work.tsv`)† gives a budget for a separate scan of live-alloca masks using 64 rows per word, followed by up to 16 maximum reductions of the compact keys. The scan is conditional on a static extent above 80 bytes. A reduction reads one vector per 16 keys and may find no winner. These are counts from the model.

| Unit | Functions over 80 B | Mask words, full scan | With ≥2 rows | Keys | Winners | 64 B key reads |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| radbin | 87 | 2,291 | 86 | 1,905 | 582 | 1,428 |
| radlink | 294 | 5,432 | 285 | 3,815 | 1,757 | 2,770 |
| SQLite | 113 | 1,496 | 78 | 272 | 220 | 247 |
| Lua VM | 0 | 0 | 0 | 0 | 0 | 0 |

For example, the SQLite reductions alone require at least 247 vector reads and comparisons at full width. Even a single fused instruction per vector costs at least 247 / (8 × 689,270) = 0.000045 cycles/token at peak retirement. This lower bound omits mask discovery, scoring, horizontal reductions, branch misses and serial alignment. Counts are small compared with rescanning all 229,132 physical and edge operations for SQLite. Keep scratch bounded, keep the helper out of the hot function, check its footprint and use the full compile gate. No assumed L1 or op-cache hit rate, no allocation per function on the heap and no planned change in kernel work.

## What was counted

These are decoded sites (`data/static.tsv`)†. One site is one instruction with an explicit negative RBP-based address. It includes LEAs and restores. The `lea` column is a subset. Nonnegative RBP, RSP and implicit stack traffic are outside this definition. The decoder masks inline jump tables, checks prologue pushes and checks ModR/M and signed displacement bytes against the original object. No negative RBP site is indexed or EVEX in these four objects. Thus `-128` fits, `-129` does not, and each form change is three bytes. This rule does not generalize to EVEX compressed displacements.

| 26024aa7f | .text B | Sites | disp32 | Share | LEAs | Restores | 13-cell proxy B | Aligned whole-object bound B | 256-row model without minimum B |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| radbin | 610,169 | 44,333 | 30,625 | 69.1% | 3,290 | 904 | 28,842 | 18,735 | 16,524 |
| radlink (`lnk.c`) | 1,313,536 | 99,347 | 66,952 | 67.4% | 6,685 | 3,610 | 85,128 | 48,909 | 42,645 |
| SQLite | 905,973 | 42,113 | 18,011 | 42.8% | 2,263 | 11,358 | 37,914 | 20,238 | 1,437 |
| Lua VM | 31,846 | 1,153 | 534 | 46.3% | 41 | 156 | 624 | 36 | 0 |

The last two columns preserve indirect-branch, dynamic-alloca, returns-twice and unclassified functions. In particular they leave the main Lua dispatch function alone. The aligned bound (`data/aligned.tsv`)† also includes synthetic objects and spill colors. The candidate only moves static locals.

### Executions on three inputs

We joined self instruction counts by PC to the object after checking every function symbol, length and link delta. Full totals (`data/executed.tsv`)† include the process count separately. radbin (`data/radbin-counts.tsv`)† and radlink (`data/lnk-counts.tsv`)† give per-function counts. All native and counted runs wrote identical products (`data/products.sha256`)† for each input.

| Input | Object instruction executions | Negative RBP | disp32 | Of those, LEAs | Distinct disp32 sites reached | Net executions changing to short in the model |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| radbin on a debug SQLite shell | 2,933,940,540 | 942,707,385 | 454,614,535 | 48,733,917 | 11,339 | 71,136,298 |
| radlink on 241 COFF objects | 5,909,999,577 | 1,579,365,967 | 719,272,646 | 49,636,313 | 20,234 | 156,859,419 |
| radbin on a debug radbin (`self`) | 798,683,987 | 254,858,961 | 122,839,112 | 13,175,909 | 11,800 | 18,947,813 |

A shorter address still executes the operation. For the SQLite input, 100,497,316 long executions would become short and 29,361,018 would go the other way. On the linker those numbers are 180,981,324 and 24,121,905. Multiplying the difference by three describes the change in encoded lengths weighted by executions. It measures neither bytes fetched nor cache misses. Front-end pressure, branch placement and changes to store addresses can change cycles in either direction. Report cycles only from paired runs with placement controls and identical work.

## Accounting for the earlier estimates

### #6314

The issue names main with #6267 and gives no object hashes. `17dd6b56f` gets SQLite and Lua right but gives 603,651 and 1,338,233 bytes for RAD. A [reconstruction](kit/replay.patch) from `b558749d2` keeps reuse of frame rows, removes the three initializer-fill changes and disables ordinary inlining while retaining the optimized header paths. Its tree is `6d7aec42259c56bb1006826f2b553312d3fd3bb3`. All sixteen published inputs to the arithmetic match. Original artifact identity remains unknown.

| GNU disassembly replay (`data/legacy.tsv`)† | .text B | Sites | Deep | Remaining with top 13 | Reported saving B | Aligned whole-object bound on decoded replay B |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| radbin | 603,443 | 34,693 | 25,904 | 16,793 | 27,333 | 7,539 |
| radlink | 1,326,057 | 80,290 | 54,466 | 26,634 | 83,496 | 32,232 |
| SQLite | 877,234 | 41,238 | 16,157 | 4,990 | 33,501 | 16,374 |
| Lua VM | 34,616 | 1,504 | 894 | 485 | 1,227 | 0 |

Group a reference at depth `d` into `(d-1)/8` with integer division. For each function, subtract the thirteen busiest groups from all sites and call the remainder misses. The old saving is three times the reduction in misses. Using exact offsets or `d/8` fails to reproduce the table. GNU linear disassembly also counts inline data. Masking the tables removes 1, 2, 4 and 0 sites respectively. The substantive difference comes from treating pieces of large objects as independent, ignoring padding and assuming the same savings area everywhere. Even exactly three pushes leave **12** usable eight-byte cells after rounding the 24 bytes up to 32. Five leave ten. The historical inlined percentages have no pinned rule. Six limit settings (`data/sensitivity.tsv`)† on the reconstruction do not reproduce all four at once. Use the actual inlined builds below.

### #6292, #6548 and #6525

Each pair uses the same flags and input within the pair. Numbers are **radbin / radlink**. The last column is a model on each row, never an additive credit across branches.

| Revision or equivalent RAD objects | .text B | Negative sites | disp32 | Executed disp32, millions | Local model B |
| --- | ---: | ---: | ---: | ---: | ---: |
| #6485 parent `8f5394519` | 633401 / 1378893 | 39651 / 87962 | 28213 / 59160 | 433.46 / 743.87 | 14631 / 38037 |
| #6485 merge `f85c1a247`, also `74ad17758` and #6292 base `05bdbfe16` | 629305 / 1373923 | 39177 / 87888 | 27605 / 58826 | 421.71 / 680.58 | 14766 / 38097 |
| #6292 head `a96b69af5`, also #6536 parent `2c5c38f70` | 614217 / 1324567 | 44342 / 99320 | 30625 / 66776 | 454.61 / 718.30 | 16524 / 42426 |
| #6548 reconstruction without steps 4 and 2, tree `1881bf1b3` | 618457 / 1329729 | 44822 / 99414 | 31236 / 67134 | 466.37 / 781.57 | 16353 / 42327 |
| #6536 merge `045c85cb7`, also `26024aa7f` for RAD | 610169 / 1313536 | 44333 / 99347 | 30625 / 66952 | 454.61 / 719.27 | 16524 / 42645 |
| #6525 published base `7b7c81d0a` | 640377 / 1390091 | 39613 / 87945 | 28153 / 59115 | 433.46 / 742.52 | 14475 / 37974 |
| #6525 published source counterpart `221ff40df` | 617641 / 1340261 | 34733 / 77358 | 27058 / 55723 | 435.11 / 735.18 | 9276 / 22788 |
| #6525 active head `77a32f95a` against its main parent `74ad17758` | 607161 / 1323912 | 34478 / 77126 | 26642 / 55154 | 423.36 / 669.43 | 9411 / 22881 |

- **[#6292 via #6531](https://github.com/buster14a/buster/pull/6531)** folds address formation into member, copy and fill operations. Direct references increase while instructions and text fall. Its [own kit](https://github.com/buster14a/buster-performance/tree/5eaee2e3fc2924bfa7e02a6a1b8a3817cbf8b852/docs/measurements/wavefront-frame-places-6292-2026-12-26/revised) uses different flags, counts all RBP LEAs including positive addresses and uses GNU disassembly. Rebuilding that pair (`data/6292.tsv`)† gives 6,644 → 3,269 and 21,067 → 6,757 such LEAs, with text 627,049 → 611,961 and 1,375,043 → 1,325,639 bytes. All six count columns agree for both units on both sides.
- **[#6548](https://github.com/buster14a/buster/pull/6548)** documents the register changes. Step 1 (#6448) was on both sides. Its own merge and parent emit identical objects on all four units here. With step 4, more values have slots, including values kept in registers between calls. Long spill executions fall from 52.85M to 41.10M and 242.68M to 175.89M on the #6485 pair. Step 2 and its small-file change (#6536) cut text again with little change to long counts. The [closing comparison](https://github.com/buster14a/buster-performance/tree/8de00561c3227393256b72423293d5a3c51906aa/docs/measurements/wavefront-registers-closing-5620-2026-12-27) used a private revert tree `864336efa71…`. Our specified test-list conflict resolution gives a different tree. Use the exact first-parent controls for attribution. The reported seeded −1.5% and −0.3% user cycles are for those register changes. Steps 3 and 5 were dropped.
- **[#6525](https://github.com/buster14a/buster/pull/6525)** is a separate active branch, before #6292. The [published](https://github.com/buster14a/buster-performance/tree/32f0ebc93d3c5dbadc5863983fa97880c5847365/docs/measurements/wavefront-6315-aggregate-promotion-2026-12-26) `frame_mem` changes of 34,663 → 31,918 and 55,585 → 47,956 are counts in IR. The author identifies `221ff40df` as tree-equivalent to the unavailable measured `a832d435b`. Its two text sizes reproduce. On the active pair local disp32 sites drop from 21,881 → 19,545 and 42,063 → 35,127 while spill disp32 sites rise from 4,159 → 4,388 and 11,429 → 12,938. The model's room shrinks by 36% and 40%. A later landing or rebase requires a fresh measurement. No promotion change, review clearance, compile-gate exception or timing transfers here.

## What can move?

The inventory (`data/inventory.tsv`)† checks every observed object, physical slot and interval against the stack order, actual push prefix and frame sizes. The regions (`data/regions.tsv`)† classify addresses geometrically, preserving their offsets inside one region. No negative site fell outside this partition or in rounded tail padding in the two held RAD objects. Geometry alone cannot identify the originating IR pointer. A compiler must move an allocation **before** folding addresses or carry its identity to every rewrite.

| Held pair | radbin objects | radlink objects | radbin disp32 | radlink disp32 |
| --- | ---: | ---: | ---: | ---: |
| Static locals | 2,184 | 4,737 | 24,915 | 50,221 |
| Synthetic temporaries | 375 | 1,167 | 910 | 2,843 |
| Physical spill slots | 522 | 1,468 | 4,157 | 11,397 |
| B2 reserved | fixed | fixed | 4 | 2 |
| Emitter | fixed | fixed | 639 | 2,489 |

1,173 / 2,950 intervals occupy the 522 / 1,468 slots. Of these intervals 464 / 1,203 have a register too. 151 / 439 slots have multiple occupants. A color can move only with **all** its uses and occupants, including edge transfers and calls. 506 / 1,431 colors have only occupants and observed accesses at most eight bytes wide and no LEA. That filter alone cannot authorize shrinking the 16-byte slot contract.

### Bounds with hindsight

For each eligible function take `C = (128 - align16(8 × pushes)) / 8` cells. The [cell relaxation](kit/bounds.c) takes the C most valuable cells of the movable items, with separate optima for static sites and executions. The tighter relaxation keeps each item whole, rounded up to eight, preserves interior offsets, relaxes 16-byte alignment to eight and admits one item straddling the boundary. Dynamic programming maximizes references within capacity with either no crossing or one crossing. A crossing contributes the references in its shallowest k cells, paying k cells. Any real layout of unchanged items has at most one crossing. The unconstrained tail need not fit in the original frame. Subtract the near references already present. [Every eligible frame with 1–8 items was checked by enumerating permutations](kit/examine.c).

| Scope | Cell bound B, radbin / radlink | Whole bound B | Independent whole bound on net short executions |
| --- | ---: | ---: | ---: |
| Locals alone | 20,793 / 59,598 | 17,145 / 44,457 | 130,884,897 / 232,698,074 |
| Colors behind existing objects | 399 / 630 | 51 / 114 | 71,375 / 2,773,027 |
| Locals, temporaries and colors mixed | 24,672 / 69,573 | 18,735 / 48,912 | 133,606,858 / 311,948,567 |

These bounds assume fixed references, sizes, saves, scratch and addressing mode. No claim covers field splitting, shrinking slots, removing operations, a changed prologue or a different allocation. Padding and branch relaxation also affect actual text.

## Ranked designs

All simulations (`data/plans.tsv`)† account for displaced short sites, re-align every object, reject growth and keep the original frame end. They use no run-specific weights except where marked as hindsight.

| Strategy | Net field B, radbin / radlink | Net short executions on primary inputs, millions |
| --- | ---: | ---: |
| Stable small-first, ≤16 B | 1,320 / 9,723 | −44.57 / −1.01 |
| IR uses only | 6,912 / 20,910 | 78.08 / 127.05 |
| IR uses per cell, unbounded sort | 16,629 / 42,534 | 71.63 / 156.86 |
| First 64 locals | 10,224 / 39,255 | 56.61 / 136.72 |
| First 128 locals | 14,625 / 41,682 | 60.02 / 149.24 |
| **First 256 locals** | **16,524 / 42,645** | **71.14 / 156.86** |
| Same with four-budget guard | 16,521 / 42,621 | 71.14 / 157.41 |
| Six density thresholds | 16,023 / 40,086 | 85.65 / 154.80 |
| Rank locals by final sites per cell | 16,917 / 42,507 | 77.57 / 159.46 |
| Rank locals by executions per cell, hindsight | 6,318 / 18,552 | 130.08 / 230.96 |
| Reorder colors behind locals | 51 / 114 | 0.003 / 0.60 |
| Compact eligible colors in place | 351 / 576 | 0.010 / 2.45 |
| Best prefix of colors before all objects by site count | 1,587 / 5,835 | −6.25 / 75.42 |
| Final sites per cell, mixed order | 9,522 / 18,663 | 80.60 / 113.35 |

1. **Bounded IR density.** Consider at most 256 live static rows. Use `min(uses,65535) × floor(256 / ceil(size/8))` for 1–16 cells, zero beyond, and break ties in original order. Pull positive winners forward until the prefix reaches or crosses 128 bytes or scores run out. At most 16 winners. Append the other rows in order. Preserve the prefix boundary, any resulting gap, and the original frame extent. With the actual bias this gets 96% of the local-only static bound on both tools. No function in this pair exceeds 256 rows in the ranked window. The radbin (`data/radbin-gains.tsv`)† and radlink (`data/lnk-gains.tsv`)† breakdowns show losses as well as wins. `MemFind_avx2` accounts for 45.52M and 56.83M of the net executions. `u64_array_sort` loses 2.75M in the linker.
2. **Guard or simplify** if the first candidate misses a gate. The guard checks the signed change in uses in reach summed over 80, 96, 112 and 128 bytes, requiring a positive total. The coarse score counts passed thresholds of 1, 2, 4, 8, 16 and 32 uses per cell. It treats more rows as ties. Neither rule sees actual execution frequencies.
3. **Post-allocation ranking** needs provenance across selection, copies, register transfers and late emission. The improvement on radbin by final site counts is just 393 projected bytes over the bounded rule and radlink loses 138. Hindsight weights improve dynamic reach but sacrifice static size. No deployment profile is assumed.
4. **Spills last for RAD.** Ordering, compacting and moving a color prefix all require a different proof. The mixed greedy ordering also rejects 12 / 67 growing frames. SQLite has a different balance, with 15,301 long color sites. Evaluate such a change separately.

The test after the move must compare exact main and the candidate, repeat object verification, establish what the assembler actually wrote, check generated program outputs and run the entire speed and generated-code gates. Keep failed cells in the record. A code-size improvement does not excuse a regression.

### Would it pay to count users in loops?

**Retain uniform weights for the first trial.** Six policies (`data/loops.tsv`)† use the same six-row cutoff and bounded placement. The checker independently counted operands, live home writes and phi inputs at their predecessors. Its histograms sum to the original use count for every live static local in all twelve objects. Counting each user inside any loop twice is promising on this main. A more aggressive weight of `10^min(depth,4)` gives up both bytes and short executions.

| Uses in loops | Net field B on held main, radbin / radlink | Net short executions on primary inputs | Second radbin input |
| --- | ---: | ---: | ---: |
| Count once | 16,131 / 41,400 | 71.13M / 154.70M | 18.95M |
| Count twice | 16,053 / 41,211 | 89.78M / 159.04M | 23.62M |
| Weight by one plus depth, capped at five | 15,714 / 41,247 | 90.95M / 158.02M | 24.06M |
| Power of ten | 6,630 / 28,995 | 59.03M / 144.39M | 17.24M |

The per-function comparison (`data/loop-functions.tsv`)† shows how sensitive this is. `dw2_read_tag` alone accounts for 18,640,285 of the 18,640,507 additional short executions from counting twice on radbin. On the base of #6525 the same change costs it 20,111,466 short executions. On #6525's head the difference over all of radbin is only 130 in favor. The two sides of #6525 predate #6292. A separate exact recount would have to find the loop depth at the point of use, over candidate functions with 134,997 / 295,919 IR rows on the held pair. Do not spend that cost on a result this dependent on one function and revision.
