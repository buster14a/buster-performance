# The relink fails the individual-file fault limit

**STOP after the first block on the Ryzen 7 9700X.** The [frozen relink](../startup-00129-7187-2027-01-01) had more median child minor faults than the equally tuned private lexer in **10 of 206 direct comparisons**. Five rose by one fault and five by half a fault. Either increase was enough to reject this build.

[Decisions](results.tsv) · [Every increase](summary/increases.tsv) · [Raw launches](raw) · [Per-copy medians](checks/copies-00.tsv) · [Host log](holds/block-00.log) · [Replay](REPLAY.md) · [Review](REVIEW.md)

The [plan and programs](https://github.com/buster14a/buster-performance/commit/3b8914c5c0177ea1a15785ec8c55ead474d49e03) and [controller](https://github.com/buster14a/buster-performance/commit/167ae13739726135df751da9fbbb2b623468cacd) were fixed before measurement. All five controls retained a veto. The first block covered 72 different sources. It combined the 72 [prior direct failures](direct.tsv) across 60 files with the 18 [conditional files](conditional.tsv) at both levels and all eight placements. Ten direct comparisons occur in both lists and were measured once.

## What failed

A row is one source, level and placement. A row can rise against several controls. The 99 positive differences affected **88 of 350 rows**. The first two lines below divide the direct rows without double counting.

| First block | Rows | Higher than tuned private | Higher than any private | Higher than any control |
|---|---:|---:|---:|---:|
| `-O0`, prior increases | 72 | 5 | 12 | 18 |
| `-O0`, other conditional cases | 134 | 5 | 25 | 33 |
| `--wf-opt -O2`, all conditional cases | 144 | 0 | 0 | 37 |
| **Total** | **350** | **10** | **37** | **88** |

**The new control matters.** It alone caught nine rows. On [00068.c at pad 0](raw/00-f0-0.log), the relink and all four original controls measured 57. The tuned private lexer measured 56. The candidate was lower in 4 paired launches, tied in 11 and higher in 13. The [middle observations](checks/copies-00.tsv) were 57 and 57 versus 56 and 56. The gate uses those medians even when the four copy medians overlap, as they do for all ten increases against the tuned private build.

**The original controls matter too.** On 00162.c at [3168](raw/00-f0-3168.log) and [3696](raw/00-f0-3696.log), both relinks measured 80 at `-O0` and all four originals measured 79. Every candidate copy had a median of 80, above every original copy at both pads. At pad 0, only the candidate measured 79 and the other five measured 80. The prior separated case, 00149.c at 3696, tied at 65 across all six programs.

**The optimized results depend on the comparison.** No optimized row rose against a private build. Of 144 rows, 36 rose against the shared lexer from Trial 4 and one against the shared helpers from Trial 5. The largest increase was 107 against 105 for 00063.c at [2112](raw/00-f2-2112.log) and [3168](raw/00-f2-3168.log). The sole increase over Trial 5 shared was 116 against 115.5 on 00152.c at 1584. [Counts by reference](summary/controls.tsv) · [Counts by placement and input group](summary/totals.tsv)

## What was measured

The [Debian rebuild](build/rebuild.log) and [Neon’s independent rebuild](build/neon-rebuild.log) matched all 40 original executable hashes from Buster `f52284f647`. They produced the same eight [new private images](build/private.sha256). The [private order change](build/pair.patch) gives both relinks the same 2,426 direct function offsets. It also brings the three outlying private optimizer helpers beside the eight already in startup regions. The private control has two lexer cores. The candidate retains one, the 15 shared helpers and the separate walks. The [address table](build/sites.tsv) shows where conditional code moved. These uninstrumented counts cannot identify which page or instruction caused an increase.

Gemini 4 Neon at [xhigh](checks/neon.json) ran one interleaved block under the host lock on CPU 2. All **58,800** fresh children completed with zero major faults. Each median uses 28 child `wait4` counts, seven per executable copy. The [reader](decide.c) compares the sum of ranks 14 and 15 for each program. No measurement was dropped or repeated.

The [stop](STOP) ended this disposable [#7187 qualification](https://github.com/buster14a/buster/issues/7187). The full 3,536-case screen including `int x;`, object and diagnostic comparisons, and 1% timing sweeps did not run. There is no speed verdict. No production changes, shared walks or changes to the hold on #6915.

---
Agent session: 6b37f6f0-26c0-83ed-b924-d607c5a5307f (Codex thread ID, no share URL exposed)
Model: OpenAI / GPT-6

Agent session: mcp:852d003f-16b6-4a3b-bb5a-292450efab7e (T3 thread ID, private URL withheld)
Model: Google Antigravity / gemini-4-neon (thought_level=xhigh)
