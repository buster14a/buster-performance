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
| Interval | 95% for one look | a tenth wider |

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
tool's sources (`clang -O2 -march=native -I src/buster/tools/dev sim.c -lm`). The samples are those of seven comparisons (`pool.txt`):
five of real changes, whose rows are moved to a ratio of 1, and two qualifications of equal builds. They are in
[linker-mold-fixes-6363](../linker-mold-fixes-6363-2026-12-27) and [linker-sampling-6269](../linker-sampling-6269-2026-12-25). For the new
rules `BUSTER_LINKER_PATCH_WAYS` was set to 3, since those daemons relinked five times. 2,000 draws a row, `final-old.log` and
`final-new.log`:

| | Before | Now, with the old scatter |
| --- | ---: | ---: |
| A comparison of equal builds | 104 min | 51 min |
| Equal builds pass, the worst row | 91.8% | 90.7% |
| Equal builds pass all 35 rows, if they are independent | 76% | 65% |
| A head 1% slower passes, the worst row | 7.1% | 6.9% |
| A head 1% slower passes, the mean of the rows | 1.9% | 2.8% |
| 1.5% slower, the worst row | 0 | 0.2% |
| 2% slower, the worst row | 0 | 0.05% |
| 1.5% slower is found, the mean of the rows | 76% | 66% |

The interval's width was chosen from such draws: without the tenth, a head 1% slower passed the worst row in 9% to 10%.

**What this can't show:** the gain of the sleep and of the relinks. The draws use samples with the old scatter.
