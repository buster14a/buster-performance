# File-scope tables and declaration lowering in Wavefront

The [later integration record](integrated/README.md) covers [PR #7188](https://github.com/buster14a/buster/pull/7188), its two newer base revisions, the 1,874-object checks and the [handoff for the port to main](integrated/integration.md). The numbers below remain pinned to the original experiment.

The [9700X census](../wavefront-6506-filescope-census-2026-12-26/README.md) ruled out the original premise of [#6506](https://github.com/buster14a/buster/issues/6506). Unreferenced header declarations accounted for 8.9%, 29.2% and 26.4% of the respective file-scope buckets on raddbg, radbin and lnk. Live data initialization accounted for 51.7% on raddbg. Even including all unreferenced static definitions gave raddbg only 13.6% to defer.

The [candidate](https://github.com/buster14a/buster/tree/5ee58bdf08ddb3f89b95ab3cfe75473d46cdc5a4) lowers groups of typed table rows, binds declaration runs in source order and waits for a reference before building eligible call signatures. The [parent](https://github.com/buster14a/buster/tree/1c0dde194b39256dc6b379df161d38f92b5c9aca) already has the prefix and worklist changes from [#6540](https://github.com/buster14a/buster/pull/6540) and [#6564](https://github.com/buster14a/buster/pull/6564). The [compiler guide](https://github.com/buster14a/buster/blob/9b9564907cb95da1f45a774932ed41feb2850ab4/docs/commands/wavefront-throughput.md#file-scope-tables-and-declaration-runs-6506) describes the readers. The guide commit changes documentation only.

**These results are offline work estimates.** The estimated instruction count fell on every workload of this pinned pair. The largest change is in raddbg. There is no 9700X timing result for this pair. Neither the 35% cycle target on all three RAD units nor the no-regression condition on SQLite and c-testsuite has been demonstrated. The comparison is pinned to the two revisions above.

## What the hardware would need to do

The [earlier stage measurements](../wavefront-arch-10x-search-2026-12-26/raw/hold1/perf_stages.txt) are from a Ryzen 7 9700X running compiler revision `d4857bb`. They describe the original opportunity. The following quantities use those measurements' own token denominators. The last column prices each measured branch miss at 25.6 to 35 cycles. It overlaps other costs and cannot be added to observed cycles per token.

| Unit | Tokens | Warm file-scope M cycles | Cycles/token | Instructions/token | IPC | Misses/token | Branch cost in cycles/token |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| raddbg | 2,935,264 | 18.270 | 6.224 | 26.438 | 4.25 | 0.02685 | 0.687–0.940 |
| radbin | 613,629 | 4.512 | 7.353 | 26.133 | 3.55 | 0.04838 | 1.239–1.693 |
| lnk | 766,006 | 4.808 | 6.277 | 20.903 | 3.33 | 0.04991 | 1.278–1.747 |

The same warm stage recorded 69.59/24.68/29.92 thousand L1I misses, 1.472/0.465/0.532 million Op-Cache misses and 427.38/116.99/134.52 thousand L1D misses. The [cold process record](../wavefront-arch-10x-search-2026-12-26/summary/all_9700x_tables.txt) gives 169.358/48.039/63.455 million user cycles and 30.597/10.171/11.120 million kernel cycles. It gives 5.173/1.915/2.824 million L2 instruction fills. A file-scope L2 data-cache count is unavailable. Leave the kernel, other stages and unmeasured L2DC effects outside the proposed saving.

Here is the arithmetic for the current offline pair. The [token counts](work/tokens.tsv) agree for each revision. The optimistic throughput bound divides estimated instruction counts by eight per cycle. It assumes ideal throughput for the counted stream. It omits data dependencies, memory, prediction and the different cost of gathers. The rightmost column is the ratio of candidate IPC to parent IPC needed to reach the stage target, assuming the instruction estimates track retired work. It is the after/before instruction ratio divided by 0.65.

| Unit | File-scope instructions/token | Branches/token | Idealized cycles/token | Required IPC ratio |
| --- | ---: | ---: | ---: | ---: |
| raddbg | 24.362 → 11.489 | 4.014 → 1.757 | 3.045 → 1.436 | 0.726 |
| radbin | 20.749 → 15.341 | 3.238 → 2.218 | 2.594 → 1.918 | 1.137 |
| lnk | 17.405 → 13.801 | 2.673 → 1.972 | 2.176 → 1.725 | 1.220 |

At unchanged IPC, radbin and lnk would still need to remove about 1.14 and 1.90 million instructions respectively. The branch column counts transfers, including calls and returns. New mispredict rates are unknown.

## Counts on the pinned pair

[The estimate](work/cost.tsv) multiplies executed basic blocks by the original instruction counts in Clang's optimized assembly. The driver column measures the whole `buster-wf` invocation independently of the stage experiment. All eight workloads used ordinary standalone object output or the named batch. Counts exclude libc and kernel work. The names `parent` and `qcheck` denote the two revisions above.

| Workload | File-scope instructions before | After | Change | Driver change |
| --- | ---: | ---: | ---: | ---: |
| raddbg | 71,463,868 | 33,701,306 | −52.84% | −7.60% |
| radbin | 12,708,382 | 9,395,996 | −26.06% | −2.63% |
| lnk | 13,310,695 | 10,554,327 | −20.71% | −1.68% |
| sqlite3 | 6,112,301 | 5,553,160 | −9.15% | −0.71% |
| shell | 2,244,072 | 2,019,774 | −10.00% | −0.71% |
| lua33 | 10,171,324 | 8,695,903 | −14.51% | −1.85% |
| ctest220 | 2,208,996 | 2,200,310 | −0.39% | −0.07% |
| musl1336 | 50,931,973 | 46,167,966 | −9.35% | −1.73% |

There is a real code-size risk. [GNU size](work/sizes.txt) reported increases of 28,792 bytes for `buster-cc` and 29,112 for `buster-opt` in the text column. [Blocks covering 90% of estimated file-scope instructions](work/coverage90.tsv) span 42,264 → 68,879 bytes on raddbg, 39,757 → 51,848 on radbin and 36,082 → 51,203 on lnk. The raddbg spans touch 1,019 → 1,593 distinct 64-byte lines. Both totals exceed the 512 lines in a 32 KiB L1I. This rank-based footprint gives no temporal locality information. Gathers also increased from 2 to 103,936 in the raddbg stage. A smaller dynamic count can still lose on silicon, particularly in the almost unchanged ctest220 driver.

## Where the savings come from

Two [independent experiments](selection.md) started from the same parent. The [full comparison](work/experiments.tsv) includes 148 measured trees. A dash means that the observation is unavailable. The first flat layout (`matrix`) saved 3.81 million file-scope instructions on raddbg. Learning nested layouts during the normal initializer walk (`nest2`) saved 9.17 million. Combining the layout sources (`hybrid`) saved 13.38 million. Limiting the working group to 64 rows (`blocks64`) took the stage to 53.42 million. The first attempt to share inline storage (`shared`) actually increased the driver count on all three RAD units. Sharing only short parameter and body spans (`slice64`) reduced it on all three.

Moving the parse to first use (`borrow` against `atomparent`) removed 1.75 million instructions from the stage and **added 2.16 million to the driver**. Restoring scopes at use outweighed the saved work. That ruled out keeping raw names for those definitions. The selected path checks types at definition time and defers the call representation. The intermediate steps are overlapping changes. Their savings cannot be added.

The [original initializer census](work/initializers.tsv) has 1,443,583 initializer tokens on raddbg, compared with 17,391 and 9,460 on the other two RAD inputs. The largest single table spans seven visits. The [source counters](work/work.tsv) show how the compiler spends the remaining work. Each source probe ran separately from the assembly counts.

* **Typed tables.** On raddbg, 44,884 rows with 538,346 terms account for 1,264,070 tokens and 391,157 output bytes. The emitter evaluated 43,447 vector terms versus 67,671 for one vector per column. It folded 5,288 uniform terms, used 2,606 horizontally packed groups and replayed 8,400 union notes. The mixed reader handled another 5,425 rows and 108,808 bytes, including 7,337 literals and 448 member offsets. Sixty long sums covered 1,920 terms. These are counts of operations and can overlap.
* **Declaration storage.** On raddbg, 4,999 short inline lists share their owner's backing store. Of these, 117 lists and 652 bodies were read. Individual list copies fell from 11,674 to 3,716, alongside 2,962 prototypes in 720 blocks. The combined used token backing fell from 4,754,327 to 4,591,565 bytes, including the extra body storage. The general parameter parser was entered 1,084 times instead of 3,495. Both compilers emitted 2,301 deferred bodies.
* **Delayed signatures.** Across the three RAD inputs, 4,397 definitions kept checked type words. Of these, 2,015 never needed their pending signature. That includes 208 that would use the plain representation. Actual 64-byte signature records fell from 7,083 to 5,323. Their 112,640-byte saving excludes the separate extension words, which increased by 367 words. The register-width mask and arity survive both queue and body storage.
* **Batching.** In musl, 58,362 prototypes were registered in 12,883 groups. No unity-only shared inline span or queued type list was used there. The 1,542 counted calls include preamble work for 1,336 outputs.

## Stress cases and remaining risks

All 21 generated wide-record pairs improved at 1,024 rows, with a median stage change of −77.27%. Of 25 generated matrix pairs at 512 rows, four regressed. The median was −72.76%. [Selected matrix results](work/matrix-variants.tsv) retain the losses. The candidate pays to rediscover short layouts, especially when omissions alternate. A separate [pairing experiment](prototypes/cyclea.patch) composes two adjacent validated layouts, shifts the later destinations and feeds their joint period through the same vector emitter. It took seed 32 from 202,619 to 24,784 stage instructions and seed 48 from 189,703 to 24,436. The parent took 127,836 and 94,228. Seeds 80 and 96, with compound shifts and changing field order, still cost more than the parent. The patch is a measured experiment outside the candidate. The [follow-up experiments](selection.md#repeating-matrices) extend the comparison to all 25 seeds, including a version that reduced work on all of them. These variants have only the narrower assembly and object controls.

See [correctness and review follow-ups](checks.md) and [the reproduction procedure](reproduce.md). Qualification on an integrated revision requires fresh object and diagnostic comparisons, followed by a paired 9700X sweep with the project's placements and controls after source review.
