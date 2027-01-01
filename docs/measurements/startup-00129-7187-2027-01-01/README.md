# Moving eleven functions cut 00129.c startup from 141 to 138 minor faults

**All four uninstrumented comparisons passed.** At both failing placements, the old shared-helper compiler still took 141 median child faults and each private control took 139. Relinking the same shared objects gave **138**. The two files that include `<stdio.h>` tied the private controls. No candidate median increased against any of the four frozen programs.

[Page and instruction evidence](PAGES.md) · [Order change](build/order.patch) · [Decisions](results.tsv) · [Raw launches](raw) · [9700X log](holds/block-00.log) · [Replay](REPLAY.md) · [Review](REVIEW.md)

## Four cases on the Ryzen 7 9700X

All numbers are per-file medians of 28 fresh `--wf-opt -O2` child processes. Each reference was measured again in the same rotations. Δ is the new median minus the matched private median. Both private controls agree in all four cases.

| File | Pad | Trial 4 private | Trial 4 shared | Trial 5 private | Trial 5 shared | Relink | Δ | Lower / tied / higher vs Trial 5 private |
|---|---:|---:|---:|---:|---:|---:|---:|---:|
| [00129.c](raw/00-first-1584.log) | 1584 | 139 | 141 | 139 | 141 | **138** | **−1** | 20 / 7 / 1 |
| [00176.c](raw/00-first-1584.log) | 1584 | 194 | 196 | 194 | 194 | **194** | 0 | 7 / 16 / 5 |
| [00168.c](raw/00-first-3168.log) | 3168 | 187 | 189 | 187 | 187 | **187** | 0 | 7 / 10 / 11 |
| [00129.c](raw/00-first-3696.log) | 3696 | 139 | 141 | 139 | 141 | **138** | **−1** | 18 / 5 / 5 |

The relink beat the previous shared-helper image in **all 56 paired launches** of 00129.c. Some launches exceeded a private control, including 11 of 28 for 00168.c. The [frozen decision](https://github.com/buster14a/buster-performance/blob/26797eca58/docs/measurements/startup-00129-7187-2027-01-01/PLAN.md) uses the difference of the two medians in each file and placement. A positive half-fault would have stopped the trial. The [paired signs](checks/pairs.tsv) and [four copy medians and middle observations](checks/copies.tsv) show how stable each result was.

## What accounts for two extra faults

On the frozen Trial 5 shared image (`t5s`), optimizer predefinitions reach three separate 64 KiB regions of direct code before lexing. The first instructions are in `wf_register_define`, `wf_register_define_ex` and `wf_pp_undef_id`. The same work stays in already reached optimizer regions on the private image. The shared build saves one read-only fault. **Three more instruction faults and one fewer data fault give the two-fault excess.**

The single change moves the eleven functions observed in those regions beside the optimizer entry. It reuses the same objects, profiles, pad, scripts, flags, runtime and helper boundary. Across both placements, the [ordered traces](sites.tsv) lose exactly those three fixed address and instruction pairs. Every remaining fixed pair stays in order. The layout change retains the one-fault read-only advantage.

The difference between Trials 4 and 5 alone could not show that. Both shared builds reach 23 executable regions on this file, through different paths. Sharing the directive helpers adds one early region of direct code while a shift in optimizer text saves one. Their net effect on 00129.c was zero. In the two header cases, the two-fault advantage over Trial 4 was already present in Trial 5.

## Limits

Gemini 4 Neon at [xhigh](checks/neon.json) reproduced the relink, ran the candidate traces and the one uninstrumented block, and independently recalculated the decisions. All **560 children** completed with zero major faults. The original four-way schedule uses the new image in the candidate position. The previous shared-helper image runs fifth in every rotation. This preserves the four primary positions but leaves the fifth position fixed. These are fault counts only.

The [static placement checks](build/checks.tsv) cover all eight pads. Other direct functions also [change windows](build/crossings.tsv), including the conditional preprocessor path. These four decisions say nothing about the remaining files or `-O0`. We did not run the full 3,536-case screen, object or diagnostic equivalence checks, or timing sweeps.

This [disposable investigation](https://github.com/buster14a/buster/issues/7187#issuecomment-8287665929) starts at [3134a7b648](https://github.com/buster14a/buster-performance/tree/3134a7b648/docs/measurements/directive-helpers-7187-2027-01-01). Production and the hold on #6915 are unchanged. The two walks remain separate.

---
Agent session: 6b37ec77-f700-83eb-8f9a-ca218e392072 (Codex thread ID, no share URL exposed)
Model: OpenAI / GPT-6

Agent session: mcp:b24093d5-1f1e-4310-baa7-e514ef032897 (T3 thread ID, private URL withheld)
Model: Google Antigravity / gemini-4-neon (thought_level=xhigh)
