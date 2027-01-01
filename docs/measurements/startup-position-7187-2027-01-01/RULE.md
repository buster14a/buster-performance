# How often the proposed comparison is wrong

The [plan](PLAN.md) and [recorder freeze](https://github.com/buster14a/buster-performance/commit/ec40d73caff9331587772cf14a957fea3ccdb47e) preceded the new holdout. The [previous 100 screens](../startup-aa-7187-2027-01-01/README.md) were already public. The new data come from 200 separate lock acquisitions using only byte-identical t7s copies at a given pad. There is no live decision step. The [analyzer](offline.c) scores the saved streams after acquisition.

## One screen, one outcome

Each new block had 980 children. Each of five cases ran 28 rounds in the original seven-slot rotation, four fresh files per slot and case. The names are slots. The candidate (5) competes with each of 0–4. Slot 6 never votes. The first three cases use `00162.c -O0` at 0, 3168 and 3696. The last two use `00129.c --wf-opt -O2` at 1584 and 3696. All are singleton lists across all roles.

* **Old comparison.** Veto if the candidate median exceeds a control median. Average ranks 14 and 15 separately in each slot.
* **Proposed comparison.** Sum the 28 matched candidate minus control counts. Veto for at least 15. A total of 14 ties the half-fault threshold. With equal sample sizes this is also a difference of means. A full additional fault every time would add 28 to the total. The cutoff is the midpoint between zero and that target. The test changes the quantity being assessed. It can miss intermittent costs and can react to an outlier.
* **Screen.** Either method rejects on any of its 25 comparisons. Count each screen once. Shared observations prevent treating 25 votes as 25 trials.
* **Optimized guard.** Separately require the original optimized medians to be at most 138 and strictly below both private slots (0 and 2) at each pad. The comparison proposal leaves this requirement alone.

## Held-out false rejections

The precommit required zero major faults. All 196,000 A/A children completed without one. The two [exceptions](tables/exceptions.tsv) are **launcher** major faults, one in [A008](records/A008) (pad 3696, round 14, slot in launch order 1, t4p) and one in [A187](records/A187) (3168, round 2, order slot 5, t7s). Indices are zero-based. The first strict read stopped on A008. The [offline reader change](exceptions.patch) exposes those self counts and verifies the totals. Any child major fault still invalidates input. The original acquisition, its logs and the threshold are unchanged. Only the seven-slot holdout reader records launcher exceptions. The archive, position test and parent-read test still require zero launcher major faults. The [screen ledger](tables/blocks.tsv) marks each affected block with `invalid=1`. The flag is separate from the two offline decisions.

**The planned 200 clean screens were not achieved.** The protocol-valid analysis excludes both whole screens and conditions on the remaining 198. No replacement was run. The all-record row is a sensitivity check on the fixed 200. A008 had no veto. A187 had only an old-rule veto.

| A/A sample | Old higher-median veto | Proposed mean veto |
|---|---:|---:|
| Held out, protocol valid | 111/198 · 56.06% [49.10, 62.79] | 2/198 · 1.01% [0.28, 3.61] |
| Held out, all as recorded | 112/200 · 56.00% [49.07, 62.70] | 2/200 · 1.00% [0.27, 3.57] |
| If both exceptions reject | 113/200 · 56.50% [49.57, 63.18] | 4/200 · 2.00% [0.78, 5.03] |
| Earlier A000–A049 | 31/50 · 62.00% [48.15, 74.14] | 1/50 · 2.00% [0.35, 10.50] |
| Earlier A050–A099 | 28/50 · 56.00% [42.31, 68.84] | 1/50 · 2.00% [0.35, 10.50] |

[Risks and bounds](tables/rates.tsv) · [Earlier risks](tables/archive/rates.tsv) · [All 5,000 new contrasts](tables/contrasts.tsv) · [Chronology in tens](tables/paired.tsv)

Among the 198, 87 screens triggered neither method, 109 only the old method, none only the proposed method and two both. The new flags were at 3696 on `00162.c` against t5p (A055) and 1584 on `00129.c` against t5s (A062). Both totals were +15. The second comparison tied on medians. A062's old veto came from a different case. The archive also has four mean-only flags on comparisons with tied medians (A002 and A094). The absence of a mean-only screen does not imply the old test caught every comparison that the proposed test flagged.

No optimized median exceeded 138. All 198 missed the required strict win (98.10–100%), as did all 200 with the exceptions included (98.12–100%). Consequently the **combined** stop rates under both methods were 198/198 and 200/200 respectively. An identical copy has no built-in advantage. A failed demand for improvement is a different outcome from evidence of regression.

## Why the comparisons behave differently

The [complete distributions](tables/noise.tsv) cover 39,200 children in each new case, all seven slots included. Each case occupied just three adjacent counts. From the minimum upward, the direct counts pooled by distance from the case minimum split 33.75%, 54.69%, 11.56%. The optimized split was 21.49%, 54.51%, 24.00%. The low bin is closer to half the observations at `-O0`, so a sample of 28 more often puts a middle rank there. The optimized counts have slightly larger sample variance (0.453–0.456 vs 0.400–0.406), yet their medians are steadier. Treat the choice between the two statistics as workload-dependent.

## Measured regressions

The [historical reader](historical.h) uses the [twelve original raw streams](history.sha256). It never compares a launch in one run to a launch in another. No rule is selected on these outcomes. These are known, selected examples. One block contributes all its pads, copies and controls together. A block with a missed contrast counts once even if other contrasts catch the same regression.

| Positive controls and direction | Flagged pairs, both methods | Range of observed mean excess | Blocks with any missed contrast, both methods (95% interval) |
|---|---:|---:|---:|
| `00162.c` direct, +1 at both high pads | 32/32 | 0.786–1.357 | 0/2 [0%, 65.76%] |
| `00129.c` optimized, +2 at 1584 and 3696 | 12/12 | 1.679–2.214 | 0/3 [0%, 56.15%] |
| `00129.c` optimized, reversed one-fault win | 6/6 | 0.607–1.214 | 0/2 [0%, 65.76%] |

The same intervals apply to complete misses because neither method missed even one historical pair. The two direct acquisitions are [the multi-file panel](../relink-qualification-7187-2027-01-01/) and [the singleton panel](../startup-00162-7187-2027-01-01/). Each compares t6p and t6s to all four originals. At pad 0, where the [skip entry](../startup-00162-7187-2027-01-01/PAGES.md) faults for all of them, neither method flagged any of 16 contrasts in this direction. This negative control is one-sided. All 16 measured differences of means were nonpositive. The two optimized pairs t5s−t5p and t4s−t4p come from [directive sharing](../directive-helpers-7187-2027-01-01/), [its relink](../startup-00129-7187-2027-01-01/) and the singleton panel. The reverse check compares t5p to t6s in the latter two and to t7s in the singleton panel. It is an additional sensitivity check. The singleton block is shared across rows. Do not pool the denominators.

[Per-pair counts](tables/measured.tsv) · [By acquisition](tables/measured-blocks.tsv) · [Miss intervals](tables/measured-risk.tsv)

## Conditional detection under identical-build noise

On each eligible A/A screen, add one to all 28 candidate counts in **only the named case**, evaluating each case separately. Test the affected case alone. A miss means all five contrasts fail to flag it. Also measure whether at least one of the five misses, relevant to a loss visible against only one particular control. The synthetic calculation preserves the covariance across controls. It assumes fixed additive damage and unchanged noise.

| Input | Pad | Old missed cases | Proposed missed cases | Proposed screens missing at least one comparison |
|---|---:|---:|---:|---:|
| 00162.c | 0 | 3/198 | 0/198 | 0/198 |
| 00162.c | 3168 | 2/198 | 0/198 | 2/198 |
| 00162.c | 3696 | 4/198 | 0/198 | 0/198 |
| 00129.c | 1584 | 1/198 | 0/198 | 4/198 |
| 00129.c | 3696 | 0/198 | 0/198 | 4/198 |

For 0, 1, 2, 3 and 4 events out of 198, the respective 95% Wilson intervals in percent are [0, 1.90], [0.09, 2.80], [0.28, 3.61], [0.52, 4.36] and [0.79, 5.08]. At +2 both methods caught every optimized contrast at each pad. The all-record proposed case miss counts were also 0/200 at each shift and pad [0%, 1.88%]. [Valid screens](tables/clean-case-risk.tsv) · [All screens](tables/case-risk.tsv) · [Archive](tables/archive/case-risk.tsv)

**One-control sensitivity matters.** A144 at optimized 1584 illustrates the risk. Four controls miss the +1 shift. Only t5s catches it. Across the two optimized placements eight comparisons in six blocks start at −14 and land exactly at +14, which is not a veto. The narrowest measured positive (t5p−t6s, optimized 3696 in startup-00129) had sum +17, just three counts above the tie. An increase on fewer than half the launches could escape the proposed test even with very little noise. Heavy tails could also make its false-veto rate worse.

The valid rows omit both exception blocks for every case to preserve whole screens. Even assigning a miss to both excluded blocks gives at most 2/200 for the proposed uniform-shift case miss in any one scenario (1.00%, Wilson 0.27–3.57%). This is a sensitivity bound on the incomplete sample. The actual recorded shifts caught all five controls in both exception blocks.

These are pointwise intervals over whole blocks, with independent locks, fresh children and distinct executable copies. They assume stable independent block outcomes. Serial dependence or a change in the host, runtime, compiler, positions or screen size could change the rates. The historical blocks differ in context and were chosen because the mechanisms are known. Their intervals show how little replication there is. A zero observed miss rate does not establish a safe bound for arbitrary regressions. The five-case estimate cannot be extrapolated to a 350- or 3,536-case gate. All fresh blocks came from one session on the same Ryzen 7 9700X, Linux 6.18.50-2-lts and glibc 2.44, from 22:13:52 to 22:27:02 UTC on 1 January 2027. The trace used separate interleaved lock holds.

---
Agent session: 6b382279-9e9c-83eb-b889-15293a283061 (Codex thread ID, no private share URL exposed)<br>
Model: OpenAI / GPT-6

Agent session: mcp:196ce2b5-61cf-4a25-8bb8-2cbfd5e0c176 (T3 thread ID, private URL withheld)<br>
Model: Google Antigravity / gemini-4-neon (thought_level=xhigh)
