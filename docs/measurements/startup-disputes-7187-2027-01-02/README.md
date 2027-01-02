# Each rule flagged one startup increase that did not repeat

Neither comparison shows an extra compiler page fault. On the [original 9700X block](../relink-qualification-7187-2027-01-01) the **median rule gave a false positive on `00068.c`**. The **offline mean rule gave a false positive on `00181.c`**. In the new traces, every difference between paired targets came from stack accesses after exec. The [untraced check](UNTRACED.md) found no sustained increase.

| `-O0`, t6s minus t6p | Original median | Original mean | Median rule | [Offline mean rule](../startup-position-7187-2027-01-01/RULE.md) | Fixed faults, t6p → t6s | Untraced mean Δ [95% CI] |
|---|---:|---:|---|---|---:|---:|
| `00068.c`, pad 0 | +1 | +7/28 | False positive | Correctly did not flag | 54 → 54 | −0.0095 [−0.0888, +0.0698] |
| `00181.c`, pad 1056 | 0 | +16/28 | Correctly did not flag | False positive | 25 → 25 | 0.0000 [−0.0705, +0.0705] |

These judgments concern a **repeatable extra fault** in two preselected comparisons against the equally tuned private build. Both rules calculated their statistics correctly. The old rule flags any higher median. The proposed rule flags a sum above 14 in 28 matched launches. The latter remains offline. These examples cannot choose a gate or estimate its screen-wide error rate.

[Plan](PLAN.md) · [Original ranks and sums](tables/ranks.tsv) · [Trace reconciliation](trace/tables/reconciliation.tsv) · [Fixed sites](trace/tables/fixed-sites.tsv) · [Stack sites](trace/tables/variable-sites.tsv) · [Untraced blocks](tables/blocks.tsv) · [Replay](REPLAY.md) · [Review](REVIEW.md)

## Why the rules disagreed

* **00068.c.** Fifteen private counts were 56. Both middle observations were still 56. Only six shared counts were 56, so both middle observations were 57. In 30 fresh untraced blocks, the shared median was higher four times and lower twice. The sum across 840 pairs was −8.
* **00181.c.** Both arms had fifteen 28s. The shared arm had eight fewer 27s and eight more 29s, enough to move the total by +16 while both medians stayed 28. This held in direction for all four original copies. On fresh copies the mean difference changed sign with order and the totals were equal at 23,337 each. The largest new 28-pair increase was +14, a tie at the strict threshold.

The historical logs contain counts without fault addresses. The attribution rests on the same binaries, input order and launch footprint in the new trace, with separate untraced confirmation. The new data do not recover individual historic stack addresses.

## What the child paid for

The [archived schedule](trace/pins/schedule-28.tsv) placed the disputed files fourth of 23 and 21st of 29. Both lists started with `00062.c`. Neon traced 28 rounds per arm and pad across [seven CPU-2 holds](trace/holds), with the same four physical copies per arm and pad throughout. Each copy ran seven times. The schedule kept the two arms' original slot numbers, relative order and copy indices, with 14 pairs in each order. The other four arms were omitted. The original qualification was never retried.

| Child minor faults per target | 00068.c, both arms | 00181.c, both arms |
|---|---:|---:|
| Launcher spawn stack before exec | 1 | 1 |
| Launcher's glibc `execve` entry | 0 | 0 |
| Constant `wait4` excess over perf | 1 | 1 |
| Compiler instruction fetches | 6 | 14 |
| ELF header and other read-only data | 4 | 4 |
| BSS | 44 | 7 |
| Stack after exec | 0–2 | 0–2 |
| **Total** | **56–58** | **27–29** |

* **Launcher.** Each of the 2,912 children faulted on the temporary spawn stack at libc `+0x12072a`. The [second pre-exec fault](trace/tables/preexec-sites.tsv), a fetch at libc `+0xe6e00`, occurred in 112/112 first children and 0/2,800 later ones. Neither target paid it. The launcher's own faults are outside the child measurement.
* **Counter difference.** Every child had one more minor fault in `wait4` than in the period-one perf stream. This matches [the earlier argument-page test](../startup-position-7187-2027-01-01/trace/REPORT.md#why-perf-counts-one-fewer-than-wait4) with 332 string bytes on the same running kernel. This is a separate, unsampled charge. No events or samples were reported lost.
* **Stack.** User calls, pushes and stores, plus kernel writes, faulted on zero, one or two pages in the child's mapped stack. [The traced sums](tables/events.tsv) were 16 → 20 and 18 → 21 stack faults. Those +4 and +3 differences explain the traced total differences exactly, including [every individual pair](trace/tables/rounds.tsv). No other variable class contributed.

## A different first reader on the same page

A diff by symbol [shows one unmatched read on each side](trace/tables/fixed-diff.tsv). Both reads fault on virtual page **`0x432000`**. Neither is an instruction fetch. The changes in the first reader and sequence number repeat in every copy at both placements.

| Input | t6p, `wf_engine_init_ex+0x963` | t6s, `memcpy+0x53` | Other fixed events matching in order |
|---|---|---|---:|
| 00068.c | 13th, `0x432720` | 29th, `0x4320d8` | 53/53 |
| 00181.c | 9th, `0x432724` | 12th, `0x4320d8` | 24/24 |

The [disassembly](build/sites.txt) shows the direct token table moving from `0x432720` to `0x42ef60` as `.cc_ro` moves down by `0x37c0`. In t6s the table lies in the same aligned 64 KiB region as an earlier `strcmp` read at `0x4244f8`. The table read no longer faults. Later `wf_materialize_baked_pp_cold` passes the direct macro array at `0x4320d8` to `memcpy`, which faults on the first vector load. In t6p that array starts at `0x435898` in the region already reached by the token read. This fits adjacent-page mapping. The [host](trace/host_info/env.txt) did not expose its fault-around setting.

[All 2,426 direct functions](tables/layout.tsv) match in size and section-relative offset at each pad. The direct text base moves down by `0x20000`. [After accounting for relocation](tables/sites.tsv), every other fault has the same access type, offset and instruction in order. The 54 and 25 fixed faults involve 51 and 24 distinct 4 KiB virtual pages respectively. A BSS page can fault twice. Perf identifies the faulting addresses. It cannot count all resident pages from these events.

**Scope.** The original [STOP](../relink-qualification-7187-2027-01-01/STOP) stands. In particular, `00181.c` also had a separate median loss against t4p. This study judges only t6s against t6p. No new layout, production edit, change to gates, timing or qualification retry. t7s and [#6915](https://github.com/buster14a/buster/pull/6915) remain on hold.

---
Agent session: 6b38a4c7-790c-83eb-8c94-5fb9c4ab3064 (Codex thread ID, no share URL exposed)<br>
Model: OpenAI / GPT-6

Agent session: mcp:89f209cb-81f5-47ba-9814-f93e90b7930e (T3 thread ID, private URL withheld)<br>
Model: Google Antigravity / gemini-4-neon (thought_level=xhigh)
