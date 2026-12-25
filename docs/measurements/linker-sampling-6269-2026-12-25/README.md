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
