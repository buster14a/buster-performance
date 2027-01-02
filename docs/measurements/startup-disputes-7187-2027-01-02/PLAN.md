# Two startup disagreements on #7187

Use t6s minus t6p only, explicit `-O0`. The two cases were selected because the rules disagree in the [original block](../relink-qualification-7187-2027-01-01) at `f9debacd24a160b21bbf7d67d027861209cfe9d1`. Reproduce only these four images. Accept no change to the executable bytes, probes, source content or order.

| Input | Pad | List | One-based position | Median difference | Sum over 28 |
|---|---:|---|---:|---:|---:|
| 00068.c | 0 | f0-0 | 4 / 23 | +1 | +7 |
| 00181.c | 1056 | f0-1056 | 21 / 29 | 0 | +16 |

1. Keep each complete list and the original launcher. Project the six-arm schedule onto arms 4 and 5, retaining both original slot numbers, relative order and copy numbers. Per round run the pad-0 list then the 1056 list. No substitute arms. Each 28-round comparison uses four fresh copies per image, seven visits per copy and 14 in each pair order. Use the same length paths, argument and environment footprint. Use CPU 2 alone under the shared lock on the Ryzen 7 9700X. Check 4 KiB pages, sibling offline, ASLR 2, major faults, receipts and hashes.
2. Gemini 4 Neon at xhigh will use inherited period-one fault events and exec boundaries to separate launcher and stack activity from fixed compiler sites. Account for the difference between sampled faults and child counts. Check addresses, instruction pointers, mapped sections and order across copies. A relocated address alone cannot establish extra work. Look for an additional reproducible post-exec compiler fault, including any compensation elsewhere. Distinguish the page that triggers a fault from other pages mapped in the same window.
3. Separately collect **30 untraced blocks**, each under a new lock with the above rotation for both pairs. Preserve exceptions without replacement. Report paired totals, per-copy and order breakdowns and the mean difference with a two-sided 95% Student interval across blocks. Use a whole block as the sampling unit. A stable extra fault should move the untraced difference toward +1. A fixed-fault tie should leave it near zero. Disagreement or a varying compiler contribution calls for an explanation or an unresolved finding.
4. Score the two historical comparisons and the new blocks offline. Compare each arm's own middle ranks 14 and 15. Any higher candidate median flags. Apply the [offline proposal](../startup-position-7187-2027-01-01/RULE.md) at `17d835408a81b1615703522ba4b08997b1f7bf2a` unchanged. The sum must exceed 14. Classify each original flag against the repeatable compiler cost. No claim about overall error rates from this selection.

No new layouts, production edits, changes to gates, timing or qualification retries. The original stop, t7s and the hold on [#6915](https://github.com/buster14a/buster/pull/6915) stand.
