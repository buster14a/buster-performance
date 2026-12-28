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
[linker-sampling-6269](../linker-sampling-6269-2026-12-25). For the new rules `BUSTER_LINKER_PATCH_WAYS` was set to 3, since those
daemons relinked five times.

**What a draw keeps together.** It takes whole holds of a row at random, with replacement, out of that row's 24 to 48. From a hold it takes
whole blocks that followed each other, as many as fit into the shorter cell. So rounds that share copies of the executables or sets of
files stay together, and so do the four daemons of a round. A daemon is one number before anything is drawn, so its relinks never count
one by one. What a hold does to all of its rounds stays in them.

**What it leaves out.** What rows of the same hold have in common, a drift from hold to hold within one comparison, and that there is no
sleep and that a daemon relinks 15 times now.

**How many.** 4,000 comparisons for each row, each slowdown and each set of rules. In 40 groups of 100, and for each group the row's
cells themselves are drawn again first, the same ones for both sets of rules. The ranges below are the 95% of those 40 groups. So they
show the small number of recorded holds too, which matters more than the number of draws. `rows.py old.log new.log` makes the tables, and
[`draws/rows.md`](draws/rows.md) has all 35 rows.

| Mean of the 35 rows | Before | Now, with the old scatter | Difference |
| --- | ---: | ---: | ---: |
| Time for equal builds | 104 min | 55 min | -49 [-52, -46] |
| Equal builds: pass | 99.0% | 97.2% | -1.8 [-2.8, 0.3] |
| 1% slower: pass | 2.9% | 2.2% | -0.7 [-1.4, 0.3] |
| 1% slower: over / undecided | 2.1% / 95.0% | 1.7% / 96.1% | |
| 1.5% slower: pass | 0.01% | 0.02% | 0.01 [-0.03, 0.17] |
| 1.5% slower: over / undecided | 74.7% / 25.3% | 58.5% / 41.5% | -16 [-19, -12] / +16 |
| 2% slower: pass | 0 of 140,000 | 0 of 140,000 | |
| 2% slower: over / undecided | 98.0% / 2.0% | 95.9% / 4.1% | -2.1 [-4.1, -0.6] / +2.1 |
| 1% slower: pass, the worst row | 9.8% `synthcpp_o-one` | 5.0% `fde-buster_self` | |
| Equal builds: all 35 rows pass, if they are independent | 68% | 35% | -33 [-58, 10] |

*Undecided* is no pass: the command fails and names the row. *Over* is a verdict of its own, that the head is more than 1% slower.

So the new rules let a slower head pass no more often. With the old scatter they pay for the shorter time with rows that stay undecided:
a third of all comparisons of equal builds would pass, and not two thirds. Only the smaller scatter can make up for that, and only
real comparisons show whether it does.

**The width.** The first version of this change had intervals a tenth wider. The mean row then passed a head 1% slower in 2.8%, and in 1.9%
before (1,000 to 2,000 draws a row, of the cells as they are). With a fifth it is 1.7% (`draws/widths.txt`). It's a number that fits these samples, and no bound for all looks
that holds by itself.
