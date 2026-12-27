# How to check the B2 comparison

[Decision and ranking](README.md) · [new experiment procedure](RUN.md)

All measured events in this record came from prior 9700X runs. The new work consists of reading the raw logs, joining checksums across records, redoing the reductions, checking source correspondence and deriving sensitivity and footprint estimates. The archived IR itself was excluded from the release. A hash comparison here checks the archived receipts. Use [the runbook](RUN.md) for a fresh byte comparison.

## Input ledger

| Study | Files used | Boundary |
|---|---|---|
| [#6482 integrated qualification](https://github.com/buster14a/buster-performance/tree/dae06159d0776217f6430ccf6d66a4c813de2c78/docs/measurements/wavefront-opt-5692-two-pass-2026-12-26/integrated) | `kernel/head-perf.txt`, `head-results.txt`, `head-verify.txt` and `sweep/raw/*.raw` | `d4857bbeb` → `11112b980`, repeated SSA fixpoint → certified two passes |
| [#5520 release](https://github.com/buster14a/buster-performance/tree/645bc9de619d04e06a13c9684cd747c4760b471a/docs/measurements/wavefront-opt-5520-handoff-2026-12-26/compiler/b2) | `live-689.log`, first comparison of `live-w7z12.log`, `match-456.log`, seven `.stats` files, `wc-*.tsv` and `wc8-*.tsv` | [`7b7c81d0a`](https://github.com/buster14a/buster/commit/7b7c81d0a91fcd162c4428dadeed119c34592afe) with one patch at a time |
| [Release byte checks](https://github.com/buster14a/buster-performance/tree/645bc9de619d04e06a13c9684cd747c4760b471a/docs/measurements/wavefront-opt-5520-handoff-2026-12-26/compiler/b2) | `dumps.sha256`, W6–W9 `.check` and `.live`, `k5-*.check` | common IR and complete machine-operation files |
| [#6521 at merge](https://github.com/buster14a/buster-performance/tree/a35344c9fce55ea482b276db222bf366d8700f44/docs/measurements/wavefront-b2-columns-6521-merge-2026-12-26) | `sweep/raw/*.raw`, `control/raw/*.raw` and `logs/counters.log` | `2949fc9c4` → `3e2d5e34e`, same tree as the merge |
| [Profile after the narrow solve](https://github.com/buster14a/buster-performance/tree/9055ab00b10cfc114bc81ad50b4589c64f540ced/docs/measurements/wavefront-registers-step4-6460-2026-12-25/raw/on-5692) | `by-function-{sqlite3,raddbg,lua33}.txt`, arm B, [sampling procedure](https://github.com/buster14a/buster-performance/tree/9055ab00b10cfc114bc81ad50b4589c64f540ced/docs/measurements/wavefront-registers-step4-6460-2026-12-25/scripts/9700x/evr3.sh) | samples per process, different builds from the kernel pilots |
| [Earlier B2 study](https://github.com/buster14a/buster-performance/tree/19d1fc8f04dd70230203e8f32451761cb26a7f76/docs/measurements/wavefront-opt-b2-5523-2026-12-20/perf) | `sqlite3_armB_{load,live,match}_p{0,512,1024}_pass{1,2,3}.json` | 282,115 IR rows, historical cache scale only |

The bodies of [the home solver](https://github.com/buster14a/buster/blob/4f3f37c276507f7566ebd900566d800da129f75e/src/buster/compiler/opt/b2_soa.c#L1046-L1181) and [the home matcher](https://github.com/buster14a/buster/blob/4f3f37c276507f7566ebd900566d800da129f75e/src/buster/compiler/opt/b2_soa.c#L3794-L4040) match the [pilot source](https://github.com/buster14a/buster/blob/7b7c81d0a91fcd162c4428dadeed119c34592afe/src/buster/compiler/c_wavefront_opt_b2_soa.c) byte for byte. The W6, W8 and W9 original patch contexts occur once each, six lines earlier. K5’s three hunks occur 364 lines later. Applying W9 and K5 in either order to the pinned source text produces the same file. The surrounding compiler, headers and placement have changed. The [landed #6521 converter](https://github.com/buster14a/buster/blob/4f3f37c276507f7566ebd900566d800da129f75e/src/buster/compiler/opt/b2.h#L313-L420) is already part of this source. In the archived kernel harness construction of the columns occurs before the repeated kernel, so its benefit cannot be charged to the pilots.

## Replaying the event counts

[Per-comparison slopes](tables/pairs.tsv) · [per-placement medians](tables/pads.tsv) · [kernel results](tables/kernels.tsv) · [executable hashes](tables/binaries.tsv) · [input and output hashes](tables/identity.tsv)

Each comparison had three placements at 0, 512 and 1,024 bytes. Each sampled a baseline, a candidate and a separate copy of the exact baseline bytes, in rotating order on CPU 2. The integrated comparison has six rounds and the seven released arms have three apiece. There are 1,458 short or long process invocations, 4,374 event readings and 729 event-level contrasts. These are repeated observations from the same holds. They are not 729 independent experiments.

| Kernel | RAD iterations | SQLite iterations | lvm iterations |
|---|---:|---:|---:|
| `live` | 5 and 45 | 10 and 70 | 100 and 1,300 |
| `match` | 5 and 23 | 10 and 38 | 100 and 640 |

For each arm, corpus, pad, round and event, divide the long count minus the short count by the difference in iterations. Order alternates. This removes a fixed process and load cost under a linear model. Check that the event ran for at least 99.99% of the enabled duration. The W/K baseline and duplicate SHA-256 agree within every group. The W/K baseline is also identical across groups at a given pad and equals the integrated `ssa2` candidate. Each `.wfir` hash agrees across studies. For each corpus the stored WFMOP1 hashes match between both sides of #6482 and the baseline and all seven released arms.

Let `A` be the baseline slope, `B` the candidate and `C` the duplicate. For each statistic take its median across rounds at each pad, then the median across pads. Calculate differences **before** either reduction.

| Field | Formula or unit |
|---|---|
| `base`, `test`, `control` | `A`, `B`, `C` in events per kernel iteration |
| `saved`, `aa`, `net` | `A−B`, `abs(A−C)`, `C−B` |
| `conservative`, `ax`, `worst` | `min(A,C)−B`, `(A+C)/2−B` and `max(A,C)−B`, where “worst” refers to the slower baseline |
| `save_pc` | 100 × median paired saving / median baseline |
| `wins`, `beat_copy`, `beat_both` | counts of positive `A−B`, `C−B` and `min(A,C)−B` |
| `beat_spread`, `loss_beyond` | counts where `A−B` or `B−A` strictly exceeds `abs(A−C)` |
| `min_pad` and `max_pad` | extrema of per-pad median savings, with `alt` using C |

The 1,440 published one-decimal base, candidate, control, saving and spread values across 8 comparisons × 3 corpora × 3 events × 4 reductions × 5 fields agree within rounding (0.050001). The second #6482 archive, [the original pair](https://github.com/buster14a/buster-performance/tree/ad0eab5559426ac6d3959ccfb5cc734a762a3de7/docs/measurements/wavefront-opt-5692-two-pass-2026-12-26), has the same IR and outputs but different executables. Its 8.837 M RAD saving is a separate cross-check, excluded from these totals.

To use the released C reader, set `P` to the pinned handoff directory and `I` to the pinned integrated directory in a checkout of this repository. Run offline from a scratch directory.

```sh
clang -std=c17 -O2 "$P/kit/b2kit/read.c" -lm -o read-stage
./read-stage head <"$I/kernel/head-perf.txt" | cmp - "$I/kernel/head-results.txt"
awk 'm==2{print} /^ROUND 2 elapsed/{m++}' "$P/compiler/b2/live-689.log" | ./read-stage w9 | cmp - "$P/compiler/b2/w9.stats"
awk 'm==1{print} /^ROUND 2 elapsed/{m++}' "$P/compiler/b2/match-456.log" | ./read-stage k5 | cmp - "$P/compiler/b2/k5.stats"
```

The W6/W8/W9 and K4/K5/K6 groups are in that order. W7 is the first group in its file. Stop at the next group when using the reader. The group index in these commands is zero-based.

The [sensitivity table](tables/sensitivity.tsv) enumerates the 27 ordered triples of placements and the 27 ordered triples of rounds, with replacement, for each released 3×3 comparison. Reuse the same round triple at every sampled pad. Sort the 729 resulting median-of-median savings and take zero-based entries 36, 364 and 692. These describe sensitivity to the observed grid only. Every resampling keeps W9’s SQLite cycles positive and its branch savings negative. Its cycle range between entries 36 and 692 is **11k to 682k**, compared with **1.18 M to 1.58 M** for K5. Fresh copies, new layouts, different inputs and machine drift remain untested.

[Stage prices](tables/prices.tsv) divide paired savings by the verified IR counts and convert branch misses at 25.6 or 35 cycles per event. `bm_kir` is per thousand IR rows. `at_8_ipc` is an instruction-throughput sensitivity. `sqlite_scale_pc` divides each SQLite result separately by 205,953,684 whole-driver cycles for scale. These columns describe different questions and must not be summed.

## Home work, footprint and traffic

[By function](tables/wide.tsv) · [by corpus](tables/work.tsv) · [policy screens](tables/screens.tsv)

Use [the release schema](https://github.com/buster14a/buster-performance/tree/645bc9de619d04e06a13c9684cd747c4760b471a/docs/measurements/wavefront-opt-5520-handoff-2026-12-26/REPRODUCE.md#stage-checks). Drop `OK` trailers. Match by corpus and function index. In the 19-field `wc` files take homes from column 2 and visits from column 8. Require more than 64 homes. The W8 files contain index, homes, blocks, writes, bypassed blocks, visits, edges, checks, activations and changes. All 20 wide rows match the baseline at columns 1, 2, 5 and 6 for index, homes, blocks and writes. Column 3 equals the expected word count. Column 11 also agrees numerically with W8 activations on all 20. The other undocumented baseline columns are unnecessary for the visit calculation.

The old readout records no per-instruction K5 scan lengths. The K5 instructions and branches saved are hardware measurements. How many operand slots or remap rows were skipped still needs the separate counting build.

### What the solver does

For a block `b` let `R` be exposed reads, `D` the homes it writes and `O` the union of successor live-ins plus edge-specific phi requirements. The transfer is `IN = R | (O & ~D)`. A demanded write wakes its operand once. Draining those operands can reveal fresh reads, including in an already visited block. Reaching a fixed point in the bitsets alone is insufficient while such reads remain pending.

* The stock solver stores packed rows and pulls successors. Initially all reachable blocks are eligible. It visits the greatest pending rank, requeues predecessors when IN changes and schedules new reads. The existing phi case can restart all ranks.
* W6 sends demands to predecessors. A write-free block can route directly to an earlier retained row only if all relevant predecessors agree. A read at the retained block belongs in `reads`. A read farther down a bypassed path belongs in `needed`, behind the intervening writer. Confusing these silently kills a required write. Preserve late arrivals.
* W8 and W9 filter a return to a single-entry loop by the union of homes defined inside it. A home unavailable for definition there cannot wake a writer on that trip. Include header writes and inner-loop writes in the parent summary. Restore demand inherited from a parent at each child header after masking out parent-defined homes. Process parents first. Only the certified original order supplies ownership. A loop depth alone proves nothing about single entry.
* W8 allocates a summary per retained row when certified. W9 allocates one per loop. They share the routing predicate. The released W9 uses unfiltered pushes when no certificate is available. The safer first deployment experiment can use the existing solver for that case, as a separately named variant. Any phi taking a home retains the general solver.

### Byte model

Let `B` be the recorded block count, `K = B − bypassed`, `W = 8 ceil(homes / 64)` bytes per packed row, `V = 64 ceil(homes / 512)` bytes per padded row and `T(n) = 8 ceil(n / 64)` bytes per bitmap. `L` denotes certified loop headers. Use the census count for both reachable and allocated blocks for these estimates. Record them separately in new runs. Allocator alignment between requests, general phi rows, the rest of the function arena and code are excluded.

| Quantity | Bytes |
|---|---|
| Baseline transfer arrays | `3BW` |
| W6/W8/W9 transfer arrays, same kept set | `3KV` |
| Compact proposal | `3KW` |
| Baseline scratch, no home phis | `3BW + V + T(B)` |
| W8 certified scratch | `BW + 12B + 4KV + T(K)` |
| W9 certified scratch with L > 0 | `BW + 12B + 3KV + T(K) + L(V + 4)` |
| Compact certified scratch with L > 0 | `BW + 12B + round_up(3KW, 64) + T(K) + L(V + 4)` |

The W9 `BW` output is reserved with one row per block although only header rows get written. The `12B` term covers route, inverse mapping and header IDs. The per-loop term covers the summary and parent ID. `cert_w9_intercept` omits that per-loop term and assumes header ID storage. If L is zero the implementation omits the ID array as well. A negative break-even loop count means even the intercept exceeds baseline. In the totals sum the intercepts, then add each function’s own per-loop term as applicable.

`*_lines` counts 64-byte lines covering the three arrays at a 64-byte aligned start. `*_row_line_spans` sums the lines intersected by each row separately, counting a shared line once per row. `w8_to_read_write` counts logical destination load and store bytes at W8 edges, `2 × edges × V`. The compact column substitutes `W` at the same edge count. This omits all sources, loop filtering, routing, initialization and hardware effects. For example, on lvm the implied destination bytes fall from 239,872 to 59,968. Masking a sub-line store can still touch an entire cache line.

The [screens](tables/screens.tsv) apply predicates offline, treating selected functions as W8 and leaving the rest at their baseline visits. `coverage` is selected avoided visits divided by all W8 avoided visits for that corpus, as a percentage. `total_visits` includes the unselected functions. The last two screens need the retained count and pay for route construction. The width and baseline-footprint screens can be decided up front. Avoid fitting cutoffs to function indices.

For the literal dense control in the kit, any function in which a read first changes IN needs at least two passes, including a final check. If every census block is reachable and each of these functions changes IN, that would mean at least 37,970, 7,850 and 1,910 visits on RAD, SQLite and lvm. These are conditional lower bounds only. Neither the baseline nor W8 furnishes the actual full-sweep pass count.

## Whole-driver replay

[Raw-cell reductions](tables/cells.tsv) · [per-corpus results](tables/driver.tsv) · [SQLite counters](tables/counters.tsv) · [single-core arithmetic](tables/budget.tsv)

The two studies used 96 cells. Read only `sample` rows. Require a matching sweep ID, cell, copy count and round count in each completion receipt. Check round and slot order, preceding label and copy, positive elapsed time and the alternating states. Each round visits main, head, head-again and main-again with two processes per visit, then repeats that order on the second pair of copies. That gives eight copies total, sixteen launches per round.

For the official result use the second process of each visit. Take the median across rounds for each copy. Average the four base medians and the four head medians separately. Divide head by base, then average the unrounded ratios across cells. For the history check repeat with the first process of each visit. `base_penalty` and `head_penalty` are each side’s other/self ratio minus one. RSS and faults use the same per-copy reduction as time. These are new processes, with no attempt to flush the OS page cache between calls.

For r observations per copy, the 25-round median is bounded by the current (r−12)th and 13th sorted observations, counting from one. The lower ratio uses the smallest possible head and largest possible baseline. Reverse those choices for the upper ratio. Every short #6521 result has an upper bound below 1.0075 and both bounds within 0.005 of its point estimate. Over the 64 optimizing cells the mean completion range is 0.988667–0.995251. This bound applies only to the same executable copies. No sampling confidence level is implied. [Current reader](https://github.com/buster14a/buster/blob/4f3f37c276507f7566ebd900566d800da129f75e/src/buster/tools/dev/bench_sweep.c) and [the #6521 procedure](https://github.com/buster14a/buster-performance/tree/a35344c9fce55ea482b276db222bf366d8700f44/docs/measurements/wavefront-b2-columns-6521-merge-2026-12-26) give the gate details.

For `logs/counters.log` take the two observations of each side per pad, then average pads. The two sets have 64 observations × six events at 100% running. Each set has one object hash across both builds and all pads. The optimizing instruction ratio is 0.978146, the user cycle ratio 0.985005 and the user plus kernel ratio 0.985891, averaging the eight pad ratios. `ipc_goal` holds the instruction and kernel counts fixed and targets a 5% total reduction. `sweep` is the optimizing comparison and `control` the separate unoptimized driver.

For the [historical cache calculation](tables/cache-history.tsv), take the median across the three placements of each counter for each mode, then use `(live − load)/10` and `(match − live)/10`. This earlier study used different IR. Its generic L1I alias is deliberately excluded. Read [the Zen 5 counter warning](https://github.com/buster14a/buster/blob/4f3f37c276507f7566ebd900566d800da129f75e/docs/commands/wavefront-timing.md) before comparing I-cache counts.

## Where to look for a larger gain

[Profile prices](tables/sampled.tsv) sum only the symbols beginning with `wf_b2_`, in thousands of samples weighted by their event period per compile. The named total is a planning denominator, sensitive to inlining, attribution, sampling and unrelated code generation changes. It excludes other names and kernel work. Lua 33 is a project build. The pilot used only lvm.c.

| Earlier arm B | Named B2 M cycles | Home matcher + wide fixpoint M | Main matcher + reverse DCE M | Main matcher + reverse DCE K misses |
|---|---:|---:|---:|---:|
| SQLite | 71.372 | 5.595 | 16.496 | 268.87 |
| RAD | 164.433 | 19.986 | 37.087 | 435.87 |
| Lua 33 | 17.288 | 1.067 | 3.972 | 62.84 |

A 10% cut in the SQLite subtotal would need 7.137 M cycles. Even the impossible case that removes both home symbols entirely leaves 1.542 M cycles, or 9.35% of the two larger loops. On RAD it would take removing 82% of both home symbols to hit the same goal through them alone. Remeasure these shares in the integrated driver before extrapolating.

* **Match.** Measure the distribution of `popcount(match_bits & block_mask)` at entry and how many of those bits survive folding. Count runs of direct, non-folding operations and classify barriers, calls and wide operations separately. Trial a 64-row opcode mask for the common cases only when enough consecutive rows survive. Remain in the current reverse order, re-read mutated `match_bits` after a fold and send exceptions to the existing handling. Reject a saved dispatch that adds more demand loads or op-cache misses than it saves in cycles.
* **DCE.** Count which same-word operands wake an earlier instruction and which demand a different block. The ordinary row can be cheap, while the serial updates to the live mask, use counts and `up_pairs` remain real dependencies. Start with read-only classification of words with no local producer dependence. Vectorize only a proven independent set. Preserve duplicate uses, first-seen cross-block numbering and late phi work. If the measured independent subset cannot cover the remaining cycle target even at zero processing cost, stop there.
* **Two cheaper checks.** The current `wf_b2_soa_dce_multi` counts live instructions and the homes path counts them again after writes wake. Verify the first count in assembly, then defer it only if unused. The [temporary-slot bound](tables/slots.tsv) follows from `values = IR + homes + terminator slots` in both the pilot and integrated converter. Summing known home counts leaves **at most 17, 1 and 0** extra slots, respectively. All reported write flags are accounted for. Measure the block scan that sizes these slots. If expensive, try a conservative “might need a snapshot” bit at a point already visiting the final terminators, with the exact existing count on positives and unknown inputs. Preserve the sentinel and reloaded IR behavior. Rarity cannot justify skipping a required snapshot.
