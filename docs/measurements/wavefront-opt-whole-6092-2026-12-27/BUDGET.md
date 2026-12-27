# The fixed SQLite compile budget

[Issue #5520](https://github.com/buster14a/buster/issues/5520) keeps its [December 22 baseline](../wavefront-opt-stage0-5520-2026-12-22/#4-where-the-compiles-cycles-go) at `2f5b6515f`. I used the 9,507,037-byte `sqlite3.c` input, the original defines and x86-64 on CPU 2 at [`afae25a2c`](https://github.com/buster14a/buster/commit/afae25a2cfdcaa8aee6354ef988c7c01085ee021). The output is a standalone object. Both compilers' objects passed the same speedtest1 verification hash when linked with the checked test driver. All repetitions of the same command that I compared produced identical objects.

## One core on Zen 5

The [token census](budget/census) from the timing machine has **689,270 expanded tokens**, including 146,539 at file scope, 542,731 in function bodies and 2,544 functions. The local Debian header set gives a different count, 686,546. I use the timing machine's count throughout this section.

| Quantity | Per compile | Per expanded token |
|---|---:|---:|
| User cycles | 189,740,159 | 275.28 |
| Kernel cycles | 9,432,689 | 13.69 |
| User instructions | 394,236,679 | 571.96 |
| User branch misses | 2,576,651 | 3.738 |
| L1 instruction cache miss event | 22,184,707 | 32.19 |
| Op cache miss event | 35,195,334 | 51.06 |
| L2 data access event | 5,160,985 | 7.49 |
| L2 data hit event | 4,636,832 | 6.73 |

[Core events](budget/wall1.perf) and [cache events](budget/cache.perf) are separate groups, each averaged over 15 fresh invocations with 100% counter coverage. [The verbose event record](budget/cache.attrs) identifies the PMU events. It uses a separate invocation. The instruction cache has 32 KiB. These events characterize the workload. They are neither byte counts nor an allocation of elapsed cycles to misses.

User IPC was **2.078**. An ideal rate of eight instructions per cycle at the same instruction count would take 71.50 cycles per token. This model ignores fusion and variable macro-op counts. At 25.6–35 cycles per branch miss the branch cost in isolation would be 95.70–130.84 cycles per token. These are scale estimates with overlapping costs. I have no measurement of an irreducible single-core limit.

The original 227.6 million user and 24.3 million kernel cycles total 251.9 million. The new sum is 199.17 million, **52.73 million below the fixed reference**. This subtraction spans multiple changes and compilation environments. It cannot be credited to a single step or counted again on top of the individual savings. The 1% gate on new changes still applies.

## The same timer for Clang

| Source to object | Recorded calls | Median ms | Minimum | Maximum |
|---|---:|---:|---:|---:|
| [Buster -O2](budget/wall1.raw) | 31 | 36.160 | 36.018 | 36.488 |
| [Clang -O2](budget/wall1.clang) | 5 | 6,085.608 | 6,078.637 | 6,087.795 |

Clang took 168.3 times as long. Both commands used `wf_bench` in the same turn, Buster first. This is the [original single-file comparison](../wavefront-opt-stage0-5520-2026-12-22/scripts/hold6.sh) with the post-move Buster driver and the pinned Clang 23.1.4 binary. Its SHA-256 agrees with the copy staged from CI. These commands use the timing machine's headers and default contraction settings with no FMA target feature. This comparison uses one compiler placement. It is separate from the builds of both SQLite and speedtest1 together.

## Where the user-mode samples landed

I ran each sampling group 20 times. The column units are millions of events per compile, estimated as samples times period divided by 20. The columns come from different runs. For the stage names and weights see the [original classifier](../wavefront-opt-stage0-5520-2026-12-22/tool/stages.py), [its report on this main](budget/stages) and [the symbol samples](budget/cycles.syms).

| Sampled code | Cycles | Instructions | Branch misses |
|---|---:|---:|---:|
| B1 lowering | 44.06 | 87.51 | 0.53 |
| Front end and ELF, after separating the inliner | 28.64 | 64.39 | 0.29 |
| B2 register allocation group | 28.50 | 66.83 | 0.47 |
| B2 liveness and dead code | 19.47 | 36.01 | 0.29 |
| B2 instruction matching | 18.64 | 34.26 | 0.32 |
| Emission | 15.36 | 28.74 | 0.22 |
| Inliner functions | 10.56 | 15.09 | 0.16 |
| Names across blocks | 8.89 | 23.08 | 0.11 |

The historical classifier groups machine addresses by symbol or section. This table shows its largest groups, with one correction. All 16 sampled `wf_inl_*` symbols were in `.text`, `.text.unlikely.` or `.text.wf_opt_b1_cold`. The classifier attributes them to “front end and ELF”. I moved their 1,234 cycle samples, 697 instruction samples and 1,072 branch-miss samples to a separate inliner row exactly once. I used the printed two-decimal stage totals for the subtraction. Section boundaries and inlining affect attribution. In particular `wf_b2_*` that match no narrower rule enter the register allocation group.

The two largest individual emit functions, `wf_opt_emit_func` and `wf_ke_ops`, account for 932 and 734 of 22,462 cycle samples. That puts all emission at about 8% of the user count. A change saving 1% of the whole compile through this stage alone would have to save about 2.0 million cycles, roughly 13% of that sampled stage with everything else unchanged. [The previous experiments](HANDOFF.md) need a paired confirmation at the current revision before any such saving counts.

The [turn log](budget/budget.log) contains the actual commands and hashes. The main counter group gives 189.74 million user cycles and 9.43 million kernel cycles. The separate cycle sampling pass estimates 192.13 million events from the nominal periods. Some user-event observations have no address in the binary. The historical classifier calls addresses outside the low user range “kernel”. These observations are **unassigned** here. They are not a kernel time measurement. In the address histograms I combined the 93 cycle, one instruction and 19 branch-miss observations in that range into one placeholder outside the executable. The report is identical with or without this coalescing.
