# The linker comparison in half the time or less

`wf_bench --linker` ([guide](https://github.com/buster14a/buster/blob/main/docs/commands/linker-comparison.md)) took about 100 minutes
of the 9700X for one change to `buster-ld`, in 60 to 126 holds of its lock. On 2026-12-28 the linker comparisons waited and ran for 650
minutes each at the median ([the line's record](../wf-bench-line-2026-12-28/README.md)). This record has what the faster one is
built on.

| | Before | Now |
| --- | --- | --- |
| Sleep before each link | 4 or 8 ms | none |
| Relinks that count of a daemon that patches | 5 | 15 |
| Time of a row in a hold | 20 s, 60 s for the 14 rows that scatter most | 5 s, 15 s |
| Looks | after 4 and 8 holds | after 5, 8, 11, 14, 17 and 20 |
| Interval | 95% for one look | a fifth wider |

## The sleep before a link

`pause/pause.c` links in four ways by turns, in the same hold and with the tool's own copies, order and files: with the sleep, at once,
with a sleep of 1 ms, and after 1 ms of a busy core. Two holds of the 9700X, 2026-12-28 (`small.txt.xz`, `big.txt`; `sum.py` makes the
table). *Error* is the standard error of a row's ratio after 20 s of timing.

| Row | Rounds | A round takes, slept → at once | A round scatters | Error after 20 s |
| --- | ---: | ---: | ---: | ---: |
| `hello_pie-one` | 330 | 73.0 → 6.6 ms | 8.6 → 2.5% | 0.517 → 0.046% |
| `hello_pie-default` | 280 | 80.0 → 9.7 ms | 6.6 → 8.2% | 0.415 → 0.180% |
| `synth_o-default` | 28 | 422 → 290 ms | 7.5 → 5.4% | 1.08 → 0.65% |
| `synthcpp_o-default` | 44 | 303 → 182 ms | 8.0 → 9.3% | 0.99 → 0.88% |

The two big rows have few rounds, so their scatter is known to a fifth at best. The shorter rounds are certain. Neither 1 ms of sleep nor
of a busy core was better than nothing in any row, but for `hello_pie-one`'s scatter (1.8% to 1.9%), which the time costs again.

A link right behind another is faster than one behind a sleep: 0.37 and not 0.48 ms for `hello_pie-one`. So times in reports from before
and after this change don't compare. Ratios do.

## More relinks of one daemon

`draws/corr.py` takes the five relinks of 157,000 daemons from seven earlier comparisons. For an edit that the daemon patches, two relinks of one
daemon share 1% to 13% of their variance, mostly 5% to 8%. So ten more relinks, which take 0.13 to 0.34 ms each, cut a daemon's variance
to about half, for a quarter more time: most of a round is starting its four daemons. A relink that links in full takes 20 to 50 ms and
keeps its five.

## Short cells and more looks

The holds of a row differ by hardly more than their rounds explain (1.11 times the variance over all rows). So the same time in more
holds says more, and more looks end a row that is decided early.

`draws/sim.c` draws whole comparisons from recorded cells and judges them with the tool's own functions. It is built against the
tool's sources (`clang -O2 -march=native -I src/buster/tools/dev sim.c -lm`), once with those of `9662e1a38` and once with the new ones.
The samples are those of seven comparisons (`pool.txt`): five of real changes, whose rows are moved to a ratio of 1, and two
qualifications of equal builds. They are in [linker-mold-fixes-6363](../linker-mold-fixes-6363-2026-12-27) and
[linker-sampling-6269](../linker-sampling-6269-2026-12-25). The new rules were first tried on them too, with `BUSTER_LINKER_PATCH_WAYS` 3, since
those daemons relinked five times (`rows.md`, before the corrections below). The numbers below have the new rules' own samples.

**What a draw keeps together.** It takes whole holds of a row at random, with replacement, out of those that were recorded. From a hold it takes
whole blocks that followed each other, as many as fit into the cell. So rounds that share copies of the executables or sets of
files stay together, and so do the four daemons of a round. A daemon is one number before anything is drawn, so its relinks never count
one by one. What a hold does to all of its rounds stays in them. It leaves out what rows of the same hold have in common, and a drift from hold
to hold within one comparison.

**What makes the builds equal.** For two equal builds either could have been main. So each drawn hold swaps them or doesn't, by chance. Their difference
is none then, however skewed a row's samples are, and nothing has to be moved. (The rows of real changes are moved to a ratio of 1 first.)

**How many.** 4,000 comparisons for each row and each slowdown, in 40 groups of 100. For each group the row's holds themselves are drawn
again first, so that the ranges, the 95% of the groups, show their small number too.

**Two mistakes on the way,** whose numbers are in the discussion of buster#6709. The first version didn't make the drawn holds equal again, and took their
chance mean for a real difference between the builds. The second moved that mean to none. But a hold's mean and a row's trimmed mean have different
middles where the rounds are skewed, and so `synth_g-one`, with four rounds a hold, seemed to pass a head 1% slower in 8.2%.

**Checked with known answers** (`known.sh`, `known.txt`): made-up samples with noise, outliers and holds that favour a build. From pools of 5 to 24 holds
the simulation gives a pass rate for a head 1% slower of 1.7% to 2.6% where 2.3% and 2.5% are true, for equal builds 98.2% to 100% where 100% is
true, and it finds 1.5% in 73% to 83% where 87% and 81% are true. So few holds make it a bit pessimistic, but for the false passes, which it can give
0.7 points too low.

## Three real comparisons with the new rules

On the 9700X on December 28 and 29, 2026, with the wf_bench of buster#6709 (`76da16cf5`), beside other sessions' comparisons. The reports
are complete.

| | Rows | What came out | Machine | From sending to the end |
| --- | ---: | --- | ---: | ---: |
| [Two equal builds](real/equal.md) | 35 | **all 35 within 1%**: 23 at the first look, 9 at the second, 2 at the third and 1 at the fourth | 2,435 s in 30 holds | 202 min |
| [Links 25 µs slower](real/slower-links.md) (1.5% to 2.6%) | 3 | all 3 over 1%, at the first look | 63 s in 5 | 16 min |
| [Relinks 5 µs slower](real/slower-relinks.md) (1.5% to 1.8%) | 3 | 2 over 1%, 1 undecided after 20 holds: 1.014 [1.009, 1.018] | 667 s in 20 | 79 min |

The planted delays read as they should: 1.018, 1.026 and 1.016 for 1.019, 1.026 and 1.015, and for the relinks 1.016, 1.017 and 1.014 for
1.017, 1.018 and 1.015.

## Before and now

`before.log` has main's rules and the seven older comparisons' samples, 24 to 48 holds a row. `now.log` has the new rules and the samples of the three
real ones above, 5 to 28 holds a row (`one.py before.log now.log` makes [`now.md`](draws/now.md), with all rows).

| Mean of the 35 rows | Before | Now |
| --- | ---: | ---: |
| Time for equal builds | 106 min [103, 109] | 41 min [39, 44] |
| Equal builds: pass | 98.7% [98.1, 99.5] | 99.4% [98.6, 99.9] |
| 1% slower: pass | 1.4% [1.1, 1.8] | 1.3% [0.9, 1.9] |
| 1% slower: pass, the worst row | 5.1% `synthcpp_o-one` | 4.5% `synth_o-one` |
| 1.5% slower: pass | 0.00% [0, 0.03] | 0.01% [0, 0.11] |
| 1.5% slower: over 1% | 77.8% [75.4, 80.1] | 81.8% [78.1, 85.6] |
| 2% slower: over 1% | 98.7% [97.7, 99.5] | 99.3% [98.4, 99.9] |
| Equal builds: all 35 rows pass, if independent | 63% [48, 83] | 81% [58, 95] |
| Comparisons of equal builds that pass, an hour of the machine | 0.36 [0.26, 0.47] | 1.17 [0.80, 1.42] |

- **In 40% of the time it's as strict as before, and as sharp or sharper.** Three times as many comparisons of equal builds pass in an hour of the machine.
- **The simulated time is the real one's:** 41 minutes against 40.6.
- **The weak rows** are `synthcpp_o-default`, which stays undecided in 7.6% and finds 1.5% in 35%, and `grown-synth_o` with 4.3% and 54%.

**The width.** The first version of this change had intervals a tenth wider. The mean row then passed a head 1% slower more often than before, on the same
old samples (`draws/widths.txt`). A fifth is a number that fits these samples, and no bound for all looks that holds by itself.
