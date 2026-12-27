# Reducing B2 compile time after #6521

[Compile-time item 3 of Buster #5620](https://github.com/buster14a/buster/issues/5620) · 27 December 2026 · [replay and evidence](EVIDENCE.md) · [schedule bounds and copy checks](LIMITS.md) · [experiment kit](RUN.md)

**Try K5 first. Test W9 separately on the expensive wide functions, with a specific check on SQLite.** Keep the landed [16-row conversion](https://github.com/buster14a/buster/pull/6521), two-pass SSA solver and narrow-home path. A larger reduction across projects needs work in the main matching and dead-code loops as well.

This is a reanalysis of **released Ryzen 7 9700X measurements** and a design for [`4f3f37c27`](https://github.com/buster14a/buster/commit/4f3f37c276507f7566ebd900566d800da129f75e). The source edits in the kit have been checked against the pinned source as text. The execution environment was unavailable. The new arms have no build, independent fixture run, PMU measurement or full-driver result here. No candidate is qualified to merge by this report.

## Start with one core and a complete object

For the optimizing driver, use a fresh process, one core, the full language and the usual output checks. The best common price for the work here is [the measured merge pair for #6521](https://github.com/buster14a/buster-performance/tree/a35344c9fce55ea482b276db222bf366d8700f44/docs/measurements/wavefront-b2-columns-6521-merge-2026-12-26). Its SQLite counters cover the whole compile. A token reference of [671,742](https://github.com/buster14a/buster-performance/tree/ab65c7e64beeed013951f758359be8ddb45eb9e9/docs/measurements/wavefront-arch-10x-search-2026-12-26) from a separate census gives the approximate per-token scale. Stage attribution below uses actual IR rows instead.

| 9700X quantity | Before #6521 | Landed #6521 |
|---|---:|---:|
| Measured user instructions | 416.577 M | 407.473 M |
| Measured user cycles | 197.170 M | 194.212 M |
| Measured kernel cycles | 11.733 M | 11.742 M |
| Measured mispredictions | 2.651 M | 2.643 M |
| User IPC | 2.113 | 2.098 |
| Instructions / token | 620.1 | 606.6 |
| Mispredictions / token | 3.946 | 3.935 |
| User + kernel cycles / token | 311.0 | 306.6 |

At 25.6–35 cycles per miss, the landed branch count corresponds to 100.7–137.7 cycles/token of exposure. At eight instructions per cycle the unchanged instruction count alone would cost 75.8 cycles/token in an optimistic one-op-per-instruction model. The observed OS cost adds 17.5 cycles/token if held fixed. These are sensitivity calculations. Branch recovery, instruction issue, data stalls and front-end delivery overlap. Nothing here proves an irreducible kernel cost or a speedup from adding those terms. Keep a hot sweep within 32 KiB L1I and measure the op cache and L2 data misses independently.

For scale, taking **5%** off that whole compile means finding **10.30 M cycles** at fixed frequency. That is equivalent to removing 21.61 M instructions at the observed IPC, or lifting user IPC to 2.216 with unchanged instructions and kernel time. This is a planning example. Neither pilot alone is close. Transferring the historical SQLite cycle savings one for one would cover 0.65% of that compile for K5 or 0.10% for W9. Their real effects after integration remain open.

## What ran on identical input and output

The [integrated #6482 study](https://github.com/buster14a/buster-performance/tree/dae06159d0776217f6430ccf6d66a4c813de2c78/docs/measurements/wavefront-opt-5692-two-pass-2026-12-26/integrated) and [released pilots](https://github.com/buster14a/buster-performance/tree/645bc9de619d04e06a13c9684cd747c4760b471a/docs/measurements/wavefront-opt-5520-handoff-2026-12-26/PILOTS.md) share all three WFIRBIN1 and WFMOP1 hashes. More strongly, the **#6482 candidate executable equals the pilot baseline at each of the three pads**, by SHA-256. Those runners let us connect two comparisons with a common reference. Each change below still uses its own paired controls.

The home solver already seeds every reverse-postorder block in a bitmap, updates packed rows with masked AVX-512, then requeues affected blocks. Calling this baseline a full sweep would overstate what sparse scheduling removes. The earlier dense experiment varied **SSA** propagation. W6, W8 and W9 varied **mutable home** propagation. They are different parts of K-LiveDCE.

| Change tested | Work timed | RAD | SQLite | Lua `lvm.c` |
|---|---|---:|---:|---:|
| Repeated dense SSA sweeps → certified two-pass SSA, #6482 | Live | +15.04% | +2.26% | +5.98% |
| W6, push demands through transparent blocks | Live | +7.35% | −0.15% | +7.58% |
| W8, add loop filters indexed by retained row | Live | +11.07% | −0.23% | +6.82% |
| W9, sparse pushes with dense summaries per loop | Live | **+11.48%** | **+1.05%** | +7.17% |
| K5, find the last relevant operand event | Live + Match | **+3.19%** | **+3.58%** | **+3.72%** |

Positive means fewer user cycles. `--kernel match` includes Live. The first row is already in the baseline. Do not add rows or infer a combined result. [All arms and controls](tables/kernels.tsv) include W7, K4 and K6. [Identity checks](tables/identity.tsv) cover 6,031 functions, 1,274,444 IR instructions and 916,429 physical operations. The W-series live checks also cover 138,261 reachable live-in rows, 35,898 write flags and 1,288,030 use counts. These hashes cover the historical inputs. The integration tree needs a fresh baseline within each input set.

### Why K5 ranks ahead of W9

| Pilot | Corpus | Paired cycles saved | Same-bytes spread | Instructions saved | Branch misses saved |
|---|---|---:|---:|---:|---:|
| K5 | RAD | 3,242,313 | 339,000 | 5,528,512 | 49,840 |
| K5 | SQLite | 1,330,519 | 107,048 | 1,963,691 | 34,282 |
| K5 | lvm | 29,960 | 3,952 | 115,564 | 34 |
| W9 | RAD | 5,835,855 | 367,813 | 18,600,290 | 9,088 |
| W9 | SQLite | 214,539 | 92,520 | 565,080 | **−2,518** |
| W9 | lvm | 31,376 | 2,390 | 96,829 | 8 |

K5 saved more cycles than the absolute paired copy difference in all 27 corpus, pad and round comparisons. Its SQLite branch savings correspond to 0.88–1.20 M cycles of exposure. Do not credit those again on top of the measured 1.33 M. Both Lua branch deltas are inside copy variation.

W9 won all 27 against the primary baseline, 26 against both copies and 25 by more than copy variation. On SQLite its savings at pads 0, 512 and 1024 were 43k, 215k and 668k cycles. Against the other file containing identical code those become **56k, 132k and 138k**. Branch misses increased in all nine SQLite pairs, eight beyond the matching copy spread. The median extra misses represent 64–88k cycles of exposure. W6 and W8 retired 0.520 M and 0.579 M fewer SQLite instructions yet lost time at the median. Count reductions alone are a poor gate here.

The [wider reference check](LIMITS.md#same-executable-at-the-same-pad) compared K5 with six matching baseline medians at each placement and W9 with thirteen. K5 beat the fastest median by more than the entire reference range at all nine corpus and placement combinations. W9 did so at six. Its three SQLite margins were only 17k, 74k and 101k cycles.

## Work and locality

The [bound on changing the initial queue](LIMITS.md#a-ceiling-on-changing-the-seed) leaves at least **84,961 of RAD’s 103,931 avoided visits** beyond what seeding alone could remove. SQLite shows the cost of padded pushes. Even with 63.35% fewer visits, the W8 loop names 56.15% more destination bytes than the original. Check packing and [reusing the first vector across predecessors](LIMITS.md#reuse-one-vector-across-predecessors) separately on W9.

Only 20 of the 6,031 functions had more than 64 homes in the wide census. The old live checker calls 61 functions “wide” by **cross-block value count**. That is a different test. Here are the actual [W8 census counts](tables/wide.tsv) against the bitmap baseline. The handoff did not count W9 visits separately.

| Corpus | Wide functions | Blocks bypassed / total | Visits before → W8 | Visits cut | W8 write tests / activations |
|---|---:|---:|---:|---:|---:|
| RAD | 15 | 10,304 / 18,985 | 120,340 → 16,409 | 86.36% | 12,591 / 6,135 |
| SQLite | 4 | 2,439 / 3,925 | 7,239 → 2,653 | 63.35% | 2,610 / 1,246 |
| lvm | 1 | 385 / 955 | 1,923 → 1,240 | 35.52% | 1,264 / 568 |

**109,200 fewer block visits out of 129,502.** RAD functions 3256 and 3233 account for 70,177 of its 103,931 avoided visits. Selecting only functions whose three packed row arrays exceed 48 KiB would keep 94.89% of the RAD visit reduction, 50.26% of SQLite’s and none of Lua’s. [Screen sensitivity](tables/screens.tsv) measures coverage on these inputs. It cannot predict the cycle gain, especially on Lua.

| Three transfer arrays, bytes summed over wide functions | Packed baseline | Routed, padded | Routed, packed proposal |
|---|---:|---:|---:|
| RAD | 2,281,536 | 2,040,192 | 1,089,576 |
| SQLite | 284,880 | 285,312 | 108,960 |
| lvm | 45,840 | 109,440 | 27,360 |

These are storage calculations. The sums span functions that run in turn. At 67 homes Lua needs two 64-bit words. Its three arrays grow from 717 to 1,710 cache lines with padded pushes, despite skipping 385 blocks. Compact rows would use 428 lines, at the cost of masked accesses. The pilot still wins cycles on Lua, so crossing 48 KiB alone cannot decide the policy.

RAD 3256 shows the other limit. Its three arrays shrink from 928 to 729 KiB, yet a certified W9 solve with at least one loop would reserve **1,107,028 + 132 × loop count** bytes including the header output, maps, summaries and bitmap before allocator alignment. The baseline estimate is 950,720 bytes. The compact variant lowers the intercept to 873,684. Reservation includes space that may stay untouched. Measure traffic before drawing a conclusion about the 1 MiB L2.

The W9/K5 PMU logs have no cache events. In an [older, different SQLite run](https://github.com/buster14a/buster-performance/tree/19d1fc8f04dd70230203e8f32451761cb26a7f76/docs/measurements/wavefront-opt-b2-5523-2026-12-20) the live and incremental match stages had approximately 94,763 and 22,268 L2 data misses, and 416,937 and 1,150,285 op-cache misses per iteration. These establish what to measure. There is no measured candidate cache delta yet.

## What reached the full driver

[Replaying 26,624 process samples](tables/cells.tsv) from the two integrated comparisons gives the following. Times use the four executable copies per build and the after-itself median of each copy. Means of ratios weight each placement equally.

| Experiment | Placements | Faster | Mean head / base | Slowest |
|---|---:|---:|---:|---:|
| #6482 `-O2`, SQLite and shell | 16 | 14 | 0.998349 | 1.001115 |
| [#6521 at merge](https://github.com/buster14a/buster/commit/f0289bb5638cddb1c3482ed5a09d99097b0aa74a) `-O2`, eight corpora | 64 | 58 | **0.991961** | 1.004288 |
| #6521 unoptimized control | 16 | 10 | 0.999776 | 1.005471 |

The #6482 differences were within the largest baseline copy spreads. #6521 cut the optimizing mean by **0.804%**. SQLite went from 36.534 to 36.095 ms and RAD from 107.491 to 106.141 ms. The two sides of #6521 produced 3,674 identical objects over the two gate levels. Both optimizing builds use pad 3232 in place of 3168 in the merge record.

The [launch-history check](tables/driver.tsv) gives a second view. At #6521 an optimizing process after a different copy took 1.064% longer on the base and 1.060% longer on the head than after itself. Computing ratios from those runs instead gives 0.991922. The measured improvement survives changing the history. This does not isolate a particular cache. W9, K5 and their combination still need full sweeps.

## Ranked implementation plan

**0. Freeze the comparison.** Start on [`4f3f37c27`](https://github.com/buster14a/buster/commit/4f3f37c276507f7566ebd900566d800da129f75e) with the [landed converter](https://github.com/buster14a/buster/blob/4f3f37c276507f7566ebd900566d800da129f75e/src/buster/compiler/opt/b2.h#L313-L420). Replay one input file per corpus through all arms. Compare live state, virtual rows and WFMOP1 byte for byte before timing. Then repeat on dumps from the current front end. Use the same function order and allocation decisions throughout. The [runbook](RUN.md) has the matrix, event groups, failure cases and stop conditions.

1. **K5 on its own.** Change only [`wf_b2_soa_match_block_homes`](https://github.com/buster14a/buster/blob/4f3f37c276507f7566ebd900566d800da129f75e/src/buster/compiler/opt/b2_soa.c#L3794-L4040). For one write, scan the terminator, then walk back to a definition, conflicting read or call. Compare the four contiguous operand slots together. Retain the existing tie, snapshot and move rules. Rename only a necessary suffix. Keep the ordered multiwrite checks. Compare visits to operand slots, suffix rows, fallback counts and branch misses. K4/K6 use a less direct reader test and show no consistent lead across corpora. Prefer explicit readers until equivalence is proved.

2. **W9 on its own, first on the expensive functions.** Hold the [current transfer](https://github.com/buster14a/buster/blob/4f3f37c276507f7566ebd900566d800da129f75e/src/buster/compiler/opt/b2_soa.c#L1042-L1181) fixed while comparing full reverse SIMD sweeps, a demand-seeded bitmap and a dense first pass followed by dirty work. Then compare routed W6 and W9. Preserve narrow dispatch. A home-taking phi uses the reference path. Require a certified loop tree for filtering. Test compact rows and reuse of the first vector independently against W9. Localize the SQLite branch cost before deciding whether to gate the change. Use [the prior failed variations](https://github.com/buster14a/buster-performance/tree/9055ab00b10cfc114bc81ad50b4589c64f540ced/docs/measurements/wavefront-registers-step4-6460-2026-12-25#what-didnt-work) to avoid treating another padding-only change or a different loop visitation order as a win.

3. **Measure the interaction.** Run base, K5, W9 and both with the same `--kernel match` boundary, then with full B2. Price the incremental effect of W9 on K5 and K5 on W9. Require the residual gain to survive new copies, added text and the full driver. If only one change travels, ship it alone. Repeat the eventual winner over eight corpora and eight placements with the normal 1% gate and all object checks.

4. **For a larger gain, measure the two bigger loops.** An [earlier 9700X profile](https://github.com/buster14a/buster-performance/tree/9055ab00b10cfc114bc81ad50b4589c64f540ced/docs/measurements/wavefront-registers-step4-6460-2026-12-25/raw/on-5692) attributes just 7.84% of named B2 cycles in SQLite, 12.15% in RAD and 6.17% in Lua 33 to the two target functions together. Even deleting both would miss a 10% named-B2 goal in two of three projects if everything else stayed fixed. The main [matcher](https://github.com/buster14a/buster/blob/4f3f37c276507f7566ebd900566d800da129f75e/src/buster/compiler/opt/b2_soa.c#L4043-L4655) and [reverse DCE](https://github.com/buster14a/buster/blob/4f3f37c276507f7566ebd900566d800da129f75e/src/buster/compiler/opt/b2_soa.c#L1526-L1654) account for another 23.11%, 22.55% and 22.98%. Remeasure after the winners. Count live bits per 64-row word, late folds, barrier hits, same-block dependency wakeups, empty words and skipped suffixes. Test dense classification with sparse exceptions in the matcher and carry unchanged cross-block use order through DCE. [The larger experiment](EVIDENCE.md#where-to-look-for-a-larger-gain) gives rejection criteria. Keep these changes separate from K5 and W9.

The decision is which code to implement and qualify first. The released results support K5 as the broadest first bet and W9 as a strong RAD-specific opportunity. Neither the old stage percentages nor the storage model establish a new end-to-end speedup.
