# How `wf_bench --linker` has to sample, 2026-12-25

For [buster#6269](https://github.com/buster14a/buster/issues/6269) and
[buster#6322](https://github.com/buster14a/buster/pull/6322). The session of
[buster#6385](https://github.com/buster14a/buster/pull/6385) found two flaws in
the tool's sampling
([its record](../linker-refused-fixups-5885-2026-12-25/README.md)). This record
shows whether the first one is real and gone, and then qualifies the changed
tool.

## The rules, written before the first run

All intervals are at 95%, and every hold counts.

1. **The effect of the sampling, in cycles.** #6385's two builds link its
   `hello_pie` on one lane, with three ways of sampling by turns in the same
   holds (`scripts/sampling.c`), in four holds of 90 s. Then the interval of the
   head's cycles over main's (`scripts/sampling.py`) has to be

   | In a round | Interval |
   | --- | --- |
   | main, head, main | entirely above 0 |
   | main, head, head | entirely below 0 |
   | main, head, main, head | entirely inside ±0.5% |

   If the old ways don't show the effect again, nothing is proven.
2. **Then the tool is frozen:** its estimate, its sampling, the limit of eight
   holds, and the commit that has them.
3. **Elapsed time, which is what the tool judges, on fresh samples:**
   - Two equal builds: each row's whole interval lies inside ±1% within eight
     holds.
   - A head that waits 1.5% or 2% longer, on three inputs: none may pass.
   - How often a head that is exactly 1% slower passes is calibrated from these
     samples alone.
   - A relink that eight holds don't decide ends as undecided, which is no pass.
     Which relinks end so with equal builds is a result, not a failure of this
     qualification.

## 1. The effect is real, and the new sampling removes it

Four holds, 1,680 rounds of each way (`cycles.txt`):

| In a round | Head's cycles over main's | Its elapsed time | Mispredicted branches more in a link | The rule |
| --- | --- | --- | ---: | --- |
| main, head, main | +1.30% [+1.22, +1.38] | +0.96% [+0.53, +1.40] | 594 ± 15 | above 0: yes |
| main, head, head | −0.97% [−1.05, −0.89] | −0.81% [−1.22, −0.39] | −521 ± 15 | below 0: yes |
| **main, head, main, head** | **+0.09% [+0.02, +0.17]** | +0.03% [−0.31, +0.38] | 31 ± 15 | inside ±0.5%: yes |

- **A build that runs twice in a round is faster than its rival that runs once,** by about 1.1% in cycles. Each of the four holds shows
  it by itself.
- **It executes the same instructions** (the two builds differ by 2,200 of 1.39 million in each way), but mispredicts 520 to 590 branches
  fewer. At some 30 cycles each that is 0.8% of a link's 2.0 million cycles, so most of the effect. Nothing here says why a second run
  mispredicts less.
- **So main twice and the head once reads a small link 1.3% slower than it is.** With two equal builds nothing shows that, since each run
  then has a twin.

One earlier try isn't in these numbers. It ended by itself after 500 links, and the harness of that time didn't say why. Its samples
were deleted without an evaluation. The harness now names the step that fails, and none has failed since.

The harness includes the tool of buster `80791139d` and takes its functions for the copies, the order, the pause and the CPUs. Raw samples:
`raw/holds.tgz`, in the commit that `ARCHIVED.tsv` names.

## 2. The frozen tool, and what is asked of it

**Frozen is buster `a584b4e37`** (the branch's `8a42991c7` adds only its guide). Since part 1 only the relinks changed, but for one rule:
a hold never times a row twice.

- **Before a relink it keeps asking the daemon whether it's there,** for 2 ms, where it slept for 2 ms before.
- **Each timed relink says itself** whether the output was patched, for the edit there and for the one back. Before, that was asked of
  other relinks. Two builds that patch equally often, but in opposite directions, are a fault now.

**The wait before a relink** decides how far daemons of one build scatter. One patched relink (`letter-synth_o`), cells of 40 s in three
holds, two equal builds (`scripts/daemons.py`, `raw/wait`):

| Before a relink | Relink | Scatter of a round |
| --- | ---: | ---: |
| 2 ms of sleep | 0.410 ms | 13.9% |
| nothing | 0.252 ms | 8.2% |
| one question | 0.252 ms | 8.1% |
| questions for 0.5 ms | 0.257 ms | 9.1% |
| for 1 ms | 0.275 ms | 7.9% |
| **for 2 ms** | 0.308 ms | 6.4%, 8.6% and 7.1% |
| for 4 ms | 0.345 ms | 6.0% and 6.8% |
| for 8 ms | 0.378 ms | 6.7% |

Longer questions give fewer rounds in the same time, and no better answer. The scatter of a round's ratio has an error of about 0.9% itself
in a cell of 31 rounds. "Nothing" is a relink right after the one before, which is no picture of someone who edits a file.

**The delays that are planted,** written down before the first of these holds. Both builds have the code of the delay, and the base waits
0 ns (`scripts/planted`). The delay stands at each link's start, or for a relink in the daemon behind its `accept`:

| Row | Its time | 1.5% | 2% |
| --- | ---: | ---: | ---: |
| `hello_pie`, one lane | 0.507 ms | 7.6 µs | 10.1 µs |
| `raddbg`, default lanes | 2.616 ms | 39.2 µs | 52.3 µs |
| `synth_g`, default lanes | 27.0 ms | 405 µs | 540 µs |
| `letter-synth_o`, patched | 0.308 ms | 4.6 µs | 6.2 µs |
| `shared-synth_o`, linked in full | 21.6 ms | 324 µs | 432 µs |
| `letter-synthcpp_g`, patched | 0.330 ms, from the equal builds' first hold | 4.9 µs | 6.6 µs |

**The first attempt for patched relinks was wrong, and is planted again.** Both planted pairs of `letter-synth_o` were judged "within"
after two holds (0.997 with an interval from 0.990 to 1.004, and 1.001 from 0.993 to 1.008). So the delay itself was measured, with one
daemon that changes it between its relinks (`scripts/planted/absorb.c`, 28,392 relinks by 104 daemons in one hold of 70 s,
`raw/absorb.txt.xz`):

| The delay | arrives behind `accept` as | and in front of the answer as |
| ---: | ---: | ---: |
| 4.6 µs | 1.3 µs (0.4 to 2.2) | 4.7 µs (3.8 to 5.6) |
| 10 µs | 6.0 µs (5.0 to 7.0) | 9.5 µs (8.6 to 10.4) |
| 50 µs | 47.0 µs (46.1 to 47.9) | 50.3 µs (49.4 to 51.1) |

Behind `accept` 3 to 4 µs vanish, since the client is still sending its request then and the daemon would wait for it anyway. So the two
builds were about 0.4% and 0.9% slower, not 1.5% and 2%, and "within" was right. In front of the answer the client can only wait. The four
planted pairs of patched relinks start anew there, with the same delays, and the rule stays: none may pass. This was written before the
first of their holds. For `shared-synth_o` the lost 3 µs are 1% of the delay, so those two count. The samples of the first attempt are kept.

The two equal builds are `e91559581` and a commit on top of it with the same tree.

**How the samples are judged,** also written before the results: `scripts/ask.c` lets the frozen tool's own functions read a comparison
and gives each row's interval, both controls and the verdict after each hold. `scripts/pass_rate.py` draws comparisons from the samples of
the two equal builds, judges them hold by hold as the tool does, and says how often a row passes that is slower by so much. Its estimate
is compared with the tool's on the same samples (`--ask`).

## 3. A daemon's files, and why the relinks start over

**Two equal builds were not equal.** The first cells of the frozen tool (buster `a584b4e37`) read `letter-synthcpp_g` as 0.962 with an
interval from 0.949 to 0.975, and `text-synthcpp_g` as 0.980 from 0.967 to 0.992. Each of a round's four daemons had an object, an output
and a name of its own for the whole hold, though the daemons themselves were fresh in each round. By daemon, against the round's mean
(`scripts/arms.py`, `raw/files.txz`, `kept-files`; in brackets twice the standard error):

| Row | Rounds | main | head | main again | head again |
| --- | ---: | ---: | ---: | ---: | ---: |
| `letter-synthcpp_g` | 66 | +0.4% (1.2) | +1.2% (1.5) | +3.1% (1.1) | -4.7% (1.2) |
| `text-synthcpp_g` | 67 | -3.4% (1.1) | -1.9% (1.2) | +5.8% (1.2) | -0.5% (1.1) |

**Now each round deals the four sets of files anew,** and in four rounds each daemon has each set once (buster `e684b129f`). Four trial
cells of two equal builds, each with 68 rounds (`scripts/sets.py`, `dealt-files`):

| Row, hold | By daemon | By set of files |
| --- | --- | --- |
| `letter-synthcpp_g`, 1 | -0.3 (1.0), +0.6 (1.0), +0.7 (1.1), -1.1 (1.0) | -0.5 (1.1), -0.6 (0.9), -0.7 (0.9), +1.8 (1.0) |
| `letter-synthcpp_g`, 2 | +0.7 (1.3), +0.0 (1.3), -0.4 (1.2), -0.4 (1.2) | -1.0 (1.2), +1.9 (1.2), -0.3 (1.2), -0.6 (1.2) |
| `text-synthcpp_g`, 1 | -0.6 (1.3), +0.4 (1.4), -0.2 (1.4), +0.5 (1.3) | +0.4 (1.2), -0.8 (1.4), -1.7 (1.1), +2.1 (1.5) |
| `text-synthcpp_g`, 2 | +0.1 (1.1), +1.4 (1.4), -1.5 (1.3), -0.1 (1.3) | -1.7 (1.2), -0.2 (1.3), -2.0 (1.0), +3.9 (1.1) |

The offsets went with the files: 7 of 16 are outside their error, up to 3.9%, and 2 of 16 for the daemons, by 0.1 and 0.2 points. No relink
sample from before this change is used for anything else. The whole links had their files dealt by the order of the round from the start.

## 4. When a planted delay counts as delivered

**Written on December 25 at 12:40 UTC, before the first sample of this measurement was looked at.** Two holds with a delay at a link's
start and at its end had been queued by then. The planted pairs of section 2 for whole links don't count any more: in `synth_g` 1.5% had
read 0.98% (0.63 to 1.32) and 2% had read 1.24% (0.90 to 1.59).

- **What is measured:** one executable whose delay another process switches between two links or relinks (`scripts/planted/delay.c`). A round
  has one without a delay and one with it at each place, in random order. So neither the build, nor its place, nor its files differ.
- **Estimate:** a round's difference to its own link without a delay. In each block of ten rounds its mean without the lowest and the
  highest fifth, then the mean over the blocks, with Student's 95% interval.
- **Delivered** is a delay if the estimate is within 10% of what is intended, and the whole interval within 20%. For 1.5% that is an
  estimate from 1.35% to 1.65% and an interval from 1.2% to 1.8%. Too much counts as little as too little, since a larger slowdown is easier
  to find.
- **Inconclusive** is an interval that crosses a limit. Then the same delay gets more holds, up to six, and all of them count.
- **Not delivered** is an estimate further away whose interval lets nothing else be true, or one that is still inconclusive after six holds.
  Then the delay's length or place is changed, and it's measured from the start with new samples. That is done three times at most. After that
  the input isn't used for a planted pair, and the record says so.
- **The place is chosen by delivery too:** of the two, the one whose estimate is closer to what is intended.
- **None of this looks at the tool.** The comparisons with the planted builds start only when their delays are delivered, and what they say
  changes nothing here.

**The first hold, and a sharper estimator.** One hold of that (`raw/arrive-first.txt.xz`) is inconclusive for each input and place, by a wide
margin: 97% (55 to 138) and 98% (59 to 137) in `hello_pie` at the start and at the end, 71% (24 to 118) and 115% (70 to 159) in `raddbg`,
76% (19 to 133) and 145% (77 to 213) in `synth_g`. Six holds would leave it inconclusive too. The second hold was cancelled.

So the estimator changes, written on December 25 at 12:55 UTC, before the first sample of the new kind exists. The limits, the six holds and
the three attempts stay as they are above.

- **The delay stands at the end:** of a link behind `main`, of a relink in front of the daemon's answer. The linker writes down the time right
  before it, with a delay or without one.
- **Only what follows is compared:** the time from there until the caller has its answer. What came before can't depend on a delay that
  comes later, so its scatter doesn't belong into the estimate.
- **A round** has a link without a delay, one with 1.5% and one with 2%, in random order. The rest of the estimate is as above.
- **This way can't judge a delay at the start.** None is used any more.
