# Sharing directive helpers did not eliminate the extra faults

**Stop at the first screen.** On the Ryzen 7 9700X, `00129.c` still took **141 median child faults against 139** for each private control, at both 1584 and 3696 bytes. The two files that include `<stdio.h>` improved by two faults relative to the original shared lexer and passed. Neither offsets the two failed decisions.

[Raw launches at 1584](raw/00-first-1584.log) · [3168](raw/00-first-3168.log) · [3696](raw/00-first-3696.log) · [Decisions](results.tsv) · [Hardware log](holds/block-00.log) · [Patch](build/helpers.patch) · [Replay](REPLAY.md)

## Four optimized comparisons

Each number is the median of 28 unbatched `--wf-opt -O2` child processes. Each comparison uses the same source and placement. The final column counts paired launches of the new candidate against its matched private control.

| Input | Pad | Trial 4 private | Trial 4 shared | New private | New shared | Δ vs new private | Lower / equal / higher |
|---|---:|---:|---:|---:|---:|---:|---:|
| [00129.c](https://github.com/c-testsuite/c-testsuite/blob/5c7275656d751de0e68b2d340a95b5681858ed07/tests/single-exec/00129.c) | 1584 | 139 | 141 | 139 | 141 | **+2** | 0 / 0 / 28 |
| [00176.c](https://github.com/c-testsuite/c-testsuite/blob/5c7275656d751de0e68b2d340a95b5681858ed07/tests/single-exec/00176.c) | 1584 | 194 | 196 | 194 | 194 | 0 | 7 / 8 / 13 |
| [00168.c](https://github.com/c-testsuite/c-testsuite/blob/5c7275656d751de0e68b2d340a95b5681858ed07/tests/single-exec/00168.c) | 3168 | 187 | 189 | 187.5 | 187 | −0.5 | 9 / 14 / 5 |
| 00129.c | 3696 | 139 | 141 | 139 | 141 | **+2** | 0 / 3 / 25 |

The [selection](prior.tsv) came from [Trial 4](https://github.com/buster14a/buster-performance/tree/71099b465a/docs/measurements/shared-lexer-readiness-7187-2027-01-01). Those four file-placement pairs were higher on all 28 earlier observations. The first two numeric program columns above are **new measurements of the frozen binaries** in the same rotations as the candidate. Their absolute counts can differ from the historical ones. The old shared image again had a median excess of two in every row.

The [plan](PLAN.md) preceded measurement. The test used normal address randomization, four independent executable copies per program, seven rounds of four balanced orders and the original `wait4` probe. All **448 children** completed with zero major faults. The deciding statistic subtracts program medians. A positive result of any size stops the trial. A launcher total, an average across files or a majority of paired signs cannot change the decision.

**The result holds across copies.** For `00129.c`, all four candidate copies had a median of 141 at each placement. The matched private copies had medians of 139 at pad 1584 and 139 or 140 at pad 3696. [Per-copy medians](checks/copies.tsv) · [Review and independent replay](REVIEW.md)

## What changed

The [six-file delta](build/helpers.patch) after Trial 4 makes 15 macro-definition and include entry points available to both compilation units. It keeps one compiled lexer and all 1,428 functions that refer to static direct storage. The new private control uses the same direct object as the candidate and the frozen private optimizer object. Both programs keep their respective Trial 4 symbol orders, block profiles and link scripts. [Static checks](SOURCE.md) cover the interface and the three private callers needed for direct specialization.

`00129.c` defines and then undefines `s` without including a header. The [linked addresses](checks/functions.tsv) put registration, removal and optimizer predefinition work in several 64 KiB regions. Sharing reduces the optimized text by 77,280 bytes at pad zero but still requires calls into separated regions. The [call sites](checks/calls.tsv) suggest why size alone did not settle the fault count. These counts do not identify the faulting instructions or decide a different layout.

## Where the trial ended

The [stop receipt](STOP) rules out the full 220-file and `int x;` screen, object and diagnostic comparisons, and the 1% worst-case timing sweeps. None ran. The eight offsets were checked statically for all four builds. Only the four selected cases were run. There is no correctness or speed verdict.

Run `make replay` here to check the data. A successful replay reproduces the rejection. `make replay REQUIRE_PASS=1` fails by design.

This is disposable evidence for [buster14a/buster#7187](https://github.com/buster14a/buster/issues/7187). Production source and the #6915 hold remain unchanged. The two walks stay separate.

---
Agent session: 6b37d9a8-0aa4-83eb-8bb1-f2c4ac8c1063 (Codex thread ID, no private share URL exposed)
Model: OpenAI / gpt-6.3-astra

Agent session: [private session](https://app.t3.codes/threads/b3daff85-79c6-4426-92d5-e5f035648cec/mcp%3Aaece5158-f4f0-4aa8-b21f-4f5ffb656145)
Model: Google Antigravity / gemini-4-neon (thought_level=xhigh)
