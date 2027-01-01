# The first child pays for the launcher's execve page

**The extra minor fault occurs before t7s starts.** On the Ryzen 7 9700X, all 216 first children faulted on the first instruction of glibc's `execve`. No later child did, including the 72 times `00162.c -O0` ran second. Reading that byte in the parent moved the charge out of the first child. The fixed compiler-image faults stayed identical within each pad.

[Issue #7187](https://github.com/buster14a/buster/issues/7187#issuecomment-8292028841) · [Trace and disassembly](trace/REPORT.md) · [Decision rule and uncertainty](RULE.md) · [Replay](REPLAY.md) · [Review](REVIEW.md)

**Keep t7s stopped.** The first-position charge explains the change in absolute counts between the old multi-file lists and the singleton lists. In the [stopped screen](../startup-00162-7187-2027-01-01/README.md) every program ran first. A common shift cannot explain a relative loss there. Variable stack faults can move the middle ranks of a 28-launch sample. This study cannot label either historical half-fault veto false.

## Why one predecessor suffices

`posix_spawn` starts the child in the launcher's address space. The first child touches glibc's `execve` code page while setting up its own exec. Its task gets the fault, which `wait4` counts. After exec the launcher retains the mapping for subsequent spawns. The [pre-exec records](trace/tables/preexec-sites.tsv) put the fault address and IP at libc `+0xe6e00`. It follows the position even when a filler is first.

| Child count component | First | Second or later |
|---|---:|---:|
| Temporary spawn stack | 1 | 1 |
| Entry to glibc execve | **1** | **0** |
| Kernel argument-page charge outside perf | 1 | 1 |
| Fixed t7s image at pad 0 | 77 | 77 |
| Fixed t7s image at either high pad | 76 | 76 |
| Additional stack faults after exec | 0–2 | 0–2 |

Use one image row for the relevant pad. The high pads touch 13 direct text regions instead of 14. All three placements have four read-only and 59 BSS faults. A separate [post-trace argument-page test](tables/gap.tsv) explains the one-count difference between perf and `wait4`. No count was subtracted in any decision.

## Two checks without tracing

**Pinned launcher.** Each [matched round](tables/positions.tsv) used the same physical executable, target path, argument and environment sizes, list length and members. F places the target first, B second, L at its former position. Thirty separately locked blocks ran 28 rounds per pad, rotating four fresh copies and all six orders. The median of block median differences was **+1, +1, 0** for F−B, F−L and B−L at every pad. The table shows the corresponding paired means in minor faults with pointwise 95% Student intervals over blocks.

| Pad | L position | F−B | F−L | B−L |
|---:|---:|---:|---:|---:|
| 0 | 17 of 23 | 1.006 [0.958, 1.054] | 1.004 [0.942, 1.065] | −0.002 [−0.060, 0.055] |
| 3168 | 17 of 25 | 1.024 [0.963, 1.084] | 1.045 [0.986, 1.105] | 0.021 [−0.040, 0.083] |
| 3696 | 20 of 28 | 0.985 [0.913, 1.056] | 0.998 [0.933, 1.062] | 0.013 [−0.063, 0.089] |

[Sign counts](tables/effects.tsv) · [All target counts](tables/histogram.tsv) · [Order strata](tables/orders.tsv) · [Raw blocks](records/P000)

**Parent-only read.** A [disposable launcher](touch/probe.patch) read one byte from the `execve` entry or from a function it had just called. Both arms used the same launcher binary. The control read of `posix_spawn_file_actions_addopen` uses an already resident page. It matches the probe, counter reads and logging. The trace identifies which code page to test. The read cost the parent exactly one minor fault **3,024/3,024** times for `execve` and **0/3,024** for the control. Across 12 [separate untraced blocks](touch/PLAN.md), the first target's mean fell by about one fault. All six intervals for the change at second and later positions include zero.

| Pad | Reduction for first target | F−B after parent read |
|---:|---:|---:|
| 0 | 0.991 [0.856, 1.126] | −0.018 [−0.090, 0.054] |
| 3168 | 1.018 [0.872, 1.164] | 0.060 [−0.107, 0.226] |
| 3696 | 0.967 [0.854, 1.080] | 0.024 [−0.097, 0.144] |

Positive reductions are control minus primed child counts. Across all lists, [launcher totals at exit](tables/transfer.tsv) averaged 88.5618 in the control and 89.5625 with the read. The first child's mean fell by 1.000, while the mean for remaining children changed by less than 0.004 at each pad. These extra summaries include fillers.

[Parent observations](tables/parent.tsv) · [Paired effects](tables/touch-effects.tsv) · [Block sums](tables/touch-sums.tsv) · [Raw blocks](touch/records)

## What the offline rule changed

The [precommitted comparison](https://github.com/buster14a/buster-performance/blob/1f922acee5dfd3d2668db5187c58ed40f18fa41f/docs/measurements/startup-position-7187-2027-01-01/PLAN.md) flags a mean increase **strictly above half a fault**, keeping the same 28 launches and five vetoes. A single flag among 25 comparisons rejects the screen. On **198 protocol-valid held-out A/A screens**, it falsely vetoed **2/198** (1.01%, 95% Wilson 0.28–3.61%). The old higher-median test vetoed **111/198** (56.06%, 49.10–62.79%). All 200 were acquired and retained. Two screens each had one launcher major fault. Including them gives 2/200 and 112/200. No compiler child incurred a major fault.

Both methods caught all specified historical increases. The proposed rule missed the `00162.c` one-fault regression in **0 of 2 acquisitions** (95% interval 0–65.76%) and the `00129.c` two-fault regression in **0 of 3** (0–56.15%). These historical samples are small. Injecting a uniform one-fault increase offline gave **0/198 missed cases at each placement** (0–1.90% each) but sometimes missed a particular control. [Full analysis](RULE.md).

The separate optimized strict win stopped every identical-build screen under either method. Reducing false vetoes alone cannot meet that requirement. No production edit, change to a gate, timing sweep, qualification retry or change to the #6915 hold.

---
Agent session: 6b382279-9e9c-83eb-b889-15293a283061 (Codex thread ID, no private share URL exposed)<br>
Model: OpenAI / GPT-6

Agent session: mcp:196ce2b5-61cf-4a25-8bb8-2cbfd5e0c176 (T3 thread ID, private URL withheld)<br>
Model: Google Antigravity / gemini-4-neon (thought_level=xhigh)
