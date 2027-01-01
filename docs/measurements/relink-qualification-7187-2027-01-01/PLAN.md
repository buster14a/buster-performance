# Qualification of the frozen relink

The [four optimized cases](../startup-00129-7187-2027-01-01) were a first screen. This [disposable follow-up](https://github.com/buster14a/buster/issues/7187#issuecomment-8288532863) asks whether that exact relink can pass the individual-file rule. No source changes to Buster, no shared walks, no change to the hold on #6915.

## Freeze before the first launch

Start from buster-performance `101f94fc649681d204db89cf10d1df139bed905b`, Buster `f52284f6477a5f5e152c898d10e7bf29f80410f1`, tree `ee0e46f44f4734fb1315e51768bea11fe3b11a1f`. Preserve the two block profiles, private and shared linker scripts, pad objects, compiler and static runtime. [Source pins](pins.sha256) · [Rebuild](build/rebuild.log) · [Order change](build/pair.patch) · [Link](build/link.log) · [Static audit](build/audit.tsv).

| Program | Direct object | Optimizer | Order |
|---|---|---|---|
| [t4p](build/frozen.sha256) | Trial 4 | Private lexer | Original pair |
| [t4s](build/frozen.sha256) | Trial 4 | Shared lexer | Original candidate |
| [t5p](build/trial.sha256) | Trial 5 | Same private object as t4p | Original pair |
| [t5s](build/trial.sha256) | Trial 5 | Shared lexer and 15 directive helpers | Original candidate |
| [t6p](build/private.sha256) | Trial 5 | Same private object as t4p | Matched direct move and private startup packing |
| [t6s](build/layout.sha256) | Trial 5 | Same shared object as t5s | Passing relink from 101f94fc64, sole candidate |

**All five controls have independent vetoes.** This keeps both original private comparisons, both shared comparisons in the [old reader](../startup-00129-7187-2027-01-01/decide.c), and adds t6p. Report the candidate minus each control separately. No historical count substitutes for a simultaneous control.

## Equal treatment of the private scanner

Neon identified a gap in moving only the eleven unmangled symbols. At `-O2` the private program calls its own definitions. The [earlier traces](../startup-00129-7187-2027-01-01/sites.tsv) show `wf_opt_cli_take` and `wf_opt_init_cold` already reaching the 64 KiB windows at 0x700000 and 0x710000. The private `wf_unregister_define` still incurs a separate first touch at 0x780000 on 00129.c at pads 1584 and 3696. Moving all eleven private definitions to the private lazy-definition anchor would pull eight out of the early windows.

Use the same direct change on both sides. The first 2,574 order entries are identical after moving the eleven functions before `wf_register_define_lazy`. The two text sections start at 0x540000 and 0x560000. All 2,426 direct functions agree in name, size and section-relative offset at every pad.

For the private optimizer, leave its eight early definitions at their original addresses. Move just the other three, `wf_t1s_update_kind`, `wf_t1s_lookup_ro` and `wf_unregister_define`, in their private order immediately after `wf_pp_update_ident_caches`, the last of the eight. [All three fit](build/sites.tsv) inside 0x710000 at every pad. Both original first-touch entries stay put. This is one order for all eight pads, with no search over results. The source, walks, objects, link scripts and other flags do not change. The new private order also shifts other optimizer functions. The [audit](build/audit.mk) counts those moves and checks that the optimizer section size changes by at most 64 bytes. Address placement alone cannot prove a fault saving.

## Stop at the first failing block

1. **One interleaved focus block.** Take [all 72 prior direct increases](direct.tsv) at their original placements, including the sole case with separated copy medians, 00149.c at 3696. Add [all 18 conditional files](conditional.tsv) at both levels and all eight pads, including the 40 `#if` lines in 00075.c and the nested conditions in 00188.c. Count literal `#if`, `#ifdef`, `#ifndef` and `#elif` lines in each pinned primary source, without preprocessing. Ten direct pairs overlap. The [350 unique decisions](focus.tsv) cover 206 direct and 144 optimized cases. Every rotation covers this same panel. Score the complete block once, before admitting any other input.
2. **Only after a clean focus block**, measure all 220 files and the seven-byte `int x;\n` in 16 new blocks. Use explicit `-O0` first, then `--wf-opt -O2`, at pads 0, 528, 1056, 1584, 2112, 2640, 3168 and 3696 in that order. Score each 221-case block before the next, 3,536 decisions if complete. Keep the focus observations separate.
3. **Only after a clean full screen**, compare objects byte for byte and check command status and diagnostics by the [Trial 4 method](../shared-lexer-readiness-7187-2027-01-01/REPLAY.md). Any mismatch stops the trial.
4. **Only after equivalence**, run full 9700X timing comparisons at both levels, including the original drivers, matched control and frozen references. Use all eight corpora and eight placements, plus unbatched ctest220 and `int x;`. The unrounded worst wall ratio must be at most 1.01, with the sweep's own retest rule. No timing inference from the fault screen.

Gemini 4 Neon at [xhigh](checks/neon.json) operates the uninstrumented screen under the shared lock on the Ryzen 7 9700X. One hold per complete comparison block, pinned CPU 2 alone with its sibling offline, 4 KiB pages and ASLR 2. Use the same [launcher and placement checker](probes.sha256), 53-byte absolute stage path, padded environment, and fresh tmpfs copies. Verify all 48 executable hashes, 221 [sources](sources.sha256), lists and controller before and after each block. Require every child to exit successfully with fresh nonempty output, zero major faults and complete receipts. Discard output without comparing contents. Invalid evidence is an error.

Retain 28 fresh children per program and decision, four distinct executable copies per program and placement, seven children per copy. Rotate all six programs using the Williams row `015243` with the table numbered from zero. For sample `4c+r`, use copy `k=(c+r)%4`, adding `(c+[0,1,3,4][k])%6` modulo six to the row. Each copy sees all six rotations once, then one extra. The four extra rotations form two reverse pairs. Each arm precedes every other arm 14 times and follows it 14 times. Slot counts and ordered neighbour counts are four or five. No arm is fixed.

For each file, placement, mode and program, sort the child's own `wait4` minor-fault counts. Compare the sums of observations 14 and 15 as integers. **Any increase, even half a fault against one control, vetoes the relink.** No pooling, averaging across files or placements, filtering, retries, new variants or downstream work after a valid loss. Publish the outcome and raw receipts, and address review on the evidence.

---
Agent session: 6b37f6f0-26c0-83ed-b924-d607c5a5307f (Codex thread ID, no share URL exposed)
Model: OpenAI / GPT-6

Agent session: mcp:852d003f-16b6-4a3b-bb5a-292450efab7e (T3 thread ID, private URL withheld)
Model: Google Antigravity / gemini-4-neon (thought_level=xhigh)
