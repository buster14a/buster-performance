# Which allocated tails can Wavefront share? — buster#5763

For [#5763](https://github.com/buster14a/buster/issues/5763) and [#5520](https://github.com/buster14a/buster/issues/5520). The short-return rule is the strongest candidate for the full comparison. It saves 9,008 bytes of SQLite code with no added transfers. General suffix sharing with the same branch constraint saves only 992 more and costs about 3.18 million more user cycles in K-Emit. All three rules protect dispatch.

This first part covers the [recount](census.md), the actual object sizes, focused checks and 9700X compiler counters. [The commands](steps.md) specify the inputs, prototypes and follow-on comparisons. The full compile sweep and paired runtime results still need to be evaluated before deciding whether to ship the change.

## Decision criteria

Start with the strict `-O2` driver on a cold, single-core compilation of `sqlite3.c`. The denominator here is the 547,629 function-body tokens in this B1 dump. The 9700X has an eight-wide retirement limit and 32 KiB of L1 instruction cache. At the observed instruction count and IPC, this is where the compiler spends its time. All counts below are p0 medians in millions except the ratios. Per-token values use user events.

| Build | User cycles | Kernel cycles | Instructions | Insns/token | Missed branches/token | IPC | Instructions / 8 | Mispredict exposure at 25.6–35 cycles |
|---|---:|---:|---:|---:|---:|---:|---:|---:|
| Base | 189.07 | 10.47 | 394.58 | 720.52 | 4.715 | 2.087 | 49.32 | 66.10–90.37 |
| Short returns | 189.28 | 10.38 | 395.29 | 721.82 | 4.696 | 2.088 | 49.41 | 65.83–90.01 |
| No extra hop | 193.67 | 10.38 | 398.80 | 728.23 | 4.896 | 2.059 | 49.85 | 68.63–93.84 |
| Extra hop outside loops | 192.94 | 10.36 | 398.61 | 727.89 | 4.894 | 2.066 | 49.83 | 68.61–93.80 |

`insns/8` is an optimistic throughput reference for this amount of work. Misprediction exposure overlaps other costs. Do not sum those columns. For the base, short, no-extra and extra-hop builds, Op-Cache misses were 34.94 / 35.54 / 36.12 / 36.05 M, and L2 data-cache accesses were 5.154 / 5.149 / 5.250 / 5.251 M. Both general passes execute about four million more instructions and miss about 0.1 M more branches than the base. The legacy `L1-icache-load-misses` alias counts undocumented event 0x81 on this CPU. [The timing guide](https://github.com/buster14a/buster/blob/efa06771c645c3a8c8e7e46de0f3f26d1d9bf397/docs/commands/wavefront-timing.md) explains why that event cannot establish an L1I effect.

[The current plan](https://github.com/buster14a/buster/issues/5520) sets `2f5b6515f` as the fixed reference at 227.6 M user and 24.3 M kernel cycles. It assigns B2 to #5620 (51.9 M measured, 43 M planned, 32–36 M floor), K-Emit to #5993 (16.2 M measured, no separate target) and the encoder to #5993 (3.0 M measured, 2.8 M planned). Kernel time was planned at 15.5 M with a floor of 2.5–4 M above 6.6 M. These are the plan's reference figures. The current base-to-trial comparison only charges the new work. It cannot claim earlier savings.

| Measured stage, M user cycles | Base | Short | No extra | Extra outside loops |
|---|---:|---:|---:|---:|
| K-LiveDCE | 19.901 | 20.071 | 20.045 | 20.032 |
| K-Match | 18.370 | 18.610 | 18.555 | 18.563 |
| K-RA | 28.141 | 28.291 | 28.665 | 28.525 |
| B2, all three together | 66.408 | 66.934 | 67.278 | 67.134 |
| K-Emit | 15.634 | 16.124 | 19.303 | 19.312 |
| K-Enc | 2.984 | 3.000 | 3.055 | 2.970 |
| K-RA + K-Emit + K-Enc | 46.769 | 47.404 | 51.039 | 50.827 |
| Consecutive counter reads, summed once per function | 0.125 | 0.125 | 0.125 | 0.125 |

The changes live in K-Emit, after K-RA has produced the layout. The direct changes to that stage are **+0.490 / +3.669 / +3.678 M cycles**. The older Sweep 3 row covered register allocation, frame and layout, with hypotheses of 18 / 28 / 35 M for O1 / O2 / O3. Even K-RA alone is around 28 M on this base. Comparing a half-million-cycle increment with an entire 28 M row would hide the cost already there. The current plan supersedes those hypotheses and explicitly defers #5763 until runtime shows a need. No part of the old row constitutes a new allowance.

All samples used the Ryzen 7 9700X under `exclusive.sh`, CPU 2 alone in its sibling list, performance governor. There are 28 rounds per counter group per build in rotating order, separate fresh processes with identical output checks. All 1,344 cold event readings had 100% scheduled time. These are counting runs, without sampling. The stage figures use separate instrumented drivers with a pinned user-cycle counter, read via RDPMC around the calls for the 1,692 emitted functions. No overhead subtraction. The grouped rows are medians of sums. Treat the stage boundaries as diagnostics, since probes and binary placement also move the timings. The earlier plan sampled by instruction address and has different stage boundaries. A p0 counter comparison cannot settle the 1% throughput gate.

## What each trial does

* **Short returns** (`fast`, [patch](kit/best.patch)). During K-Emit, look up an already emitted, complete 2–4-op block ending in `RET`. The 16-slot table uses a fingerprint of the preceding op only for the lookup. Compare every bit of both sequences in one masked AVX-512 comparison. A collision can lose a match. Keep the entry, potential fall-ins, blocks with incoming work emitted before their first op, page guards, blocks in cycles and protected functions. Require equal loop depth. The entire identical block includes the call operations. For a match, bind the branch label to the earlier copy. The shared epilogue includes the same frame and restores. No extra jump, prepass or scratch allocation.
* **No extra hop** (`zero`, [patch](kit/plan.patch), [planner](kit/plan.h) with `BUSTER_TAIL_EXTRA=0`). Group by destination, depth and the last two rows. Compare backwards four rows at a time, checking the target and heat class on a hit. Forbid outgoing edge moves on jump candidates, dispatch, irreducible functions, cuts inside argument packs or at a detached result, and several special expansions. A complete block with no possible incoming fallthrough or required incoming moves may alias a suffix label. Otherwise redirect a taken jump only to a suffix whose owner falls through to the common destination. Preserve the source prefix. The owner keeps its own incoming work before that label. Both may be entered through their original branches.
* **Extra hop outside loops** (`wide`, same planner with `BUSTER_TAIL_EXTRA=1`). Also allow a jump to a shared return or a jump to an owner that jumps again, only for equal-weight blocks at depth zero with neither block marked in a cycle. This measures the tradeoff if the issue's no-extra-jump condition is relaxed. It does not qualify as a no-extra-jump rule.

Keep the reference count separate from these transformations. The general planner has a finite table and chooses one owner and one cut per group. It can miss matches the short path finds. No trial equates different register assignments, frame offsets, widths, immediates or flags. [The independent audit](kit/check.h) verifies all observed choices with a scalar byte comparison and recomputes their heat and edge conditions.

## Encoded sizes

| Unit | Base `.text` bytes | Short | No extra | Extra outside loops |
|---|---:|---:|---:|---:|
| SQLite | 905,909 | 896,901 (−9,008) | 895,909 (−10,000) | 888,357 (−17,552) |
| lvm | 31,846 | 31,782 (−64) | 31,574 (−272) | 31,555 (−291) |
| raddbg | 3,406,642 | 3,405,250 (−1,392) | 3,399,682 (−6,960) | 3,381,442 (−25,200) |

These are section sizes after encoding, branch sizing and padding. For example, the short trial saves 9,041 bytes of SQLite function bodies and adds 33 padding bytes. Counting physical ops alone misses both alignment and the expansion of a single `RET` into an epilogue.

| Unit | Short, blocks / ops | No extra, blocks / ops | Extra allowed, blocks / ops | Sites needing an extra jump in the last trial |
|---|---:|---:|---:|---:|
| SQLite | 384 / 801 | 467 / 1,183 | 851 / 2,529 | 385 |
| lvm | 4 / 8 | 11 / 41 | 21 / 47 | 14 |
| raddbg | 60 / 124 | 410 / 1,271 | 1,091 / 3,428 | 689 |

The original SQLite and Lua hotspots are unaffected. Across all four builds, `sqlite3VdbeExec` stays at 46,049 bytes and `luaV_execute` at 23,501. `yy_reduce` is 22,661 / 22,661 / 22,474 / 21,656. `rd_frame` is 475,833 / 475,833 / 475,659 / 475,659. See [the layout and dispatch checks](census.md#dispatch-and-layout) and [object sizes](bytes/text.tsv).

## Correctness so far

The [focused test](kit/returns.c) fails on the base, where the three returns have label positions 4, 9 and 12. The short trial gives 4, 9 and 9 on the positive case and preserves all three labels in the negative cases. The in-tree version also failed without the change and passed with it. K-RA's verifier sees the original allocation, so it cannot certify the transformed program by itself.

The short trial passed all 14 default `wf_gates` gates, including the 1,837-object optimized check, RAD's eight tests, SQLite, Lua, ASan/UBSan/LSan and B2 execution. Each prototype matched the IR on 41,868 generated functions over 3,197,196 inputs. The separate MSan gate passed on the short trial. Base and short `buster-cc` objects were byte-identical. [Build and output hashes](checks/hashes.sha) identify the compared drivers and objects.

The table files are tab-separated aggregates from the census, ELF tools and PMU. `count` identifies the strict driver, `dump` the complete WFIR view. [Census totals](census/totals.tsv), [named functions](census/named.tsv), [limits](census/limits.tsv), [merge choices](bytes/merges.tsv), [symbol lengths](bytes/symbols.tsv), [compiler counter medians](compile/cold-rounded.tsv) and [stage medians](compile/stages.tsv) give the figures used here. The cold counter table retains the displayed precision of the original median printout.
