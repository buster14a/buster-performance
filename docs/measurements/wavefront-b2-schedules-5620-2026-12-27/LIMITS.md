# Which B2 work can the schedule remove?

[Ranked plan](README.md) · [input identities and paired results](EVIDENCE.md) · [new runs](RUN.md)

**Keep K5 first. On RAD, prioritize propagation over changing only the queue seed.** On SQLite check the repeated loads and the cost of the padded stores separately. The [9700X measurements](#same-executable-at-the-same-pad) come from the released runs. The D, S, H, compact and reuse results below are arithmetic bounds or costs of source operations. These new variants have yet to run on the machine.

## A ceiling on changing the seed

[Counts by function](tables/transfer.tsv) · [totals](tables/transfer-total.tsv) · [original wide census](tables/wide.tsv) · [D, S and H](kit/schedule.patch)

The comparison here concerns the wide mutable-home solver. The [current pull](https://github.com/buster14a/buster/blob/4f3f37c276507f7566ebd900566d800da129f75e/src/buster/compiler/opt/b2_soa.c#L1042-L1181) uses a bitmap seeded with every reachable rank. S seeds the same bitmap with only the ranks having reads. Both pop the highest rank and transfer a packed row with the same masked SIMD operation. In this comparison every reported W8 row has positive visits and activations. It passed the no-home-phi guard and had at least one initial demand. Check these premises again when changing inputs.

**With B blocks and at least one initial demand, S can save at most B − 1 visits in that function.** To see this, give both runs their initial reads before the first transfer. The ordinary solver consumes them on its first pop, after the write test. Moving just that initial consumption earlier has the same effect because all successor rows start empty and no home phi can activate a write.

From then on, the ordinary bitmap contains the S bitmap plus some first visits. If its highest rank is absent from S, no read or changed successor has requested it yet. This extra visit sees zero demand, wakes no write, records no new use, changes no row and consumes one extra bit. If the highest rank belongs to both, the transfers have the same inputs and append the same new work in the same order. A later request for an extra bit already set in the ordinary bitmap adds it to S too. Thus only the original excess can disappear. Direct home phis and seed-free runs are outside this bound. A change to priority, edge direction, routing or loop filtering needs separate accounting.

For observed visits A and block count B, the floor on S is `A − B + 1` per function. Using allocated blocks in place of reachable ones makes the bound conservative. D makes complete reverse passes. One pass changes a row on these nonempty inputs and at least one more has to confirm stability. H always visits all reachable ranks once. D and H columns below assume all census blocks are reachable. Replace B by the actual reachable count in those columns when available.

| Corpus | A observed | D ≥ 2B† | S ≥ A − B + 1 per function | H ≥ B† | W8 observed | W8 cut beyond seed limit |
|---|---:|---:|---:|---:|---:|---:|
| RAD | 120,340 | 37,970 | 101,370 | 18,985 | 16,409 | ≥84,961 |
| SQLite | 7,239 | 7,850 | 3,318 | 3,925 | 2,653 | ≥665 |
| lvm | 1,923 | 1,910 | 969 | 955 | 1,240 | inconclusive |
| Total | 129,502 | 47,730 | 105,657 | 23,865 | 20,302 | **≥85,355** |

† These two floors depend on reachability. They give no upper bound on the number of passes or later pops. `beyond` in the tables is the signed difference between the S floor and W8 visits. A negative value leaves their order unresolved.

At most **18,970 of 103,931** saved RAD visits could come from a sparser seed. On its two hottest functions by visits saved, 3233 and 3256, the S floors are 32,785 and 38,195. W8 visited 2,364 and 4,390. This leaves 64,226 visits of separation just on those functions. The result explains why it is worth testing the routed pushes. It cannot divide the saving between routing, push direction and filtering. The W6 and W9 counting builds do that comparison on the next run.

Order matters. Once a write wakes, its operand can expose a newly live value. D and H may defer a request to an already visited rank. Even with equal final sets this can change [first-seen numbering](https://github.com/buster14a/buster/blob/4f3f37c276507f7566ebd900566d800da129f75e/src/buster/compiler/opt/b2_soa.c#L1759-L1779). Require the complete identity checks before accepting a time.

## Visits, vector operations and bytes answer different questions

For row width `u = ceil(homes / 64)` words and `z = ceil(u / 8)` vectors, one A visit evaluates the main transfer z times. A reads the previous IN row and stores its replacement, for `16u` logical destination bytes per visit. W8 does the transfer per reachable predecessor edge. It reads and stores the destination demand with `128z` logical bytes per edge. A compact push uses `16u` per edge. The calculation uses the release's W8 `edges` as sends attempted, including unchanged sends. Recheck that interpretation with the new per-arm counters. Counts exclude row setup, successor sources, filtering, final header reconstruction, queues and write tests.

| Corpus | A transfer vectors | W8 transfer vectors | A destination bytes | W8 padded bytes | Compact at W8 edges |
|---|---:|---:|---:|---:|---:|
| RAD | 162,133 | 31,050 | 13,075,424 | 3,974,400 | 2,234,640 |
| SQLite | 7,239 | 4,396 | 360,352 | 562,688 | 232,416 |
| lvm | 1,923 | 1,874 | 61,536 | 239,872 | 59,968 |

On SQLite 63.35% fewer visits correspond to 39.27% fewer transfer vectors **and 56.15% more logical destination bytes**. On lvm 35.52% fewer visits save just 49 transfer vectors. Padded destination bytes rise 3.90×. The historical live kernel still gained time on lvm. These are source operations. The optimizer can reuse loads or remove work, and masked stores may still touch full lines. Measure actual cycles and cache events before choosing the layout.

### Reuse one vector across predecessors

The [released W9 loop](https://github.com/buster14a/buster-performance/blob/645bc9de619d04e06a13c9684cd747c4760b471a/docs/measurements/wavefront-opt-5520-handoff-2026-12-26/kit/w9.patch) evaluates the transfer separately for each reachable predecessor. Nineteen of the twenty functions have a single vector. Try [reuse.patch](kit/reuse.patch) after W9, independently of packing. It computes the first vector once per pop, leaving the edge mask and destination merge inside. Larger widths keep the old loop for subsequent vectors.

Let `F(O) = R | (O & ~D)`, with reads R, current needs O and definitions D. On a send back to the same retained row, the new demand is `O | X` for some subset X of `F(O)`. Then `F(O | X) = F(O) | (X & ~D) = F(O)`. Other destinations cannot change O. The operand drain precedes this loop, and newly exposed reads enter the planes on the next trip through the queue. The mask for a backedge must still be applied to that edge alone. This argument covers reuse within one pop only.

For E edges and Q visits, the source expression count changes from `Ez` to `Q + E(z − 1)`. Charge the first vector even on a visit without predecessors. Using W8's recorded edge and visit counts as a scenario for W9 gives the following.

| Corpus | Original | First vector reused | Fewer | Fewer source operand bytes |
|---|---:|---:|---:|---:|
| RAD | 31,050 | 22,856 | 26.39% | 1,573,248 |
| SQLite | 4,396 | 2,653 | 39.65% | 334,656 |
| lvm | 1,874 | 1,240 | 33.83% | 121,728 |
| Total | 37,320 | 26,749 | **28.33%** | **2,029,632** |

The last column counts three 64-byte inputs per avoided expression. Destination bytes stay fixed. Hoisting every strip could save 12,628 evaluations on these counts. The first strip captures 10,571 of them without an array of temporary vectors. None of these numbers is a W9 measurement. Start by checking the W9 disassembly. Drop reuse if the compiler already moves the work, or if the new loop's text, register pressure or branch cost outweighs the cycles saved.

## Same executable at the same pad

[Reference medians](tables/references.tsv) · [all seven contrasts](tables/range.tsv) · [original paired reduction](EVIDENCE.md#replaying-the-event-counts)

For an additional check, compare each candidate median with **all** observed reference medians having the same binary hash, input hash, kernel, iteration counts and pad. Use the same user event and high-minus-low slope throughout. In [the handoff](https://github.com/buster14a/buster-performance/tree/645bc9de619d04e06a13c9684cd747c4760b471a/docs/measurements/wavefront-opt-5520-handoff-2026-12-26/compiler/b2) take both baseline files in each of W6, W7, W8, W9, Z1 and Z2 for Live. Z1 and Z2 supply reference files only, from the last two groups of `live-w7z12.log`. They add 216 short or long reference processes to the inputs used in the original paired analysis. The thirteenth reference is the [integrated #6482 candidate](https://github.com/buster14a/buster-performance/blob/dae06159d0776217f6430ccf6d66a4c813de2c78/docs/measurements/wavefront-opt-5692-two-pass-2026-12-26/integrated/kernel/head-perf.txt) with the same executable hash. For Live + Match use the two baseline files from each of K4, K5 and K6.

Take the median over rounds within each series and file before comparing medians. A positive margin means fewer cycles than the **fastest** reference median. Spread is the full range of the reference medians. These include repeated runs of the same files at different times. This checks sensitivity to reference choice. Use the interleaved pairs as the primary estimate.

| Candidate and input | Margin at pad 0 | At 512 | At 1,024 | Margin exceeds full spread |
|---|---:|---:|---:|---:|
| K5 RAD | 2,970,666 | 2,253,271 | 2,554,328 | 3/3 |
| K5 SQLite | 1,338,367 | 1,279,208 | 1,405,618 | 3/3 |
| K5 lvm | 21,938 | 24,810 | 26,190 | 3/3 |
| W9 RAD | 5,269,319 | 5,448,759 | 5,590,193 | 3/3 |
| W9 SQLite | 16,512 | 74,250 | 100,506 | **0/3** |
| W9 lvm | 29,296 | 29,656 | 30,126 | 3/3 |

On SQLite the Live spreads were 98,848, 150,608 and 586,629 cycles. At pad 1,024 the three W6/W8/W9 primary baseline medians sit at 21.00–21.03 M cycles. Their duplicates sit at 20.47–20.55 M. All thirteen reference medians agree on retired instructions to within one instruction. This is a reason to compare independent copies. The data cannot attribute that difference to a particular cache.

W9's **branch penalty** on SQLite survives this change of controls. Its branch misses exceed even the highest reference medians by 1,914, 1,770 and 1,021 per iteration. W6 and W8 also exceed every reference median at all three pads. First price the common routing, bitmap and propagation branches. Compare W6 with W9 before blaming the loop filter.

## How small a gain might get lost in the full driver?

[Per-copy medians](tables/split-copies.tsv) · [split results](tables/splits.tsv) · [sweep receipts](EVIDENCE.md#whole-driver-replay)

Use the actual after-self medians from the #6521 and #6482 sweeps. Within **one build**, each pad has four copies. Select two as a hypothetical challenger and the remaining two as the reference. For this placement compute the ratio of the two means minus one. Average the eight placement results. There are six ordered choices per placement, hence 1,679,616 possible averages. The fixed columns use the same choice at all eight pads. These are sensitivity calculations on a finite set of observations. They give neither a sampling distribution for a new build nor a false-positive probability. The official comparison uses four copies per side.

| SQLite build | Most favorable fixed split | Most favorable variable split | 5th to 95th percentile of variable splits |
|---|---:|---:|---:|
| #6521 base | −0.098% | −0.227% | −0.115% to +0.115% |
| #6521 landed | −0.095% | −0.203% | −0.095% to +0.095% |
| #6482 base | −0.023% | −0.289% | −0.119% to +0.120% |
| #6482 head | −0.037% | −0.214% | −0.102% to +0.103% |

The [two scale examples](tables/prices.tsv) use the old paired savings divided by 205,953,683.9375 whole-compile user plus kernel cycles. At fixed frequency, one-to-one transfer would mean 0.6460281% for K5 or 0.1041687% for W9 on SQLite. Among the landed #6521 splits, **56,828** are at least as favorable as the W9 example, **zero** as favorable as the K5 example. None of the six fixed choices reaches either example. A new W9 claim near that scale needs independent placements and new copies. The measured #6521 SQLite mean of −1.202% is outside every same-build split here. The old W9 and K5 data cannot establish a full-driver effect.

To reproduce the splits, `ns0..ns3` are the medians for slots 1, 7, 9 and 15 on the base, or 3, 5, 11 and 13 on the head, numbering from zero. For each of the six pairs with sum T and total U, the ratio change is `T / (U − T) − 1`. Sort the averages. With N averages, take the floor of `0.05(N−1)` and the ceiling of `0.95(N−1)` as zero-based indices, and the mean of the two middle entries for the median. Compare the averages with the negative of the unrounded paired savings divided by the reference cycles. The `k5` and `w9` columns count averages at or below these thresholds, with percentages in `k_pct` and `w_pct`. The RAD entries for those fields are NA. A second calculation using two sets of four-placement sums gives the same counts, extremes and percentile checks.
