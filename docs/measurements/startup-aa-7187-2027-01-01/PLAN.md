# How often does a copy of t7s lose to itself?

Precommit for [the A/A slice of #7187](https://github.com/buster14a/buster/issues/7187#issuecomment-8290285145). The [reference screen](https://github.com/buster14a/buster-performance/tree/b2e04f465d33b6d54f0a5d16ec6d5d72a72e53c3/docs/measurements/startup-00162-7187-2027-01-01) stopped at block 00. That result stands. This experiment makes no change to the gate, compiler or linker. There is no qualification run, retry, timing sweep, new layout or 350-case decision.

## Fix the denominator before any observations

Run **100** consecutive, separately locked complete A/A blocks, numbered A000 through A099. Each contains 980 fresh children. Always finish all 100 regardless of verdict. Then run **30** separate diagnostic blocks, P000 through P029. Each block starts new processes and makes new executable copies on tmpfs. No reusing observations, shifting counts, combining blocks before taking medians, choosing a winning subset, extending the run, or replacing a measured loss. Preserve and report any infrastructure error. Incomplete or invalid evidence cannot count as a pass or support a complete-run estimate.

One observation is the **whole five-case screen**. Count a block once if **any** of the 25 comparisons has a positive candidate minus control median. Divide by 100. Report a two-sided 95% Wilson score interval without continuity correction, z = 1.959963984540054. Its maximum half-width here is 9.62 percentage points. Shared candidate launches make cells dependent. Use neither cells nor children as binomial trials. New copies, ASLR, fresh launchers and independent lock acquisitions separate the blocks. Independence and a stable rate across blocks are working assumptions on one host. Show chronological counts in tens to expose drift. Have Gemini 4 Neon at xhigh compute the estimate and check the evidence independently.

## Repeat the original five cases in order

Use buster `f52284f6477a5f5e152c898d10e7bf29f80410f1`, the [t7s hashes](../startup-00162-7187-2027-01-01/build/candidate.sha256) for **every** role at the matching pad, the pinned launcher and uninstrumented block-00 order. Role names denote slots only. Slots 0–4 are t4p, t4s, t5p, t5s and t6p. Slot 5 is t7s. Retain the non-voting t6s reference at slot 6, also a copy of t7s. No previous competitor image participates.

| Round order | Input | Mode | Pad, bytes |
|---:|---|---|---:|
| 1 | 00162.c | -O0 | 0 |
| 2 | 00162.c | -O0 | 3168 |
| 3 | 00162.c | -O0 | 3696 |
| 4 | 00129.c | --wf-opt -O2 | 1584 |
| 5 | 00129.c | --wf-opt -O2 | 3696 |

Each list has one input. Each of 28 rounds visits all five cases, with all seven slots per case. Four distinct files per slot per case, seven launches each, give 140 new inodes per block. For cycle c = 0…6 and row r = 0…3 take copy k = (c+r) mod 4. Reverse 0162534 for odd k, then add c+k modulo 7 to each digit. Retain all stack padding, argument lengths, environment, CPU 2 alone with its sibling offline, 4 KiB pages, ASLR 2, the Ryzen 7 9700X lock per block and pre/post checks. Check hashes, placements, copy identities, order, launcher receipts, fresh nonempty outputs, exit status and zero major faults.

Take the mean of sorted child `wait4` minor-fault ranks 14 and 15 in each slot and case. A +0.5 loses. A tie survives the five-way comparison. Report losses by case, control, size and block. Also report the original optimized guard separately and in the full stop decision, with its own block counts and intervals. At each optimized pad t7s must be at most 138 **and strictly below both t4p and t5p**. An identical-build tie fails this required win. Counting it as a positive difference would answer a different question. Report the pad 0 t6s contrast separately.

## Isolate list position

Use t7s alone at -O0, pads 0, 3168 and 3696. At each pad run these three lists on the same executable copy in each matched round.

* S has only 00162.c, as in the screen.
* L is the original [direct list](../startup-00162-7187-2027-01-01/focus.tsv) for that pad. The file is 17th of 23, 17th of 25 and 20th of 28 respectively.
* F exchanges only the first entry and 00162.c in L. The list length and membership are identical. All filler children are checked but never scored.

Take 28 rounds using four fresh copies per pad and the same k sequence. Visit pads in ascending order in each round. Use SFL, SLF, FSL, FLS, LSF, LFS indexed by (zero-based block + round) mod 6, balancing order over 30 blocks. Keep all other launch settings fixed. Each block has 4,340 children. Preserve their counts separately from the A/A screens.

At each pad take the three 28-child medians per block. The primary positional contrast is **F − L**. Report the median of those paired differences, their sign counts and a two-sided exact sign test on non-ties. Use 0.05/3 for the three pads. Also report **S − F** to check list length at first position and **S − L** to connect the two historical settings. These diagnostics neither adjust any screen nor identify a particular fault site.

---
Agent session: 6b380ca8-81d0-83ed-b9a0-2cf2d7f2306b (Codex thread ID, no private share URL exposed)
Model: OpenAI / gpt-6.3-astra
