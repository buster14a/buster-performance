# The two apparent increases did not persist

In 30 new paired blocks on the Ryzen 7 9700X, the shared executable had eight fewer child minor faults in 840 pairs on `00068.c` and exactly the same total on `00181.c`. Both intervals exclude an increase of half a fault. These are counts from uninstrumented launches. Only the trace can locate the faults.

[Plan fixed before measurement](https://github.com/buster14a/buster-performance/commit/2399efe95d34ec3eb0ec89e858f3e6a8751f61f6) · [Raw receipts](records) · [Holds](holds) · [All pairs](tables/pairs.tsv) · [Block decisions](tables/blocks.tsv) · [Middle ranks](tables/ranks.tsv) · [Breakdowns](tables/strata.tsv) · [Replay](REPLAY.md)

## Original observations

The two rules answer different questions. On each file and pad, the original rule compares the mean of sorted ranks 14 and 15 on each side. The [offline rule](../startup-position-7187-2027-01-01/RULE.md) flags a total increase of 15 or more in the same 28 comparisons. Deltas below are t6s minus t6p. They concern one control each. Other controls in the original screen retain their own decisions.

| File, pad | Child counts | t6p frequencies | t6s frequencies | Median t6p → t6s | Sum t6p → t6s | Flag |
|---|---|---|---|---:|---:|---|
| [00068.c, 0](../relink-qualification-7187-2027-01-01/raw/00-f0-0.log) | 56, 57, 58 | 15, 8, 5 | 6, 19, 3 | 56 → 57 | 1,586 → 1,593 | Median |
| [00181.c, 1056](../relink-qualification-7187-2027-01-01/raw/00-f0-1056.log) | 27, 28, 29 | 12, 15, 1 | 4, 15, 9 | 28 → 28 | 773 → 789 | Mean |

* On `00068.c`, the 15th private observation was still at the floor. Both shared middle observations were one higher. The extra 11 middle counts and two fewer high counts gave **+7/28**. Per-copy sums changed by +3, +5, +2 and −3.
* On `00181.c`, the two middle ranks were 28 on both sides. There were eight fewer 27s and eight more 29s on the shared side. That gave **+16/28**. The four copy deltas were +1, +5, +4 and +6. The change was +7 when private ran earlier and +9 when shared ran earlier. Agreement in sign in this one block did not carry over to the repeated blocks.

## Untraced check

The [recorder](pair.patch) kept the full 23- and 29-child lists, one-based positions 4 and 21, paths of equal length and the original 28 copy and slot assignments. It projected the original six arms onto 4 and 5, so the two programs ran 14 times in each order. Every block used a fresh lock and 16 distinct executable files with seven visits to each. In each round the pad-0 pair preceded the 1056 pair. There was no decision between blocks. The 30 holds spanned 07:31:36–07:32:08 UTC on 2 January 2027, Linux 6.18.50-2-lts, glibc 2.44, CPU 2 alone, SMT sibling offline, 4 KiB pages and ASLR 2. All 3,360 launchers and 87,360 children completed with zero major faults. No blocks were replaced.

| File, pad | t6p sum | t6s sum | Mean difference [95% CI] | Block sums, min to max Δ | Higher median | Mean above +0.5 |
|---|---:|---:|---:|---:|---:|---:|
| 00068.c, 0 | 47,692 | 47,684 | −0.0095 [−0.0888, +0.0698] | −11 to +9 | 4/30 | 0/30 |
| 00181.c, 1056 | 23,337 | 23,337 | 0.0000 [−0.0705, +0.0705] | −12 to +14 | 3/30 | 0/30 |

The [summary](tables/summary.tsv) uses one paired mean difference per hold and a two-sided Student interval over those 30 values, with 29 degrees of freedom. Adjacent holds can be correlated. The interval describes this short run under the same conditions. The two cases were selected for disagreement, so these fractions cannot estimate the error rate of an entire screen.

Both directions of order and all four copy numbers remain visible in [strata.tsv](tables/strata.tsv). Its low, middle and high columns use the three counts in the first table. With private first, the 420 new pairs summed to +3 and +16 respectively. With shared first, they summed to −11 and −16. One `00181.c` block, B029, reached exactly +14 and did not trip the strict mean test. None of the 30 untraced blocks is a qualification attempt.
