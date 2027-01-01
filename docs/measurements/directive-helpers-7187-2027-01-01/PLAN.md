# Directive helpers in one compiled lexer

This disposable [#7187 trial](https://github.com/buster14a/buster/issues/7187#issuecomment-8286077233) asks whether sharing the macro-definition and include helpers eliminates the extra child page faults of [Trial 4](https://github.com/buster14a/buster-performance/tree/71099b465a/docs/measurements/shared-lexer-readiness-7187-2027-01-01). Gemini 4 Neon at xhigh owns the candidate and an independent check of the evidence. Codex owns the control rebuild, measurement, review of the patch and publication. The compiler repository, both walks and the hold on #6915 stay unchanged.

## Comparison fixed before measurement

Use Buster `f52284f6477a5f5e152c898d10e7bf29f80410f1`, tree `ee0e46f44f4734fb1315e51768bea11fe3b11a1f`, and buster-performance `71099b465a314b1850dd631402507d63c24c3864`. Apply the frozen lexer patch before the directive change. Preserve static direct specialization and one compiled lexer in the candidate. Keep both sets of block profiles, symbol orders and link scripts, including `cc.ld`. No pad-specific tuning.

| Program | Direct object | Optimizer object | Purpose |
|---|---|---|---|
| t4p | Trial 4 | Private scanner, private helpers | Exact frozen matched control |
| t4s | Trial 4 | Trial 4 shared lexer | Contemporary reproduction of the starting point |
| t5p | New | Same private object as t4p | Matched control sharing the candidate's direct object |
| t5s | New | Shared lexer plus directive helpers | Only candidate |

A positive candidate median difference against the matched private control stops the experiment. Keep the same veto against frozen t4p. If both private binaries coincide, use the frozen observation for that single distinct control and show the duplicate as a copy check. The t4s comparison measures the incremental change and cannot rescue a miss.

## Order and stopping rule

1. Select the [four rows](prior.tsv) in Trial 4’s [stability table](../shared-lexer-readiness-7187-2027-01-01/tables/stability.tsv) with level 2 and 28 of 28 higher paired counts. Measure them as one block. These are four file-placement pairs across three files. Compute the four decisions together before admitting any other input.
2. Only a clean first block admits the full screen. At each of 0, 528, 1056, 1584, 2112, 2640, 3168 and 3696 bytes, test the 220 unbatched c-testsuite files and the seven-byte `int x;` fixture at both explicit levels. Use a separate decision for each file, placement and level. Stop at the first failing block. The full screen would contain 3,536 decisions. Do not pool the four preliminary measurements with it.
3. Only a clean full screen admits the object and diagnostic comparisons. Require exact agreement. Only then repeat the 9700X sweeps, with the [Trial 4 procedure](../shared-lexer-readiness-7187-2027-01-01/REPLAY.md) and an unrounded worst-case wall ratio of at most 1.01. No workload average can offset a loss.

Use the Ryzen 7 9700X under the shared lock on CPU 2 with its sibling offline and normal ASLR. Use the same [child launcher](../shared-lexer-7187-2027-01-01/tools/child-faults) instrument as Trial 4 and its prefix and environment padding. A launch is a fresh compiler process. Collect the child's `wait4` minor and major faults and require successful exit and a fresh nonempty output. Require zero major faults and agreement with the launcher's child totals. Exclude the launcher's own faults. Output contents and diagnostics wait for step 3.

Each program gets four distinct executable copies per placement. Use seven cycles of four orders, starting from 0,1,3,2 in the table's row order and adding the rotation index modulo four. In each cycle each program occupies each slot once and each ordered pair occurs once as immediate neighbours. Use copy `(cycle + rotation) % 4` for all programs in a rotation. This gives 28 launches per program and input, seven per copy. Compare the two within-program medians (positions 14 and 15, one-based) by integer sums. A difference of half a fault is a failure. No filtering, retests or alternate builds after a valid miss.

## Reproduction before the screen

The [build host](build/library.log) had upgraded its glibc package. The first link used the new static archive and reproduced none of the 16 compiler hashes. Re-linking those very same objects with only the old `libc.a` in a private library search directory restored all [16 hashes](build/frozen.sha256) and the alternate CRT image. The installed library was left alone. No compiler from the failed link enters the experiment.

[Source file hashes](sources.sha256) cover c-testsuite `5c7275656d751de0e68b2d340a95b5681858ed07` and the tiny input. [Probe hashes](probes.sha256) match the pinned Debian 13 build. [Upstream inputs](pins.sha256) are relative to this record.

---
Agent session: 6b37d9a8-0aa4-83eb-8bb1-f2c4ac8c1063 (Codex thread ID, no private share URL exposed)
Model: OpenAI / gpt-6.3-astra

Agent session: [private session](https://app.t3.codes/threads/b3daff85-79c6-4426-92d5-e5f035648cec/mcp%3Aaece5158-f4f0-4aa8-b21f-4f5ffb656145)
Model: Google Antigravity / gemini-4-neon (thought_level=xhigh)
