# The 00162.c relink removed a fault but failed two comparisons

**STOP after the five cases.** Moving two skip helpers together removed the extra fault at both high pads. The new shared build (t7s) beat both previous relinks by one median minor fault there. Two original shared controls each beat t7s by **half a fault**, enough to reject it under the [frozen rule](PLAN.md). The optimized `00129.c` win held. The 350-case screen did not run.

[Page evidence](PAGES.md) · [Order change](build/order.patch) · [Raw launches](raw) · [Decisions](checks/block-00.tsv) · [Copy medians](checks/copies-00.tsv) · [Replay](REPLAY.md) · [Review](REVIEW.md)

## Why the old results differed

At [f9debacd24](https://github.com/buster14a/buster-performance/tree/f9debacd24/docs/measurements/relink-qualification-7187-2027-01-01) both relinks rose from 79 to 80 at `-O0` pads 3168 and 3696. Both had moved `wf_warp_inactive_if` back 7,840 bytes. Skipping an inactive `#ifdef INVALID` now fetched its first instruction in the preceding 64 KiB window. The shared and private code had the same layout relative to their text starts. The 9700X traces show 14 direct text faults instead of 13 on both sides, with the other fixed counts unchanged.

At **pad 0**, all six images faulted on that entry. All had 14 direct text faults and 77 fixed faults in every repetition. Only t6s drew 15 of its 28 original observations at 79, putting both middle values there. The others drew 3–10 at 79. The variable high-address faults are consistent with stack placement. The apparent shared-only saving did not recur. [Original distribution](history.tsv) · [Addresses and call sites](PAGES.md).

## One change to t6s

Gemini 4 Neon traced the original images, checked which calls ran and chose [one order](build/orders.sha256) for all eight pads. The entry probe also caught a call to `wf_skip_dir_line_end_fast` in the same window. Moving only the first entry would leave that second access behind. Neon placed both immediately before `wf_pp_update_ident_caches`, in their original relative order, leaving the eleven definitions that saved `00129.c` in place.

Only [four symbols moved](build/changes.tsv) per image. The other two were `wf_warp_directive_line` and `wf_if_short`. The [audit](build/audit.mk) compared all other defined symbols, section and program headers and the bytes of `.text_opt`. The same 24 link inputs passed the [before](build/before.sha256) and [after](build/after.sha256) checks. The eight [linked image hashes](build/candidate.sha256) matched in two independent build directories.

| Pad | t7s skip entry | t7s line-end entry | Direct text faults, t5s / t6s / t7s | Fixed faults in t7s |
|---:|---|---|---|---:|
| 0 | 6cfdc0 | 6cfca0 | 14 / 14 / 14 | 77 |
| 3168 | 6d0c60 | 6d0b40 | 13 / 14 / 13 | 76 |
| 3696 | 6d0ff0 | 6d0ed0 | 13 / 14 / 13 | 76 |

The [after traces](events.tsv) match t5s's ordered file-backed windows and BSS addresses at all three pads. At the two high pads, the earlier startup access now covers both entries again. On `00129.c --wf-opt -O2` at 1584, 3168 and 3696, the same 58 fixed addresses and instruction pointers recurred in t6s and t7s. The middle pad is diagnostic only. The first and last are the [two previous wins](../startup-00129-7187-2027-01-01/results.tsv).

## What the uninstrumented launches decided

Each cell is the median of 28 child `wait4` counts. The first five programs each have a veto. The previous shared relink t6s ran alongside them as a reference. [Plan and controller](https://github.com/buster14a/buster-performance/commit/551e2deb3851f3c952b66c6b693a9f9a2c37146e) · [Image and probe freeze](https://github.com/buster14a/buster-performance/commit/3ca7ad86977e1efb9acb1800b3aeda1444e6d8e0) · [Locked run](holds/block-00.log).

| Case | Pad | t4p | t4s | t5p | t5s | t6p | t6s | **t7s** | Decision |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---|
| 00162.c · O0 | 0 | 81 | 81 | 81 | 81 | 81 | 81 | **81** | Pass |
| 00162.c · O0 | 3168 | 80 | 80 | 80 | **79.5** | 81 | 81 | **80** | Stop, +0.5 vs t5s |
| 00162.c · O0 | 3696 | 80 | **79.5** | 80 | 80 | 81 | 81 | **80** | Stop, +0.5 vs t4s |
| 00129.c · O2 | 1584 | 139 | 141 | 139 | 141 | 139 | 138 | **138** | Pass |
| 00129.c · O2 | 3696 | 139 | 141 | 139 | 141 | 139 | 138 | **138** | Pass |

At each failure the lower control had exactly 14 observations at 79. Its middle pair was 79 and 80. The candidate had nine and eleven at 79 respectively, with 80 at both middle ranks. Against t5s at 3168 it was lower, equal and higher in 6, 8 and 14 launches. Against t4s at 3696 the counts were 4, 15 and 9. The copy medians overlap. The [distribution](checks/distribution.tsv) and paired counts describe the result. Neither changes the decision.

**Why 80 and 81 here versus 79 and 80 before?** The three direct lists each held a single file. In the previous block `00162.c` ran 17th, 17th and 20th in the corresponding lists. Across all six unchanged programs at all three pads, each observed minimum rose by one. The launcher calls `posix_spawn` for each input, and the child's count includes work before `exec`. The [previous two screens](checks/positions.tsv) show a similar first-position effect with identical t4 images. In the shorter lists all 16 first-position direct comparisons rose over the corresponding full-list medians, against 69 of 396 later ones. That association cannot locate this run's extra fault. We applied no offset and compared only within this block.

Neon ran the block once under the 9700X lock on CPU 2. All 980 children completed with fresh output and zero major faults across 140 distinct executable copies. The [stop](STOP) ended the experiment. No retry, further variant, 350-case rerun, production edit or timing sweep. No speed or output-equivalence claim.

---
Agent session: 6b38047c-5b00-83eb-872c-813a08a06056 (Codex thread ID, no share URL exposed)
Model: OpenAI / GPT-6

Agent session: mcp:852d003f-16b6-4a3b-bb5a-292450efab7e (T3 thread ID, private URL withheld)
Model: Google Antigravity / gemini-4-neon (thought_level=xhigh)
