# One relink for 00162.c

This [disposable investigation](https://github.com/buster14a/buster/issues/7187#issuecomment-8289623945) starts with [the first block at f9debacd24](https://github.com/buster14a/buster-performance/tree/f9debacd24/docs/measurements/relink-qualification-7187-2027-01-01), Buster `f52284f6477a5f5e152c898d10e7bf29f80410f1` and the [pinned checksums](pins.sha256). All five controls retain their original identities and independent vetoes.

* **t4p and t4s** have respectively a private and a shared lexer.
* **t5p and t5s** use the new direct object. The latter also shares 15 directive helpers.
* **t6p** is the matched private relink. It has the same direct order change as t6s and also packs three private optimizer definitions.
* **t6s** is the old shared relink. It is the parent and a simultaneous reference in the first block. It is not a sixth veto.
* **t7s** gets one change to the t6s symbol order, selected from the traces, identical across the eight pads. Keep the same pad, direct and optimizer objects, block profiles, runtime, linker script and flags. Compare all input hashes before and after the link. Verify the 48 existing images and eight candidate images and check the placements at both levels.

## What decides

1. **Diagnose.** On the Ryzen 7 9700X, collect per-child minor-fault addresses and instruction pointers for `00162.c -O0` at 0, 3168 and 3696. Compare like-for-like t5 to t6 on each side and check both t4 controls. Distinguish the fixed image, pre-exec events and randomized addresses. Test the chosen order once and check its first touches. Keep all diagnostics separate from the decision.
2. **Check five cases together, without instrumentation.** Compare t7s against t4p, t4s, t5p, t5s and t6p on the three direct cases and on `00129.c --wf-opt -O2` at 1584 and 3696. Record t6s as well. Any higher median against any of the five controls stops the experiment. Also require the [00129.c win](../startup-00129-7187-2027-01-01/results.tsv) at each pad, at most 138 and strictly below both original private medians. Report the pad 0 comparison with t6s separately.
3. **Only if all five pass**, substitute t7s into the [same 350 cases](focus.tsv) as f9debacd24, with exactly the original five controls and six-program order. Use fresh copies and a different hold. All 206 direct and 144 optimized decisions count independently, including cases already observed. No retries, alternative orders, further screening, timings or production changes. Publish the evidence even on a stop.

Use the same launcher, environment, paths of equal length, 4 KiB pages, ASLR 2, CPU 2 alone with its sibling offline, and the common lock per block. Each child must succeed, produce a fresh nonempty file and have zero major faults. Discard its output. Use only its own `wait4` minor faults. Sum the 14th and 15th sorted observations per program and case. A half-fault increase vetoes. Invalid evidence is an error.

Both blocks have 28 rounds per case, seven for each of four copies per program. For cycle c from 0 through 6 and row r from 0 through 3, use copy k = (c+r) mod 4. In the first block label the five controls 0 to 4, t7s 5 and t6s 6. Add c+k modulo seven to each digit of 0162534, reversing the sequence for odd copies. Each program occupies each position four times, follows every other program four times, and precedes each other program in 14 rounds. In the second block use the [original rotations](../relink-qualification-7187-2027-01-01/PLAN.md) with t7s as 5.

---
Agent session: 6b38047c-5b00-83eb-872c-813a08a06056 (Codex thread ID, no share URL exposed)
Model: OpenAI / GPT-6

Agent session: mcp:852d003f-16b6-4a3b-bb5a-292450efab7e (T3 thread ID, private URL withheld)
Model: Google Antigravity / gemini-4-neon (thought_level=xhigh)
