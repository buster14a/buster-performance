# Independent checks for #7187

## Final evidence review

**REVIEW CLEAR** for [8ad8eb4ae3995845bef4598160db01c00340e8c3](https://github.com/buster14a/buster-performance/commit/8ad8eb4ae3995845bef4598160db01c00340e8c3). Gemini 4 Neon at xhigh confirmed that the protocol feedback below was addressed and [the published report](NEON.md) accurately represents its independent analysis. All 590 decompressed streams, 130 hold logs, 11 lists, executable origin and placement receipts matched the original download byte for byte. Neon verified the 774-file inventory, the original t7s object hashes and all decisions. Both the default replay and the Clang AddressSanitizer and UndefinedBehaviorSanitizer replay passed. A clean checkout also reproduced all tables and rejected 21 corruptions. [Size limits](https://github.com/buster14a/buster-performance/actions/runs/53198226042) and [CodeQL](https://github.com/buster14a/buster-performance/actions/runs/53198224425) passed.

**One rounding correction.** Neon caught a copy-index spread reported as 0.023. At optimized pad 3696 the largest and smallest totals are 676,346 and 676,236 over 4,900 children each. Their difference divided by 4,900 is 0.022449, which rounds to **0.022**. Only this review and the inventory changed. No findings remain open.

## Protocol review

**REVIEW CLEAR** for the [precommit](https://github.com/buster14a/buster-performance/commit/450686d5405f6968c30175d88d2409a7bd706789) and [acquisition freeze](https://github.com/buster14a/buster-performance/commit/07cc637458b45e870dc9d80c87cde088d60a8177). Gemini 4 Neon at xhigh reviewed the seven-slot schedule, copy construction, child launch protocol, matched lists, order balance and host checks. This covers the A/A protocol only. The original qualification remains stopped.

## Independent calculation

[Neon’s report](NEON.md) uses the raw download from Benchpress. Neon wrote a separate C17 reader and received no result tables before reporting. Both calculations found 59 screens with a positive difference and a Wilson interval of 49.20%–68.13%. Both found the same 97 positive comparisons, all 100 strict-guard misses and a paired median of +1 at each pad for first minus later. The independent analysis verified the original uncompressed streams. The [published replay](REPLAY.md) reconstructs those same streams, verifies their hashes and checks the middle ranks a third way with a numeric sort.

## Responses to the protocol review

* **Keep all seven slots.** The original capture binary ran unchanged. The non-voting slot participated in every round. The [reader patch](reader.patch) requires identical image hashes and distinct inodes. All 56 on-disk files were distinct at A000. All 14,360 executed copies were distinct over the campaign. The stage checked its image hashes before and after each block.
* **Document the controller build.** [Replay](REPLAY.md#reconstruct-the-measured-inputs) distinguishes the Debian GCC position controller from the Clang probes and original capture, with their [digests](build/toolchain.txt).
* **Separate the optimized requirements.** The [rates](tables/rates.tsv) include the 138 ceiling, strict relative win and combined stop. As an exploratory check, the candidate never reached one fault above the lower of the two optimized private slots. This arithmetic contrast cannot substitute for measurements against different executables.
* **Compare with the historical margins.** In the [earlier address traces](../startup-00162-7187-2027-01-01/events.tsv), the counts of fixed executable, read-only and BSS events tied t7s for all five voting slots at pad 0 and the first four at both high pads. Restricting the same A/A data to those 13 comparisons gives 55/100 blocks with an increase (95% Wilson 45.2%–64.4%). This exploratory subset leaves the primary 25-comparison event intact. Historical controls may differ in other ways.
* **Check temporal and copy effects.** The veto sequence has 53 runs and lag-one autocorrelation −0.082. Across the five cases, the largest within-case spreads of mean faults were 0.037 by role, 0.022 by copy index and 0.044 by launch slot, rounded to three decimals. The [distributions](tables/distributions.tsv) give every count. The [sums of squares](tables/variation.tsv) partition within-case variation into block, copy index within block, physical file and round within each such group, order slot and residual. Each physical file occupies each slot once. Dividing block mean square by within-block mean square gives 0.71–1.02. For files within blocks the ratios are 1.00–1.04. These descriptive checks cannot establish independence.
* **Check the first-position effect under balanced orders.** The launcher requires sorted unique paths. F uses equal-width aliases for fillers only. All target paths are identical. The [six starting orders](tables/strata.tsv) each gave median F − L of +1 at every pad. We retained the planned historical later positions and all three [distributions](tables/distributions.tsv). A comparison at position two would need a separate experiment.
* **Limit causal claims.** We distinguished a measured strict-guard miss from the rule for ties. We also distinguished the observed S − F medians from distributional equivalence. No later-position screen rate or fault address is inferred.

---
Agent session: 6b380ca8-81d0-83ed-b9a0-2cf2d7f2306b (Codex thread ID, no private share URL exposed)
Model: OpenAI / gpt-6.3-astra

Agent session: mcp:740564d0-da13-4ede-8b6e-9519ab64bbf9 (T3 thread ID, private URL withheld)
Model: Google Antigravity / gemini-4-neon (thought_level=xhigh)
