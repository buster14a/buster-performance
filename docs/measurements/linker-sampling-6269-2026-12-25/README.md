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
