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

**Written on December 25, committed at 12:47 UTC, before the first sample of this measurement was looked at.** Two holds with a delay at a link's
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

So the estimator changes, committed on December 25 at 12:48 UTC, before the first sample of the new kind exists. The limits, the six holds and
the three attempts stay as they are above.

- **The delay stands at the end:** of a link behind `main`, of a relink in front of the daemon's answer. The linker writes down the time right
  before it, with a delay or without one.
- **Only what follows is compared:** the time from there until the caller has its answer. What came before can't depend on a delay that
  comes later, so its scatter doesn't belong into the estimate.
- **A round** has a link without a delay, one with 1.5% and one with 2%, in random order. The rest of the estimate is as above.
- **This way can't judge a delay at the start.** None is used any more.

**The answer** (`scripts/planted/arrive.c`, `raw/arrive.txt.xz`), after one hold. All twelve are delivered, so the second hold was cancelled:

| Row | Rounds | Delay for 1.5% | arrives | Delay for 2% | arrives |
| --- | ---: | ---: | ---: | ---: | ---: |
| `hello_pie`, one lane | 952 | 7.6 µs | 102.7% (94.8 to 110.7) | 10.1 µs | 105.4% (100.0 to 110.8) |
| `raddbg`, default lanes | 646 | 39.2 µs | 100.2% (99.3 to 101.1) | 52.3 µs | 100.6% (100.0 to 101.3) |
| `synth_g`, default lanes | 120 | 405 µs | 100.1% (99.7 to 100.5) | 540 µs | 100.2% (99.8 to 100.5) |
| `letter-synth_o` | 1,423 | 4.6 µs | 99.0% (97.4 to 100.6) | 6.2 µs | 99.2% (97.7 to 100.7) |
| `letter-synthcpp_g` | 800 | 4.9 µs | 102.3% (97.8 to 106.8) | 6.6 µs | 104.9% (99.6 to 110.3) |
| `shared-synth_o` | 173 | 324 µs | 101.8% (101.0 to 102.6) | 432 µs | 101.4% (100.5 to 102.2) |

## 5. The second freeze

**Frozen is buster `0d63b9ecd`.** This part was committed before the first of its runs. What changed since `a584b4e37`:

- **Relinks:** a round deals the daemons' files anew (section 3), and the reader checks that. So no relink sample from before counts.
- **Links of slow inputs** (`synth_o`, `synth_g`, `synthcpp_o`, `synthcpp_g`, `buster_self`) run from fresh copies of the executables in every round. So none of theirs from before counts either.
- **Links of quick inputs** are timed as before. What may have changed is where a cell ends, since the interval is another one. `scripts/replay.py` asks both rules of each cell of the two equal builds. 18 of 20 end at the same round. Both cells of `raddbg` on one lane had ended early, at 200 and 300 rounds, and would now go on. So the nine other rows are kept, and that one starts over.
- **The interval** is the wider of the one by rounds and the one by blocks of rounds that share files: ten of a quick link, four of a relink. Eight values that are repeated ten times each read "within" by rounds alone, and are undecided now. It's the 95% interval of *one* look.
- **A string that grows** is checked, and it's one that the program uses.

**The verdicts, in this order.** A fault: samples that aren't whole, a wrong output, one that wasn't checked, or daemons that did different things. Then
undecided, whatever the head reads: a control that isn't level, or fewer than eight blocks. Only then the head's interval.

| Runs | Passed | Undecided after eight holds | Failed |
| --- | --- | --- | --- |
| Two equal builds | the whole interval lies from 0.99 to 1.01 | it crosses a limit: a result for a relink that is patched, a failure for any other row | it lies wholly outside |
| A delay of 1.5% or 2% | found: the lower end is above 1.01 | not found, and reported as that | missed: the tool says "within" |

An undecided delay doesn't fail the qualification, since undecided never passes a pull request. That is said here knowing that the old pairs of
`synth_g` had ended undecided, with delays that didn't fully arrive.

**How often a slower row passes** (`scripts/pass_rate.c`). It draws comparisons from the samples of the two equal builds and judges them by the
tool's rules, with a check against the tool's own verdict.

- A drawn hold has whole blocks of one real hold, and the builds trade places once for the hold. Its own ratio is taken out, and the effect of
  any hold of its kind is put in, as far as such ratios are larger than chance explains.
- 100,000 draws a row, seed 6269, with the exact one-sided 95% bound of Clopper and Pearson. And 200 times the holds and their blocks drawn anew,
  with 5,000 comparisons each: the 95th percentile of those bounds.
- **Both bounds have to be below 10% for a head that is 1% slower, 1% for 1.5% and 0.1% for 2%.** If a row misses that, the tool needs a stricter
  rule and starts over.
- Three numbers are reported apart: how often the interval has the truth after two holds, how often at the look that ends the row, and how
  often the row passes. Only the last has limits.

**The runs:** two equal builds for the ten rows of slow links, `raddbg` on one lane and all 15 relinks. And twelve planted pairs, one for each delay
of the table above. No rule here is changed to fit a result. If the tool fails one, this record says so.

## 6. The planted delays

All twelve comparisons are finished. **11 are found, none is missed,** and one ended undecided after eight holds: 1.5% in `letter-synthcpp_g`.
So the tool doesn't reliably detect a slowdown of that size there. Head / main, with the 95% interval of the last look:

| Row | 1.5% planted | Holds | 2% planted | Holds |
| --- | ---: | ---: | ---: | ---: |
| `hello_pie`, one lane | +1.88% (1.40 to 2.36) | 2 | +2.06% (1.54 to 2.58) | 2 |
| `raddbg`, default lanes | +1.41% (1.06 to 1.77) | 3 | +2.10% (1.71 to 2.50) | 2 |
| `synth_g`, default lanes | +1.58% (1.11 to 2.04) | 4 | +2.60% (1.83 to 3.37) | 2 |
| `letter-synth_o` | +1.46% (1.01 to 1.90) | 6 | +2.07% (1.33 to 2.82) | 2 |
| `letter-synthcpp_g` | +1.33% (0.86 to 1.80), **not found** | 8 | +1.48% (1.02 to 1.94) | 8 |
| `shared-synth_o` | **+2.30% (1.67 to 2.94)** | 2 | **+2.90% (2.20 to 3.61)** | 2 |

**`shared-synth_o` got more than was planted.** The times there are as assumed (21.1 ms, so 324 µs are 1.54% and 432 µs are 2.04%), but the head
takes 476 and 624 µs longer. Two equal builds are level in the same row, at −0.2% (−0.9 to +0.5), so it isn't the tool that favours a side. A daemon that
always waits in front of its answer also gets slower elsewhere, by 150 to 190 µs. Why, I don't know.

The rule of section 4 couldn't see that. It compares only what follows the delay, and says that what came before can't depend on it. For one answer
that's right, but a daemon has answered others before. So for this row the two pairs show that 2.3% and 2.9% are found, and nothing about 1.5%.

**One more pair, declared before it runs:** the same row with 220 µs, which should come to about 1.5% in all. What it reads is reported together with the
others, whatever it is. No rule changes, and the pairs above stay as they are.

**The pair with 220 µs** reads +1.89% (1.23 to 2.54) and is found after two holds.

## 7. The second qualification: every run passes, and the pass rates don't

**All 26 rows of equal builds that started over are level,** none failed (`raw/second-qualification.txt`). With the nine kept ones that's all 35.

**But the rates miss a limit.** For the ten rows of links on the default lanes the calculation gives 10.1% to 19.1% for a head that is 1% slower, where 10% is
allowed (`raw/second-rates.txt`; this section first said 19% to 22%, see section 9). The reason are whole holds that differ by more than their rounds explain. In `synth_o` one of the two equal builds read 1.60% and 1.32%
faster in the first two holds, with 0.60% and 0.48% explained. In `synthcpp_o` two holds read −1.26% and +1.51%. `raw/second-holds.txt` has all 88.

| Holds of | Squared ratios over what the rounds explain | So much or more by chance |
| --- | ---: | ---: |
| Links on the default lanes | 38.8 on 28 | 8.5% of cases |
| Links on one lane | 17.0 on 20 | 65% |
| Relinks that are patched | 19.3 on 26 | 82% |
| Relinks in full | 7.8 on 14 | 90% |

It may be bad luck. Inside these holds nothing stands out: no drift, no place of the code, no dependence between rounds. But section 5 counts what
the samples say, and they can't exclude it. So the tool gets a stricter rule, as that section wants. No limit changes.

**A flaw of the calculation itself,** found on the way. For rows with few rounds it was too pessimistic: 12% to 15% where simulated rows without any effect of
a hold pass in 7.8% of the cases. It weighted each hold by an estimate of its scatter, which is noisy in a short hold, so chance looked like an
effect. The proof on made-up samples only had holds of 400 rounds and couldn't show it. Now the weights are corrected for that. Over 400 simulated sets of 40
holds the ratio in the table above is 0.79 to 1.05 without an effect, and an effect of 0.3% is found as 0.304%. The proof has short holds too. The numbers in
this section are from the corrected calculation.

## 8. The third freeze, which never ran

A review found a flaw in this version before its first sample (section 9). What it changed is kept, and so are its rules.

**Frozen is buster `4d01be606`.** This part was committed before the first of its runs. What changed since `0d63b9ecd`:

- **Whole holds are samples.** A row's interval is the widest of three: by rounds, by blocks, and by holds with Student's t. So whatever makes a hold different
  widens it, whether its cause is known or not.
- **A row is looked at twice at most,** after four holds and after eight. Before it was after each one from the second on, and every look is another chance for
  a slower head to pass.
- **A cell takes 20 s,** not 40. So four holds cost as much of the machine as two did.

**All 35 rows and all planted pairs start over.** No sample from before counts for a verdict or a rate, since a cell is timed for another length of time.

The verdicts, what each run has to show, the limits, and the draws are those of section 5, and so is the rule for delivered delays. Two things are more
exact:

- **Kinds of holds:** quick links share the copies of the executables for ten rounds, slow links have fresh ones in each round, and relinks deal their files in
  four rounds. So quick and slow links are kinds of their own, each on the default lanes and on one lane, beside patched relinks and full ones.
- **`shared-synth_o` gets 140 and 240 µs,** since a delay costs that daemon more than its length (section 6). These should come to about 1.5% and 2%.
  What they read is reported as it is.

**If a row misses a limit again, this record says so.** Then David decides what is good enough. The rule isn't changed a third time to fit.

## 9. The fourth freeze

**Frozen is buster `a46620aa8`.** This part was committed before the first of its runs. The runs of `4d01be606` were stopped while they waited for the
machine. There is no sample of them.

**What the review found:** the interval by holds got its width from the holds' own means, and stood around the mean of all rounds. Holds have different numbers
of rounds, so the two needn't agree. In a control that is now in the self-test one hold of 1,900 rounds is level, and three of 40 rounds are 1.2% slower. The frozen
version read "within". Now each of the three intervals stands around its own middle, and the row's goes from the lowest end to the highest. The same holds for
the blocks. The report says that its 95% are those of a single look.

**A mistake in the calculation,** which I found while I put that in. The builds trade places for each drawn hold, but the hold's own effect didn't trade
with them. So holds that had favoured one build by chance made that build look faster in all of the drawn comparisons. With it, section 7's rates were too high.
Without it, all ten rows still miss the limit, so that section's conclusion stands.

**The calculation is now checked against simulated samples too,** 40 sets of each kind, with 20 holds in a set (`scripts/sets.c`, `raw/sets.txt`). For a head that is
1% slower:

| Made-up samples | In truth | Calculated, on average | The bound holds |
| --- | ---: | ---: | ---: |
| 30 rounds a hold, no effect of a hold | 2.10% | 2.26% | in 40 of 40 sets |
| 30 rounds, an effect of 0.3% | 4.97% | 3.98% | in 40 of 40 |
| 68 rounds in blocks of four, 0.6% | 4.20% | 3.57% | in 40 of 40 |
| 100 rounds in blocks of ten, 0.6% | 3.77% | 2.96% | in 40 of 40 |

So the calculated rate itself can be a little low, and the bound is what counts, as section 5 says.

**Nothing else changes:** the 35 rows, the twelve planted pairs, the kinds of holds, what each run has to show, the limits, and what happens if a row misses one.

## 10. The fourth qualification, first part

**The runs ended on December 26 at 01:03 UTC** (`raw/fourth-qualification.txt`). This part and the question below were written before the pass rates were calculated.

- **Planted delays:** none got through. 9 of the 12 are found, and 3 stay undecided after eight holds: `hello_pie-one`, `letter-synthcpp_g` and `shared-synth_o` with 1.5%.
- **Two equal builds:** 27 of the 35 rows are level, and 8 are undecided after eight holds. By section 5 that is a result for the 3 relinks that are patched, and a failure for the other 5: `synth_o`, `synth_g` and `synthcpp_o` on the default lanes,
  `shared-synth_o` and `grown-synth_o`. So **the qualification failed for 5 rows.** No rule is changed for that.

**One more question.** Over all 92 holds of relinks the head of two equal builds reads 0.20% slower. If whole holds trade places at random, a mean as far from 0 comes in 0.55% of the cases (`scripts/lean.py`). The second qualification had +0.01% over 40 holds. I looked at
several groups of rows, so it may be chance. Nothing in the tool explains it: the orders and the sets of files are dealt evenly, and each daemon runs from a fresh copy.

**So the 15 relinks of two equal builds run once more,** with the same frozen tool and the same files. This was committed before the first of them. The question is only whether the head reads slower again, by the mean over all holds with whole holds trading places at random.
If that is below 5%, on the same side, the tool has a lean that has to be found. Otherwise it was chance. **It doesn't replace the result above,** whatever it says.

## 11. The fourth qualification, the rest

**The lean was chance.** In the second run of the relinks the head reads 0.11% faster over 96 holds, on the other side. As much comes by chance in 17% of the cases. By the rules of section 5 no row of that run fails: 13 are level, and `letter-buster_self` and `letter-synthcpp_g` are undecided, which a patched relink may be.
It doesn't replace the first run.

**The pass rates are inside the limits in all 35 rows,** with both bounds (`raw/fourth-rates.txt`):

| The head is slower by | It passes in at most | The larger bound is at most | Allowed |
| ---: | ---: | ---: | ---: |
| 1% | 2.42% | 4.28% | 10% |
| 1.5% | 0.053% | 0.364% | 1% |
| 2% | 0% | 0.095% | 0.1% |

**So the tool is safe, and too coarse.** It lets nothing slower through, and it can't clear a change that does nothing:

- **In a pull request** a row passes if the upper end of its interval is at most 1.01. In 6 of the 35 rows of two equal builds it wasn't after eight holds, and undecided doesn't pass.
- **By the calculation** two equal builds pass all 35 rows in only 10% of the comparisons, with 2 rows undecided on average. That there were 6 is more than it expects.
- **A part of that is my doing.** The third freeze halved a cell's time, from 40 to 20 s, so that four holds cost as much as two did. I looked at the rates for slower heads then, and not at those for equal ones.

**What longer cells would do,** with the same limits, holds and looks (`scripts/power.py`, `raw/longer-cells.txt`). The noisy rows are the 13 that pass in less than 98.5% of the cases:

| Cells | Equal builds pass all 35 rows | Timing, without waiting for the machine | A head that is 1% slower passes in at most |
| --- | ---: | ---: | ---: |
| 20 s, as now | 10% | 63 min | 2.6% |
| 40 s for all rows | 78% | 113 min | 2.8% |
| 60 s for the noisy rows, 20 s for the others | 95% | 99 min | 2.6% |
| 60 s for all rows | 98% | 161 min | 2.6% |

**The numbers for all 35 rows are estimates, not measured rates.** `scripts/power.py` multiplies the rows' own chances, so it takes the rows as independent. A review pointed out that rows share holds and the state of the machine. By the samples that isn't visible: over the 432 pairs of rows
that shared one of 72 holds, their ratios have a correlation of +0.014 ± 0.046 (`scripts/joint.py`). But the calculation expects 2 undecided rows and there were 6, so the estimates may still be too good.

**What happens now is David's decision,** as section 8 says. Until then no rule changes and nothing starts over.

## 12. The fifth freeze

**David decided on December 26:** longer cells for the noisy rows, with the same limits.

**Frozen is buster `2d6985737`.** This part was committed before the first of its runs. One thing changed since `a46620aa8`: 14 rows are timed for 60 s in a hold and not for 20. They are the 13 noisy ones of section 11, and `grown-synth_o`, which failed in the fourth qualification although the calculation doesn't
call it noisy. Limits, holds, looks and the interval are the same.

- **These 14 rows start over,** and so do the 8 planted pairs in them: `synth_g`, `letter-synth_o`, `letter-synthcpp_g` and `shared-synth_o`, with 1.5% and 2% each. The delays are the same as before.
- **The other 21 rows are kept,** and so are the 4 planted pairs of `hello_pie-one` and `raddbg-default`. Neither their code nor their time has changed, and all 21 are level.
- **What has to come out** is in section 5: each of the 14 rows is level, or is a patched relink that is undecided. No delay reads "within". The pass rates of all 35 rows, from the kept and the new samples together, are below the limits with both bounds.
- **One number more is reported,** without a limit: how often two equal builds pass all 35 rows of a pull request. It's an estimate that takes the rows as independent, and not a measured rate.
- **By the samples so far** each of the 14 rows should come out level in 98.5% to 100% of the cases.

If a row fails again, this record says so, and David decides.

## 13. The fifth qualification: everything passes

**The runs ended on December 27 at 01:03 UTC,** 132 timings in 16 hours, since the machine was busy by day (`raw/fifth-qualification.txt`).

- **Two equal builds:** all 14 rows are level, 9 of them after four holds and 5 after eight. With the 21 that are kept, all 35 are. That isn't one test of 35 rows: the kept ones had come out level before, and those that hadn't were timed again.
- **Planted delays:** none reads "within". Of the 8 new pairs 5 are found. With the 4 that are kept it is 8 of 12. The other 4 are undecided after eight holds, all with 1.5%: `hello_pie-one`, `synth_g-default`, `letter-synthcpp_g` and `shared-synth_o`.
- **`letter-synthcpp_g` with 2% reads +1.55%** (1.16 to 1.93), as it read +1.48% in the second qualification, although the whole delay arrives when it's measured alone (section 4). It's found all the same. Why the row reads less I don't know. `shared-synth_o` reads +1.10% (0.81 to 1.41) and +1.80% (1.34 to 2.31), so its 140 and 240 µs came to less than the 1.5% and 2% that section 8 expected of them.

**The pass rates are inside the limits in all 35 rows,** with both bounds (`raw/fifth-rates.txt`):

| The head is slower by | It passes in at most | The larger bound is at most | Allowed |
| ---: | ---: | ---: | ---: |
| 1% | 3.06% | 4.23% | 10% |
| 1.5% | 0.003% | 0.095% | 1% |
| 2% | 0% | 0.060% | 0.1% |

**And the tool can clear a change that does nothing:**

- **Each row** of two equal builds passes in 98.5% to 100% of the comparisons.
- **All 35 pass in about 94%,** by the product of the rows. That is an estimate and no measured rate, as in section 11. A cell of 60 s has a hold for itself, so the noisy rows don't share one any more. With 20 s it was 10%.
- **A 1.5% slowdown is found** in 50% to 100% of the comparisons, depending on the row, and one of 2% in 98% to 100%. What isn't found is undecided, and doesn't pass.
- **A comparison of two equal builds takes about 100 minutes** of timing in 90 holds. How long that is on the clock depends on who else waits: these runs got 2 to 5 turns an hour by day and 34 in the best hour of the night.

**`main` has changed `wf_bench` since the freeze,** in the compiler's sweep. `scripts/fnscmp.py` follows the calls from the linker's comparison. None of the 118 functions that it reaches is different after a merge with `main` at `399af41b0`. Between the fourth and the fifth freeze it names 5, those of the longer cells.
