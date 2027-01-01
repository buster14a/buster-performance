# Where the regressions start

The first loss is already in [#7195 Embed](https://github.com/buster14a/buster-performance/blob/aa5ca94d29/docs/measurements/dormant-optimizer-7195-2027-01-01/RESULTS.md), before lexing. The next loss occurs when one scanner has to serve two separate engines on the inherited layout. The [timing decision](RESULTS.md) keeps both losses visible. The [separately trained private scanner](MATCHED.md) provides the closest comparison on the final layout method. This page separates the costs that can be isolated from those that move together.

## The cost of the whole compile

These are measured, single-core, fresh-process counts at pad zero over an existing object on the Ryzen 7 9700X. The final rotations [packed0 and packed2](tables/counts.tsv) each interleave four programs. Each program has 32 readings per group. Whole cycles are medians of the sum in each reading. User and kernel columns are separate medians.

For comparison with #7187, divide by the [December 26 PP token counts](checks/work-reference.tsv), 689,270 for SQLite and 199,255 for shell. These are historical denominators for both modes. The trial does not assume that the optimized compiler consumed precisely those token counts.

| Source and mode | Program | Instructions / token | Branch misses / token | User IPC | User + kernel, M cycles | Whole, M cycles | Faults |
|---|---|---:|---:|---:|---:|---:|---:|
| SQLite `-O0` | cc | 152.08 | 0.755 | 2.314 | 45.291 + 2.963 | 48.279 | 245 |
| | Embed | 152.01 | 0.748 | 2.320 | 45.159 + 2.940 | 48.112 | 243 |
| | packed | 151.67 | 0.749 | 2.319 | 45.086 + 3.003 | 48.086 | 244 |
| shell `-O0` | cc | 184.57 | 0.875 | 2.326 | 15.814 + 1.713 | 17.521 | 103 |
| | Embed | 184.45 | 0.875 | 2.317 | 15.862 + 1.698 | 17.571 | 101 |
| | packed | 184.21 | 0.875 | 2.330 | 15.755 + 1.694 | 17.445 | 102 |
| SQLite `-O2` | opt | 539.30 | 3.462 | 2.070 | 179.584 + 8.726 | 188.378 | 755 |
| | Embed | 539.27 | 3.477 | 2.063 | 180.162 + 8.783 | 188.890 | 768 |
| | packed | 536.27 | 3.529 | 2.065 | 179.040 + 8.709 | 187.788 | 767 |
| shell `-O2` | opt | 555.56 | 3.043 | 2.228 | 49.680 + 4.335 | 54.005 | 443 |
| | Embed | 555.51 | 3.044 | 2.226 | 49.718 + 4.365 | 54.101 | 456 |
| | packed | 552.82 | 3.053 | 2.250 | 48.958 + 4.327 | 53.272 | 454 |

The original direct driver's 1% budget is 0.700 cycles per reference token on SQLite and 0.879 on shell. Another 0.01 mispredictions per token costs 0.256–0.350 cycles at 25.6–35 cycles per miss. At eight retired operations per cycle, the candidate's 100.927 M / 35.132 M direct operations require at least 12.616 M / 4.391 M user cycles for that work. The analogous optimized floors are 43.850 M / 13.025 M. Execution, branch recovery and cache effects can overlap. These estimates cannot be added to predict a new throughput ceiling.

Zen 5's 32 KiB L1I must accommodate more than the four main lexer functions, which alone occupy [14,809 bytes](checks/sizes.tsv) in the final build. [The cache table](tables/cost.tsv) reports hardware events, including accesses that hit in L2. The [frozen optimizer](https://github.com/buster14a/buster/blob/f52284f647/src/buster/app/drivers.flags) and Embed lack the optimizer AutoFDO block profile, ordered sections and function order that `packed` introduces. The following differences include that new placement method. For SQLite at `-O2`, L1I misses fell from 23.584 M to 20.899 M and Op Cache misses from 35.061 M to 32.806 M. L2 data requests / hits changed from 4.998 / 4.493 M to 5.060 / 4.574 M. At pad zero, optimized SQLite has 12 more faults and shell 11 more against the standalone driver. Embed already has 13 more on each. Relative to Embed, the final package has one and two fewer respectively. SQLite branch misses also increased from 3.462 to 3.529 per reference token despite the cache gains. The no-increase requirement is checked separately on tiny jobs. Wall time alone cannot identify any one of these causes.

The [per-copy medians from the actual sweeps](tables/resources.tsv) reinforce the distinction between time and faults. Over the standalone optimizer the final release adds 7 to 24.25 faults per **batch**, across all 64 optimized cells. Embed already adds 6.75 to 13.5. The final direct route ranges from −1 to +3 faults per batch. These counts include the execution environment of the batched measurements. The fresh-process startup results below use different jobs and output state.

## Startup before lexing

[Embed's handoff](build/controls7195/embedded.patch) calls `wf_libc_need()` and then exits through libc. In the [debugger](checks/startup-order.tsv), the return address at `wf_cc_start_glibc` on `int x;` is in `wf_cc_exec_opt_cold`, before the first tile core. The first sampled libc-start fault occurs at [event 9](faults/embed2-2.txt). The frozen optimizer and the final candidate reach the lexer without starting libc on this input.

**Controlled change.** Keep two lexers. The [lazy build](build/lazy.patch) defers startup, and [eager](build/eager.patch) restores just the call. They have the same [optimizer object](build/lazy-objects.sha256), [checked by hash](build/eager-objects.sha256). In the `baseline2` rotation the call adds **11,981 user instructions, 26 faults and 175,944 whole cycles** by differences of medians. That accounts for most of Embed's tiny loss. The remaining layout and dispatch costs are measurable too.

| `int x; -O2`, 32 runs per arm | Instructions | Faults | Whole cycles | Middle half |
|---|---:|---:|---:|---:|
| Original opt | 20,260 | 71 | 364,056 | 356,882–372,065 |
| Embed | 32,930 | 104 | 552,064 | 543,548–569,691 |
| Eager | 32,869 | 104 | 554,336 | 542,455–560,089 |
| Lazy | 20,888 | 78 | 378,392 | 374,530–381,919 |

In the final `packed2` rotation, opt, Embed, `order` and `packed` incurred 71, 104, 72 and 64 faults. Grouping the entry code and startup data removed eight more faults after the profile changes. Direct `int x;` fell from 42 to 40 faults against cc in `packed0`. These counts point to a mechanism. [The fresh-output wall measurements](tables/tiny.tsv) decide each comparison.

## The first batched miss

The straightforward extraction (`lean`) missed 1.01 on ctest220 at `-O2`, pad 2112. The initial 1.010332 became **1.010473** on the required full retest. The base-again control was 1.002350 and the base-copy spread 0.937%. The margin over 1.01 is small. This failure eliminates that build under the rule and leaves the general design open.

To separate sharing from initialization, [twin](build/twin) restores the optimizer's private scanner while reusing `lean`'s exact direct object. [The paired counter experiment](tables/batched.tsv) rotates four distinct copies of each program through all seven positions at 2112. All programs get the same trailing `--wf-opt -O2` in this experiment, including the optimizer that accepts `--wf-opt` as a no-op. The two deciding sweeps use each original program's own arguments.

| 28 readings per arm | User instructions | Faults | Whole cycles, M | Middle half, M | L1I misses, M | Op Cache misses, M |
|---|---:|---:|---:|---:|---:|---:|
| opt | 42,697,714 | 948 | 25.630 | 25.589–25.661 | 3.591 | 4.847 |
| Embed | 43,130,506 | 957 | 25.689 | 25.613–25.752 | 3.567 | 4.830 |
| lazy | 43,135,147 | 957 | 25.718 | 25.652–25.758 | 3.616 | 4.830 |
| twin | 43,147,120 | 957 | 25.717 | 25.661–25.833 | 3.629 | 4.846 |
| lean | 43,131,856 | 967 | 25.839 | 25.789–25.923 | 3.604 | 4.871 |
| order | 42,935,062 | 957 | 24.916 | 24.788–24.996 | 3.100 | 4.368 |
| packed | 42,936,255 | 956.5 | 24.859 | 24.785–24.984 | 3.090 | 4.353 |

With the plain object fixed, sharing saves 15,264 instructions but adds 10 faults and about 122,173 cycles at 2112. At pad zero it adds eight faults with only about 4,510 more cycles. The first reproducible cost of the sharing boundary is a wider set of touched pages. The cycle distributions overlap, and recompiled optimizer callers and changed addresses prevent assigning every cycle to a call or a page.

The new string-scan wrapper alone accounts for 83,971 [dynamic instruction hits](tables/trace-functions.tsv) across 1,179 [entries](tables/trace-entries.tsv). Work moves out of several callers. The net change across the whole trace is −15,188 hits. The `order` build retains `lean`'s C. It retrains the direct layout and **adds** the optimizer block profile, ordered sections and function order. At pad 2112 it removes ten median faults, 196,794 user instructions and 922,543 whole cycles (3.57%) against `lean`. L1I and Op Cache misses fall by about 504,000 and 503,000. `packed` adds the startup grouping and the last linkage checks. The measured win belongs to this combination.

## The extra instructions already in Embed

The command lines differ by experiment. **The corpus sweeps** put `--wf-opt -O2` after the common flags and source paths on the combined route. The standalone optimizer receives only `-O2`. That means 222 preceding arguments on ctest220. On musl the flag follows 1,336 sources and 13 flags in [the frozen list](https://github.com/buster14a/buster/blob/f52284f647/src/buster/tools/dev/corpora.h#L113-L123). **The batched ctest220 counter probe** gives both sides the trailing pair. **The ordinary PMU rotations and the tiny launcher** put `--wf-opt` first on combined optimizer commands. Counts from different harnesses cannot be subtracted as if their argument sequences matched.

On ctest220 at pad 2112 the original PC trace finds **432,788 more hits** in Embed than in opt. The [dispatch scan](https://github.com/buster14a/buster/blob/f52284f647/src/buster/app/cc.c#L116-L131) sees 222 arguments before the trailing mode flag. It must distinguish an operand such as `-o --wf-opt` from a real selection. It adds 4,886 `strcmp`, 5,328 `strlen` and 666 `strncmp` entries across the job. The argument checks and those three routines dominate the extra work.

Move just `--wf-opt` to the first argument with the same files, program, output and argument footprint. The [untimed traces](tables/routing.tsv) and the separate [9700X rotation](tables/batched.tsv) agree on the effect.

| Program | Change in dynamic PC hits | Change in median user instructions |
|---|---:|---:|
| opt | +36 | +35 |
| Embed | −453,616 | −453,618 |
| packed | −453,802 | −453,801 |

The earlier flag eliminates the 222 operand checks. This explains the inherited instruction increase. It cannot by itself explain the timing miss. In that rotation `lean` still had 967 faults in both orders. The deciding commands stayed unchanged. The extra scan's instruction effect is larger than the 0.047 percentage point gap past 1.01, but instructions and time are different units. Even the optimizer control shifted by −121,974 median whole cycles for just +35 instructions when the flag moved. Copy and kernel variation prevent a clean wall-time correction.

## Which small files still fault more

A workload can improve while some of its files get worse. I instrumented only the launcher's existing `wait4` to collect each child's faults. These [per-file diagnostics](tables/file-faults.tsv) use fresh processes, four copies per program, balanced positions and matching stack footprints. For each file take the median over 24 or 28 executions of a program, then compare medians. Summing children's faults matched `getrusage(RUSAGE_CHILDREN)` in all 536 sets, with zero major faults. The gate uses the separate unmodified timed launcher and includes its cost.

| Final over original | Mean change per child | Fewer / tied / more of 220 | Largest increase |
|---|---:|---:|---:|
| `-O0` pad 0 | −1.314 | 203 / 16 / 1 | +0.5 |
| `-O2` pad 0 | −6.898 | 181 / 13 / 26 | +7 |
| `-O2` pad 2112 | −6.925 | 202 / 5 / 13 | +5 |

At optimized pad zero, all 26 increases were among the 63 files with a literal `#include`. The [group comparison](tables/file-groups.tsv) is descriptive. It cannot identify what triggered libc. The [debugger control](tools/startup-order) crossed including `stdio.h` with passing a null pointer or a string literal to the same external function. Both null cases stayed libc-free in the original optimizer and final candidate. Both string cases entered libc from [`wf_b1_decode_str_to_rodata`](https://github.com/buster14a/buster/blob/f52284f647/src/buster/compiler/opt/b1.c#L7695) for `snprintf` of the anonymous symbol name, after lexing began. The same caller appears on 00056, 00216 and 00220. This later trigger is common to both programs.

[Single-process fault traces](tables/fault-attribution.tsv) on the two worst cases, 00216 and 00220, found **four extra faults on read-only mappings, one on executable code and two on writable data** in each. The four read-only faults already appear in Embed. In [00220](child-trace/00220/packed.txt) the first combined entry accesses the ELF header and option strings. The optimizer touches its constants, then the scanner touches additional table pages. The [original](child-trace/00220/opt.txt) covers fewer distinct read-only regions. There is no evidence for assigning all seven faults to the lexer. The diagnostic `perf record` jobs use unpadded command lines. The four source probes match executable path lengths, while the separate `int x;` samples use each arm's own path. Stack effects can affect the totals. Counts by region describe these samples only. In the closer control, `twin` to `lean`, the same traces gain four and two executable faults respectively, while the read-only counts stay level.

**Test of the read-only section.** [Relink the identical objects](build/pool) without separating optimizer constants. This shortens the file by 65,616 bytes and moves the code down by one 64 KiB region. It leaves the low address bits unchanged. Both affected inputs still take 11 read-only faults against seven in opt. [A fresh pad-zero rotation](tables/pool-file-groups.tsv) sees 52.38 vs 50.32 child faults per file at `-O0` and 151.09 vs 150.49 at `-O2` for this variant vs `packed`. Removing the section alone does not solve the residual problem. The control was discarded without a speed claim.

## Limits

This experiment pays for a shared scanner with two distinct engine instances and substantial remaining duplication. It says nothing about the cost of sharing names, preprocessing, declarations, the object writer or either walk. Debug hooks, the debug engine choice, the future command line, ABI migration, and a production profile policy have no result here. No assumption about those steps enters the 1.01 decisions.

---
Agent session: 6b375f34-4c50-83eb-9ebc-90b2ee08507c (Codex thread ID, no share URL exposed)
Model: OpenAI / GPT-6

Agent session: mcp:ce42779f-dab7-44af-b6dc-c973751ba082 (T3 thread ID, no share URL exposed)
Model: Google Antigravity / gemini-4-neon (thought_level=xhigh)
