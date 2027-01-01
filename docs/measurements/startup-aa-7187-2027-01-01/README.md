# Identical t7s copies lost at least one comparison in 59 of 100 screens

**59% of complete screens had a higher candidate median somewhere among the 25 comparisons** (95% Wilson interval **49.2%–68.1%**). Every increase came from `00162.c` at `-O0`. In a separate experiment, putting that file first raised its median by **one minor fault** at each pad. The [previous rejection](../startup-00162-7187-2027-01-01/README.md) stands.

[Issue](https://github.com/buster14a/buster/issues/7187#issuecomment-8290285145) · [Precommit](https://github.com/buster14a/buster-performance/blob/450686d5405f6968c30175d88d2409a7bd706789/docs/measurements/startup-aa-7187-2027-01-01/PLAN.md) · [Frozen recorder](https://github.com/buster14a/buster-performance/commit/07cc637458b45e870dc9d80c87cde088d60a8177) · [Raw records](https://github.com/buster14a/buster-performance/tree/8a53019177bca4fbe7ad97b706f8a792ae60ae97/docs/measurements/startup-aa-7187-2027-01-01/records) · [Independent Neon report](NEON.md) · [Replay](REPLAY.md) · [Review](REVIEW.md)

## What failed

Each screen used the same placement-specific t7s bytes for the candidate, the five controls and the non-voting reference. The names below identify rotation slots. Every cell compares medians of **28 fresh children**. A higher candidate median, even by half a fault, gives that control a veto. The last column counts a block only once per row.

| File and mode | Pad | vs t4p | vs t4s | vs t5p | vs t5s | vs t6p | Blocks with any increase |
|---|---:|---:|---:|---:|---:|---:|---:|
| 00162.c, -O0 | 0 | 6 | 7 | 4 | 6 | 6 | 25/100 |
| 00162.c, -O0 | 3168 | 9 | 7 | 4 | 4 | 10 | 26/100 |
| 00162.c, -O0 | 3696 | 11 | 5 | 7 | 5 | 6 | 31/100 |
| 00129.c, --wf-opt -O2 | 1584 | 0 | 0 | 0 | 0 | 0 | 0/100 |
| 00129.c, --wf-opt -O2 | 3696 | 0 | 0 | 0 | 0 | 0 | 0/100 |

[97 of the 2,500 differences](tables/differences.tsv) were positive. **57 were +0.5 and 40 were +1.** The same candidate is compared five times. Of the [100 blocks](tables/blocks.tsv), 41 had no losses, 39 lost on one case, 17 on two and 3 on three. Nine lost at both high pads. The confidence interval uses the 100 block decisions. The pad 0 [non-voting comparison](tables/cells.tsv) with t6s was higher 3 times, tied 89 times and lower 8 times.

For example, in [A000 at pad 0](records/A000/00-s0-0.log.xz) the first control had 80 and 81 at ranks 14 and 15, against 81 and 81 for the candidate. That gives **81 − 80.5 = +0.5** from the same executable. The [rank table](tables/ranks.tsv) retains the endpoints, both middle observations and four copy medians. Repeated launches of identical bytes can straddle the decision boundary. This does not identify the cause of the two historical losses.

### The optimized strict win is a separate requirement

The [original rule](../startup-00162-7187-2027-01-01/PLAN.md) additionally requires the optimized median to be at most 138 **and strictly below both original private slots at each pad**. Tying the lower private slot survives the higher-median test but misses this win.

| Event anywhere in a screen | Blocks | 95% Wilson interval |
|---|---:|---:|
| Higher than at least one of five controls | 59/100 | 49.2%–68.1% |
| Above the optimized ceiling of 138 | 0/100 | 0%–3.7% |
| Missed the strict optimized win | 100/100 | 96.3%–100% |
| Full original stop, either rule | 100/100 | 96.3%–100% |

At 1584 the candidate tied the lower private slot in 99 blocks and won in A033. At 3696 it tied in all 100. There was **no optimized increase**. The all-stop result follows from requiring a win against copies with no built-in advantage. In the previous experiment t7s led the private builds by one fault at both optimized pads.

## First versus later in the input list

30 other locked blocks compared the same t7s copy and target path in each matched round. **F** moves `00162.c` to the front by swapping it with the first file. **L** uses the original direct list. **S** runs the file alone. Each block gives three medians of 28 launches per pad. The estimates below are medians of within-block differences. Tests use the signs of those differences, omitting ties.

| Pad | L position | F − L | Higher / tied / lower | Exact two-sided p | S − F | S − L |
|---:|---:|---:|---:|---:|---:|---:|
| 0 | 17 of 23 | +1 | 30 / 0 / 0 | 1.86 × 10⁻⁹ | 0 | +1 |
| 3168 | 17 of 25 | +1 | 29 / 1 / 0 | 3.73 × 10⁻⁹ | 0 | +1 |
| 3696 | 20 of 28 | +1 | 29 / 1 / 0 | 3.73 × 10⁻⁹ | 0 | +1 |

All three clear the precommitted 0.05/3 threshold. The [paired medians](tables/pairs.tsv), [sign tests](tables/effects.tsv) and [six starting orders](tables/strata.tsv) point to first position as the source of the absolute shift in these lists. At pad 3168, for example, the 840 F launches gave 298, 458 and 84 observations at 79, 80 and 81. L gave 279, 459 and 102 at 78, 79 and 80. S gave 293, 453 and 94 at 79, 80 and 81. [All distributions](tables/distributions.tsv) include the tails. A zero median S − F leaves room for smaller distributional differences.

The launcher starts one child per input. Its `wait4` count includes work before `exec`. These data cannot locate the extra fault, say whether position two suffices, or separate every possible predecessor effect. All arms in the A/A screens ran first. **No offset was applied.**

## Scope and next step

Keep t7s stopped. Before spending another run on link order, **trace the same t7s child first and later in a fixed list**, separating pre-exec faults, fixed image faults and randomized mappings. Include position two to learn whether one prior spawn suffices. Then use the archived blocks to assess proposed decision rules offline against both identical copies and known one-page regressions. Agree on an acceptable whole-screen false-veto rate and detection power before proposing any gate change.

The [chronology](tables/chronology.tsv) shows 31/50 and 28/50 vetoes in the two halves. These are separately acquired blocks on one Ryzen 7 9700X in one session. The interval assumes independent blocks with a stable probability under those conditions. It cannot give the probability that a particular earlier rejection was false, or predict a larger screen. Only this A/A calibration and its position diagnostic ran. No production edits, changes to gates, qualification retries, 350-case decisions or timing sweeps. The #6915 hold remains.

---
Agent session: 6b380ca8-81d0-83ed-b9a0-2cf2d7f2306b (Codex thread ID, no private share URL exposed)
Model: OpenAI / gpt-6.3-astra

Agent session: mcp:740564d0-da13-4ede-8b6e-9519ab64bbf9 (T3 thread ID, private URL withheld)
Model: Google Antigravity / gemini-4-neon (thought_level=xhigh)
