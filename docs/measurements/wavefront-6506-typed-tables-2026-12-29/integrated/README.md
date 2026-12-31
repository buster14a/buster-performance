# Wavefront #6506 after the header and prototype changes

[Draft PR #7188](https://github.com/buster14a/buster/pull/7188) combines typed row emission with delayed call signatures. Start with the [integration notes](integration.md) for the port to main or the [reproduction guide](reproduce.md) for the tests. The [first comparison](../README.md) explains the census, independent prototypes, estimator and earlier controls.

**Offline result.** The most recent compiler pair reduced estimated file-scope instructions by 49.32% on raddbg, 28.64% on radbin and 23.73% on lnk. Across the vector release object inventory, 1,874 complete objects matched at each optimization level. The draft conflicts with the newer main. No paired 9700X timing has qualified this change. The original issue asked for a cycle reduction of at least 35% on each RAD unit, with no SQLite or ctest220 loss.

## Which revisions were measured

| Directory | Parent | Candidate | What changed |
| --- | --- | --- | --- |
| [tip](tip/cost.tsv) | [dcd5860e2](https://github.com/buster14a/buster/tree/dcd5860e20eb70346ad65de344049c9fd8840783) | [637764a6d](https://github.com/buster14a/buster/tree/637764a6d66d30157aefae590a1b8f33574e61a8) | Header demand, declaration boundaries, pragma replay, row-group relocations and packed inline spans |
| [tip3](tip3/cost.tsv) | [0c6c3389b](https://github.com/buster14a/buster/tree/0c6c3389b52f25844472e4df267617e3e55c60cc) | [8166c07e1](https://github.com/buster14a/buster/tree/8166c07e1b906b48213cd03aefb195e813bde8d1) | Adds the #6732 prototype visibility boundary to queued definitions |
| [Release tests](gates/tcert-paired.log) | [0c6c3389b](https://github.com/buster14a/buster/tree/0c6c3389b52f25844472e4df267617e3e55c60cc) | [274a22c74](https://github.com/buster14a/buster/tree/274a22c740590efd27969b07e659c86f39d95d69) | Changes only two test files after the second count |

These are separate pairs. Subtracting the earlier estimates from the later ones would mix changes in the compiler and in the baseline. The arm name `tnext` denotes the second candidate. Complete compiler and driver digests appear in [the source manifest](variants/sources.tsv). The [57 reconstruction results](variants/verified.tsv) include unfinished attempts, diagnostic builds and deliberate mutations.

## Estimated work on the second pair

The counter multiplies observed block entries by Clang 23's original instruction counts. The two instruments cover file scope and the whole driver separately. They exclude external libraries and kernel work. This method has no model for cache misses, prediction, fused operations, execution ports or vector lane costs.

| Workload | File-scope before | After | Change | Driver change |
| --- | ---: | ---: | ---: | ---: |
| raddbg | 74,438,952 | 37,729,124 | −49.32% | −7.38% |
| radbin | 14,404,058 | 10,278,066 | −28.64% | −3.07% |
| lnk | 15,520,187 | 11,836,602 | −23.73% | −1.93% |
| SQLite | 6,754,289 | 6,124,402 | −9.33% | −0.77% |
| shell | 2,433,010 | 2,169,490 | −10.83% | −0.89% |
| Lua 33 | 6,020,867 | 4,745,535 | −21.18% | −1.86% |
| ctest220 | 2,189,029 | 2,180,813 | −0.38% | −0.006% |
| musl1336 | 25,868,101 | 24,276,962 | −6.15% | −0.88% |

For each pair the three RAD objects agreed across the original and instrumented drivers. The other five workloads agreed on all 1,591 object hashes. See [the RAD and manifest hashes](tip3/objects.sha256), [the 1,591 entries](tip3/control-objects.sha256) and the [per-function file-scope](tip3/fs-functions.tsv) and [driver](tip3/functions.tsv) counts.

**What could still go wrong on silicon.** At constant IPC the remaining gap to the target is about 0.92 million instructions on radbin and 1.75 million on lnk. Dividing the after/before ratios by 0.65 gives required IPC ratios of 0.780, 1.098 and 1.173 respectively. On radbin the stage's gather count rose from zero to 10,973 and on lnk from 14 to 14,934. Raddbg already had 110,484 in the newer baseline and now has 107,335. Branch transfers on raddbg fell from 12,412,186 to 5,757,099. Their miss rates are unknown.

The [linked counting driver's size](tip3/sizes.txt) grew by 26,640 bytes in GNU size's text column and 32,768 bytes in BSS. [Blocks covering 90% of estimated file-scope instructions](tip3/footprint.tsv) span 51,717 → 77,184 bytes on raddbg, 46,056 → 60,199 on radbin and 42,353 → 59,732 on lnk. The raddbg span touches 1,212 → 1,782 distinct 64-byte lines, both above the 512 lines in a 32 KiB L1I. This ranks blocks by work and ignores temporal locality. The tiny change on ctest220 is especially vulnerable to code placement. Consult the [original Zen 5 counter context](../README.md#what-the-hardware-would-need-to-do) for the earlier measured IPC, branch cost range, instruction fetch and kernel shares.

## Where the work went

[The 43 additional measured trees](estimates.tsv) extend the [original experiments](../selection.md). [Separate source probes](work.tsv) instrumented the first integration and its alternatives. Their counts explain the mechanisms. They cannot be added to the assembly estimates or treated as counters from the second pair.

* **Typed emission.** On raddbg the `taudit` probe processed 44,884 rows with 538,346 terms across 1,264,070 tokens and 391,157 output bytes. Horizontal packing and folding reduced 67,671 candidate column evaluations to 43,447 vector evaluations. Another reader covered 5,402 mixed rows with 7,314 literals and 448 member offsets. The emitted order still determines string-pool offsets and relocation sites.
* **Declaration work.** Compared with `tpaudit`, individual list copies on raddbg fell from 11,670 to 3,731, and general parameter parses from 3,596 to 1,115. The emitter produced the same 2,301 deferred bodies. Across the three RAD units, 2,009 of 4,375 checked lists never needed a call representation. The count of 64-byte signature records fell from 7,223 to 5,469. This saved 112,256 bytes before 367 additional four-byte extension words.
* **Packing.** On raddbg, `twprobe` covers the 16-bit layout. Compared with `taudit`, stores to shared spans fell from 959,808 to 639,616 bytes, and used inline backing grew by 12,836 bytes. The two probes shared 4,999 and 4,997 lists. The selected `tbytes` byte permutation also works with the AVX2 implementation. The word permutation in `tword` saved about 10,000 more stage instructions on raddbg but lacked that implementation. The production integration combines the byte permutation with grouped relocations and a wider leading-field check.
* **Alternatives left out.** [The repeating layout experiment](matrix.tsv) reduced work against the parent on all 25 synthetic matrices. On seeds 32 and 80 it brought `tmerge` from 203,562 to 29,763 and 3,894,313 to 101,292 instructions. It also added 27,723 on raddbg and another representation for periodic rows. The [whole-run buffer](variants/tlinear2.patch) needs aligned storage and more copying on controls. The first unaligned implementation faulted. The [prefix experiment](variants/tfold.patch) saved a further 95,984 on raddbg in a separate run. It remains experimental. The narrower build `tnarrow` was stopped without a count. Only the RAD counts are directly comparable across different work directory names.

## Diagnostics and native objects

The [build](gates/tcert-build.log) and [initial run](gates/tcert-rest.log) passed the vector ISA and QEMU checks, self, tile, ctest220, SQLite, Lua, musl, RAD, libraries, skip and token fuzzing. Both 23,176-cell semantic reports had no new failures or changed categories. RAD passed five unity builds and eight official tests on both drivers. The first run stopped at the cross-revision object gate.

**The initial difference is preserved.** The only mismatch in the 3,748 comparisons was two bytes of `-O0/values/unity.o`. The old packed reader lost the spelling of `_Atomic int`, which shares a token kind with `auto`. The address therefore selected 5,000 instead of 7 in `_Generic`. [The parent produced both answers 4,993 too high](gates/first-unity.tsv). The candidate agreed with Clang. The final [test change](https://github.com/buster14a/buster/commit/274a22c740590efd27969b07e659c86f39d95d69) uses the equivalent atomic typedef in the parity fixture. It isolates both actual keyword spellings together in an executed regression test, explicitly forcing the 16-token cut. [The parent prints 5002 4997, the candidate and Clang print 9 4](checks/qualified.tsv). The checker and inventory are unchanged. [The revised unity program](checks/unity.tsv) ran identically at six tile settings on both levels of both revisions.

The [updated values suite](gates/tcert-values.log) passed. [The resumed run](gates/tcert-final.log) passed objcheck, opt, ASan, UBSan, LeakSanitizer, C++ and the three calling-convention comparisons. The first successful comparison had driver hashes but lacked the parent's revision sidecar. After confirming the parent checkout and driver hashes, a [repeat with both commit and tree pairs recorded](gates/tcert-paired.log) again passed on all 1,874 units at [−O0](gates/O0.sha256) and [−O2](gates/O2.sha256). The gate also rejected its own changed-bit, missing-object and extra-object controls. These were split runs with the same production binaries. The full AVX2 gate was not repeated for this integration. The [earlier AVX2 evidence](../checks.md) has its own scope and timeout notes.

[The 1,680 comparisons](tip3/constraints.tsv) covered two drivers, three tile settings and both unity modes. All 588 accepted cases had identical objects. Both revisions rejected 579 invalid cases. The candidate rejected another 489 that the parent accepted. Both accepted 24 invalid cases, comprising twelve configurations each of a repeated name in an unused prototype (`unused`) and an out-of-range designator in a nested width-two row (`rank`). [A fresh build of upstream 121f20e2c](checks/upstream.tsv) rejected all 24. This is a necessary integration test.

[Style, single-return, inventory and sign-off checks](gates/checks.txt) passed. The module checker reported nine findings on the [parent](gates/t3-base.modules) and the same nine on the [head](gates/t3-head.modules) after normalizing line numbers. No new exception was added for them.

## More controls

* The pool threshold tests compare 256 seeds × five tile targets at [−O0](checks/tfront-bound.tsv) and [−O2](checks/tfront-opt-bound.tsv). They cover embedded zeroes, escapes, concatenation, repeated strings and entries on both sides of pooling thresholds. [Sample checks](checks/samples.tsv) cover the unity and mixed TLS fixtures, including 582 relocations in `.rela.tdata`. [Demand replay](checks/treplay-tpool.log) exercises pragma directives, operators and macros, directly and through another header.
* [The packing trace](checks/256-marks) accepts 31 and 32 words but refuses 33. Corrupting the last live word changed [the first answer](checks/span-expected.txt) by three at [256](checks/bad256.out) and [511](checks/bad511.out). [The visibility trace](checks/late.log) keeps the earlier prototype visible and the later one hidden. Removing the saved boundary at tile targets 16 and 256 exposed the later prototype. The trace is evidence of visibility, with no claim of different executable output.
* [The earlier review controls](../checks.md#review-controls) include the incremental block-scope asm refresh and executed declaration-prefix hits. DeepSeek Flash was limited to two read-only correctness checks concerning the worklist and nested array and union cases. The counts come from local instrumentation.
