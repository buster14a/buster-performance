# Startup faults in [buster #7187][issue]

**Keep t7s stopped. Use the two stages for diagnosis only.** Both half-fault vetoes are valid under the frozen rule. The available traces show no additional recurring compiler fault in either comparison. Variation on the post-exec stack could account for both losses. The original 28-pair comparisons contain counts alone, so the cause remains unproven.

The mean alone would let both through. Keeping the median as a reason to investigate protects those disputes, at the cost of referring more than half of identical-build screens. Even adding a burst check misses most scattered short increases. There is no basis here for replacing the gate or lifting the #6915 hold.

## What the original five cases decided

I recomputed all 25 comparisons from the [980 child receipts][raw]. The signs below count rounds in which t7s was lower, equal or higher. Frequencies are in order for 79, 80 and 81 faults. Each row compares two arms **within the original singleton block**.

| `00162.c -O0` | t7s frequencies | Control frequencies | Median t7s / control | Paired signs | Totals t7s / control | Mean difference |
|---|---|---|---|---|---|---|
| 3168 vs t5s | 9 / 13 / 6 | 14 / 13 / 1 | 80 / 79.5 | 6 / 8 / 14 | 2,237 / 2,227 | +10/28 = +0.3571 |
| 3696 vs t4s | 11 / 14 / 3 | 14 / 12 / 2 | 80 / 79.5 | 4 / 15 / 9 | 2,232 / 2,228 | +4/28 = +0.1429 |

Each control had exactly 14 observations at 79, splitting its middle ranks across 79 and 80. Both t7s ranks were 80. The four copy differences in sums were (+1, +5, +1, +3) and (0, +5, −2, +1). Splitting by t7s first or second in the pair gave (+5, +5) and (+1, +3). A consistent sign in four copies of one block is weak evidence, as `00181.c` illustrates below.

**Only these two medians rose.** At pad 0 all seven medians were 81. Neither the mean nor the seven-launch scan flagged any of the 25 comparisons. For the two disputed pairs the peak seven-launch sums were 561 and 560, giving scan statistics of 17 and 12 against a strict threshold of 28.

**The optimized win stands on its own.** At each of 1584 and 3696 on `00129.c --wf-opt -O2`, require the unadjusted median ≤138 **and** strictly below both t4p and t5p. Ties lose. At each pad t7s scored **138 against 139 and 139**. The other voters were t4s and t5s at 141 and t6p at 139. The non-voting t6s also scored 138. Attribution cannot waive the ceiling, turn a tie into a win or pay for a direct loss. [Original decisions][block] · [Frozen guard][guard]

## Proposed two-stage rule

**1. Screen total child faults.** Keep the [frozen schedule][plan]. For each file, mode and pad, take 28 unadjusted child minor-fault counts (`ru_minflt` from `wait4`) per arm. X denotes t7s and Y one control in matching rounds. Exclude the launcher's own rusage. Use t4p, t4s, t5p, t5s and t6p as separate voters. Preserve t6s in slot 6 as a reference. Keep four distinct copies per arm, seven visits each, and 14 pairs per order.

I would send a comparison to attribution if **any** of the following holds. Record which tests fired. This union is my retrospective design, with thresholds taken unchanged from the archives.

| Signal | Trigger | Purpose |
|---|---|---|
| Frozen median | `median(X) > median(Y)`, averaging sorted ranks 14 and 15 in each arm | Retain every existing loss, including +0.5 |
| [Mean][rule] | `D = sum(X − Y) > 14`, so +15 triggers and +14 ties | Catch a sustained increase even if the medians tie |
| [Burst][intermittent] | `4 × max(sum of 7 consecutive X) − sum(Y) > 28` over all 22 nonwrapping windows | Find short runs against the same control's full mean |

An unflagged comparison means only that this screen found no signal. It cannot certify absence of intermittent cost. One flagged comparison suffices for review of a screen. Investigate every flagged pair. Never average across pads, take a majority of controls, require both statistics to agree, select a better block or subtract a position allowance. Run the independent optimized guard on the original data regardless of the referrals.

**2. Account for the excess in each disputed pair.** Tie each launch to its image digest, copy inode, source, position, order and child PID. Join period-one inherited minor-fault events to fork, exec and memory maps for every round. Use fault address, IP, access type, ELF section, symbol and offset. Reconcile this identity **per child** before differencing the paired components.

`child total = pre-exec launcher work + unsampled exec charge + compiler image faults + post-exec stack faults + unresolved faults`

* **Compiler.** Compare ordered instruction fetches, ELF and read-only data, writable data and BSS, preserving repeated faults. Match relocations and account for both added and displaced events. Record the 4 KiB fault page and the file-backed 64 KiB region separately. Count events, including kernel writes to BSS. A new IP or changed first reader alone cannot establish an increase. A reproducible net addition across copies and orders is a compiler regression even if the stack masks it in the total. A real addition on only some launches is evidence of intermittent cost. Keep it open and report its frequency.
* **Launcher.** Identify faults in the old address space. The [position study][position] found one fresh spawn-stack fault per child and an additional glibc `execve` fetch at `+0xe6e00` in 216/216 first children and 0/5,256 later ones. `clone3` shares the launcher's address space before exec. A matched parent read transferred the charge. The **separate** one-count `wait4` excess over perf fits the kernel's argument-page charge at this footprint. It has no sampled IP. At 3168 and 3696 the earlier targets ran 17th of 25 and 20th of 28. Every arm ran first in the singleton screen. This explains the absolute one-count shift between screens and gives **zero relative correction**.
* **Stack.** Require the address to lie in the child’s post-exec stack map, including kernel writes. A high address or a kernel IP alone is insufficient. Report the stack contribution launch by launch. A systematic candidate-induced increase in stack or launcher work still counts against a total-fault objective.
* **Disposition.** A stable fixed addition blocks. A fixed tie with complete launcher or stack accounting and independent untraced evidence against a sustained excess supports “no repeatable extra image fault” for that pair only. Preserve the observed total and the original verdict. Mixed causes, divergent events, missing mappings, unexplained gaps or disagreement between traced and plain evidence stay unresolved. Invalid receipts, lost events, a major fault in either process or a failed child invalidate the affected evidence. Preserve it without replacement. No attribution confers qualification.

## What can be attributed now

The [archived diagnostic launches][events] cover the exact images, eight per arm and pad across four copies. They were acquired separately from the uninstrumented votes, with t7s in a later trace series. Each of the four relevant images had **76 fixed events on 71 distinct 4 KiB pages** every time, comprising 13 direct text, 4 ELF/read-only and 59 BSS events. Each of those launches had two pre-exec events and a gap of one. The following comparison uses the [actual fixed sites][sites], including their order.

| Pad | What changed from control to t7s | Finding |
|---|---|---|
| 3168 | At event 40, `wf_is_macro_defined_src` moved from [`0x6b91d0`][s5] to [`0x6b8c80`][s7a]. The page changed inside `0x6b0000`. | Ordered file-backed regions and BSS addresses match. The IP of a BSS access also moved. |
| 3696 | t4s fetched [`wf_note_late_name_warm` at `0x5823c0`, event 68][s4]. t7s fetched [`wf_type_element` at `0x58fff0`, event 56][s7b]. | One fetch apiece in `0x580000`. The order differs. Removing that one corresponding event from each side aligns the other 75 by section, file region or BSS address, and function. |

The old diagnostics show 7 → 4 and 7 → 5 variable high-address events summed over eight launches. Their redacted addresses and separate acquisitions prevent assigning them to the historical pairs. The later [mapped t7s traces][trace] found 0–2 stack faults after exec and 76 fixed events in all 72 targets at each high pad. They did not co-trace the two different control images with t7s.

**Why the cause is undecidable.** If the common floor is `76 + 2 + 1 = 79`, stack sums of 25 vs 15 and 20 vs 16 reproduce the original totals exactly. Alternatively, on ten or four of the candidate's 80-count launches, replace one stack fault with one intermittent compiler fault. Every recorded count, median, mean and scan stays identical. The observed minima and diagnostics argue against an uncompensated extra fault on every launch. They cannot distinguish these intermittent explanations or prove that either old veto was false.

## Checks the design must survive

**Known regression.** Score t6s as the candidate *only in the positive-control calculation*. Both the median and mean detect the excess. For the two named controls the median went from 79 to 80 in the earlier lists and from 79.5 to 81 in the singleton block.

| D for t6s minus control | 3168 vs t5s | 3696 vs t4s | 3696 vs t5s |
|---|---:|---:|---:|
| Original multi-file block | +34 | +24 | +25 |
| Singleton block | +37 | +38 | +30 |

In the singleton block t6s also exceeds t7s by +27 at 3168 and +34 at 3696. Comparing t6s solely with t6p would hide a regression shared by both relinks.

The [extra fetch][pages] repeats at fixed event 41, with address equal to IP at `wf_warp_inactive_if`, `0x6ced90` and `0x6cf120` respectively. It reaches the additional `0x6c0000` region. Text rises 13 → 14 and total fixed faults 76 → 77. Removing that event aligns the other 76 by region and BSS address. In t7s both the skip routine and `wf_skip_dir_line_end_fast` lie in the `0x6d0000` region already reached by `wf_src_arena_copy_str_cold`. The extra fault disappears. At pad 0 all had 77 fixed faults. Neither archived rule flagged a direct increase there.

[The archived median and mean rules][measured] each caught 32/32 high-pad direct contrasts including t6p, 12/12 optimized +2 contrasts and 6/6 reversed optimized wins. These come from just 2, 3 and 2 overlapping acquisitions. Zero observed block misses has pointwise 95% Wilson upper limits of 65.76%, 56.15% and 65.76%. The smallest reversed win had D = +17. These examples verify direction and mechanics.

**Known disagreements.** In [41a4c0f669][disputes], t6s minus t6p gave the following two results. Both would be referred.

| `-O0` | Median change | D | Fixed events per arm | Separate untraced mean difference, 95% interval |
|---|---:|---:|---:|---|
| `00068.c` at 0 | +1 | +7 | 54 | −0.0095 [−0.0888, +0.0698] |
| `00181.c` at 1056 | 0 | +16 | 25 | 0.0000 [−0.0705, +0.0705] |

These targets ran fourth of 23 and 21st of 29, so neither paid the first-child charge. All 56 traced pair differences reconciled to post-exec stack variation. The first read on `0x432000` changed from the token table to a baked-macro read without adding a fault. Thirty separate untraced blocks per case showed no sustained increase, even though all four original copy sums rose on `00181.c`. This supports a finding of no sustained extra compiler fault for those two selected pairs only. The separate t4p loss on `00181.c` stands.

## Review workload and blind spots

The [held-out A/A series][rule] has 200 five-case screens with identical t7s bytes per pad. The control names denote slots. Exclude **whole** screens A008 and A187 for launcher major faults from the primary analysis. No child had a major fault. Retain all 200 for sensitivity. One complete screen supplies one outcome, even when several of its 25 comparisons flag.

| Screen on unchanged data | Valid comparisons flagged / 4,950 | Valid screens referred / 198 | Rate, 95% Wilson interval | All recorded / 200 |
|---|---:|---:|---|---:|
| Median | 157 | 111 | 56.06% [49.10, 62.79] | 112 |
| Mean | 2 | 2 | 1.01% [0.28, 3.61] | 2 |
| Mean or burst | 3 | 3 | 1.52% [0.52, 4.36] | 3 |
| **Median or mean or burst** | **158** | **111** | **56.06% [49.10, 62.79]** | **112** |

The union refers 139 case instances. A062's mean-only comparison had tied medians and a different case already flagged. A072's burst at D = +14 also had a median alarm. At the two named slots the median flagged 8/198 and 12/198, the other tests zero. D reached at least +10 in 2/198 and at least +4 in 49/198 respectively. These are descriptive comparisons selected after the losses. The earlier 59/100 archive remains separate.

No optimized median exceeded 138 in A/A. The strict win failed at one or both pads in **198/198 valid and 200/200 recorded**. That is a failure to demonstrate improvement. It does not enter the alarm or miss rates. The untraced screens measure referral burden. Without paired causal labels, neither the final two-stage false-veto rate nor its miss rate can be estimated.

**Intermittent damage.** I rescored the [593134b5ec masks][intermittent] with the union above. Add one to k distinct candidate launches of one case. A case escapes if **all five controls** stay quiet there. No other case earns credit. These are ranges of miss percentages across five cases on 198 screens, including cases already flagged before injection.

| k of 28 | Mean, either pattern | Mean or burst, clustered / scattered | Union, clustered / scattered |
|---:|---:|---:|---:|
| 7 | 74.2–81.8 | 27.3–29.2 / 66.6–74.1 | 22.8–29.0 / 59.7–69.9 |
| 14 | 15.2–23.2 | 3.9–6.1 / 13.2–18.9 | 3.2–5.9 / 11.8–18.4 |
| 21 | 0–1.5 | 0–1.0 / 0–1.5 | 0–0.9 / 0–1.3 |
| 28 | 0 | 0 | 0 |

**Conditioning on a quiet baseline** prevents pre-existing alarms from earning credit. With seven scattered faults the union misses **82.15%** [72.73, 89.52] of cases at 3168 (151 screens) and **79.40%** [69.53, 87.36] at 3696 (149). Against the named control alone, misses rise to **91.63%** [85.11, 96.03] vs t5s (190) and **92.99%** [86.78, 96.97] vs t4s (186). Attribution cannot recover an increase that never reaches it.

For a uniform +1, the union misses 0/198 cases at each pad, upper limit 1.90% per case. Individual controls can still miss. At A144, optimized 1584, only t5s catches the shift. Across the two optimized placements eight comparisons in six blocks start at −14 and finish at the +14 mean tie. Estimates assume independent, stable screens on one host. The injections reuse noise, carry no fault addresses and cannot establish rates for changed binaries, a 350-case panel or the 3,536-case gate.

## Smallest confirming experiment, if separately authorized

**Mechanism.** One trace block would give **28 pairs per dispute, 112 children total**. This is the smallest two-pair projection retaining all rounds. Use only the four hash-pinned images and the original launcher and `00162.c -O0` input. Stop if the pins cannot be matched. Preserve the singleton as the first and only file in every fresh launcher. Project slot 5 against 3 at 3168 and 5 against 1 at 3696. Keep the original relative order, copy index and slot identity through seven four-round cycles. Use 16 distinct executable copies, four per image. Keep the path lengths, seven arguments, 12 pointers, 332 string bytes, CPU 2 alone, 4 KiB pages, ASLR 2, original runtime and lock protocol. No warm-up, relink, additional variant or substituted control.

Record unmodified child counts alongside inherited period-one faults with address, IP, fork, exec, maps and loss counters. Check each trace as in stage 2, with no exception removed. Inspect event counts and any changes of first reader for every pair. Keep any additional image fault observed on a subset of launches visible. Distinguish it from stack variation in these **new launches**. One trace block cannot establish a stable uninstrumented effect.

**Repeatability.** My proposed minimum for separating zero from a steady +1 is **five independent untraced blocks** of those same pairs, 560 more children, **672 total** including the trace. Predeclare all six blocks, take a fresh lock and copies for each, and keep every result. Compare copy and order splits. For each pad use the five block means D/28 and a two-sided 97.5% Student interval across blocks (four degrees of freedom, critical value 3.4954). For independent, approximately normal block means this targets 95% simultaneous coverage across the two pads by Bonferroni.

* A fixed addition with the untraced interval wholly above +0.5 corroborates a sustained loss. A traced addition remains a concern even if other terms hide it.
* Equal fixed counts, complete attribution elsewhere and an interval compatible with zero and wholly below +0.5 support no repeatable one-fault excess. Keep the case open for a positive residual, an unexplained nonzero effect, an interval that includes +0.5, zero estimated variance, invalid evidence or disagreement. Report smaller real costs. The midpoint distinguishes two hypotheses and grants no allowance under the issue's total-fault requirement.

**Why five.** This minimum depends on a planning target I chose. I required at least 95% modeled probability of separating the two sides of +0.5 at both pads, whether the true shift at each is 0 or +1. I used the two named [A/A slot differences][contrasts] as empirical noise. Their block standard deviations were 0.1669 and 0.1773 faults per launch. For each pad, convolve its 198-value histogram of D with replacement n times, retaining the sum and sum of squares. For each outcome form the interval above with n−1 degrees of freedom on D/28, then on D/28 + 1. Count an interval reaching the wrong side of +0.5 or having zero width as a failure. Sum the larger of the two failure probabilities at each pad for a conservative bound across pads. At n = 4 those risks are 13.34% and 17.70%. At n = 5 they are 1.46% and 1.78%, leaving a modeled lower bound of 96.76% after rounding. Smaller n also miss the target.

The calculation assumes independent blocks and transferable A/A noise. It sizes the midpoint check alone. It does not ensure a conclusive diagnosis, bound rare faults or reconstruct the stopped children. Report uncertainty at the planned end. No extra block on a near miss, no new qualification, and no need to remeasure the archived positive control or optimized guard for this diagnostic.

## Review and reproducibility

I used the [position record at `17d835408a`][position], [intermittent analysis at `593134b5ec`][intermittent] and [disputes at `41a4c0f669`][disputes]. The three archived offline replays and the [singleton replay][replay] passed. The latter reproduced `STOP block-00`. No live measurements, gate edits, retries or publication.

* [Singleton review][tr] and [position review][pr] — preserve every voter, both orderings, the actual t4s sequence, separate optimized tests, whole-screen exceptions, all-wave mapping checks, the unsampled charge and the limits of historical positives. The launch-position experiment supplies no correction. The later traces cannot certify older events.
* [Dispute review][dr] — the pinned replay already includes all five fixes. It uses the corrected single-shell assignment and parent-report diagnostic, mutates a separate lost-event copy, verifies the original, requires actual byte differences for all ten mutations, and sorts original hexadecimal ELF tuples before rebasing. I checked the corrected replay and its negative tests. The seven cycles of four preserve the original slots. Kernel IPs stay redacted.
* [Sensitivity table](screen-sensitivity.tsv) — my additional offline estimates for the median or mean rule, with and without the burst trigger. They cover both named comparisons, all five cases, subsets with no baseline trigger and all 200 screens as recorded. Rates are fractions. A “quiet” target has no trigger for that rule. The strict win is separate. This union was evaluated after the archive became public.

For each screen and case, use the same binary shift mask for all controls. A case stays quiet only if the shifted median is at most the smallest control median and both sum and window tests pass against the smallest control total. These minima can come from different controls. For a named pair use only that control. Count nonwrapping contiguous masks explicitly. Count all subsets by carrying the last six bits, number selected and increments from the bottom two of the three original bins. The third follows by subtraction. Discard a prefix when the latest seven exceed the window limit. At the end check the shifted middle ranks and the total. Subtract contiguous counts for scattered masks. At 28 there is only one mask.

I checked the component counts against the published tables and independently enumerated all 1,184,040 masks at A022 / 3168 / t5s / k = 7 and 40,116,600 at A000 / 3696 / t4s / k = 14. Respectively 1,067,875 and 21,880,447 escaped the union. Give each screen equal weight. Pointwise 95% intervals use Wilson for the full-mask binary outcome and the [bounded-mean Chernoff construction][iplan] for mask fractions. Masks, controls and rounds add no independent observations.

[issue]: https://github.com/buster14a/buster/issues/7187
[raw]: https://github.com/buster14a/buster-performance/tree/17d835408a81b1615703522ba4b08997b1f7bf2a/docs/measurements/startup-00162-7187-2027-01-01/raw
[block]: https://github.com/buster14a/buster-performance/blob/17d835408a81b1615703522ba4b08997b1f7bf2a/docs/measurements/startup-00162-7187-2027-01-01/checks/block-00.tsv
[guard]: https://github.com/buster14a/buster-performance/blob/17d835408a81b1615703522ba4b08997b1f7bf2a/docs/measurements/startup-00162-7187-2027-01-01/decide.c#L154-L180
[plan]: https://github.com/buster14a/buster-performance/blob/17d835408a81b1615703522ba4b08997b1f7bf2a/docs/measurements/startup-00162-7187-2027-01-01/PLAN.md
[rule]: https://github.com/buster14a/buster-performance/blob/17d835408a81b1615703522ba4b08997b1f7bf2a/docs/measurements/startup-position-7187-2027-01-01/RULE.md
[intermittent]: https://github.com/buster14a/buster-performance/blob/593134b5ec378870046b84b6fc58421f652b8cd7/docs/measurements/intermittent-7187-2027-01-02/README.md
[position]: https://github.com/buster14a/buster-performance/blob/17d835408a81b1615703522ba4b08997b1f7bf2a/docs/measurements/startup-position-7187-2027-01-01/README.md
[trace]: https://github.com/buster14a/buster-performance/blob/17d835408a81b1615703522ba4b08997b1f7bf2a/docs/measurements/startup-position-7187-2027-01-01/trace/REPORT.md
[events]: https://github.com/buster14a/buster-performance/blob/17d835408a81b1615703522ba4b08997b1f7bf2a/docs/measurements/startup-00162-7187-2027-01-01/events.tsv
[sites]: https://github.com/buster14a/buster-performance/blob/17d835408a81b1615703522ba4b08997b1f7bf2a/docs/measurements/startup-00162-7187-2027-01-01/sites.tsv
[s4]: https://github.com/buster14a/buster-performance/blob/17d835408a81b1615703522ba4b08997b1f7bf2a/docs/measurements/startup-00162-7187-2027-01-01/sites.tsv#L451
[s5]: https://github.com/buster14a/buster-performance/blob/17d835408a81b1615703522ba4b08997b1f7bf2a/docs/measurements/startup-00162-7187-2027-01-01/sites.tsv#L805
[s7a]: https://github.com/buster14a/buster-performance/blob/17d835408a81b1615703522ba4b08997b1f7bf2a/docs/measurements/startup-00162-7187-2027-01-01/sites.tsv#L1496
[s7b]: https://github.com/buster14a/buster-performance/blob/17d835408a81b1615703522ba4b08997b1f7bf2a/docs/measurements/startup-00162-7187-2027-01-01/sites.tsv#L1588
[pages]: https://github.com/buster14a/buster-performance/blob/17d835408a81b1615703522ba4b08997b1f7bf2a/docs/measurements/startup-00162-7187-2027-01-01/PAGES.md
[measured]: https://github.com/buster14a/buster-performance/blob/17d835408a81b1615703522ba4b08997b1f7bf2a/docs/measurements/startup-position-7187-2027-01-01/tables/measured.tsv
[disputes]: https://github.com/buster14a/buster-performance/blob/41a4c0f669e378013720a720df79736debb5760d/docs/measurements/startup-disputes-7187-2027-01-02/README.md
[contrasts]: https://github.com/buster14a/buster-performance/blob/17d835408a81b1615703522ba4b08997b1f7bf2a/docs/measurements/startup-position-7187-2027-01-01/tables/contrasts.tsv
[replay]: https://github.com/buster14a/buster-performance/blob/17d835408a81b1615703522ba4b08997b1f7bf2a/docs/measurements/startup-00162-7187-2027-01-01/REPLAY.md
[pr]: https://github.com/buster14a/buster-performance/blob/17d835408a81b1615703522ba4b08997b1f7bf2a/docs/measurements/startup-position-7187-2027-01-01/REVIEW.md
[tr]: https://github.com/buster14a/buster-performance/blob/17d835408a81b1615703522ba4b08997b1f7bf2a/docs/measurements/startup-00162-7187-2027-01-01/REVIEW.md
[dr]: https://github.com/buster14a/buster-performance/blob/41a4c0f669e378013720a720df79736debb5760d/docs/measurements/startup-disputes-7187-2027-01-02/REVIEW.md
[iplan]: https://github.com/buster14a/buster-performance/blob/593134b5ec378870046b84b6fc58421f652b8cd7/docs/measurements/intermittent-7187-2027-01-02/PLAN.md
