# Resolved declarations after the merge of #6786

**Historical results for `891dbdcff`. See [the corrected results](../frontend/README.md) and [the implementation on main](../frontend/main/README.md).** A later [alias control](final/loads.tsv) exposed 46 overly narrow load classifications here. The first correction is included in [`86a243a03`](final/README.md). The later fix in `e1ac7d45c` handles `may_alias` at several pointer depths. Buster merged [#6786](https://github.com/buster14a/buster/pull/6786) and closed the issue on December 29, 2026 while the [initial comparison](../README.md) was running. This measurement starts at that merge. It asks what a single declaration reader saves **in addition** to deferring work in the old optimizer reader.

On 1,594 pinned inputs, every serialized B1 module at O1 and O2 and every object at O0 through O3 matched the merge byte for byte. The new architecture saves an estimated **8.19%** of instructions in the c-testsuite batch, **14.98%** in musl and **1.55%** across the five unity files. The [individual results](#eliminated-work) include fresh processes and repeat runs. A separate set of 273 files and generated correctness tests expose exceptions to raw equality with the merge. See [what differs](#what-differs).

These are local work measurements. The Ryzen 9700X cycle test and its per-placement 1% limit remain unverified. The measurements on the public pull request apply to the old reader. No submission or timing on the project machine was made for this code.

## Revisions

| Role | Commit | Change |
| --- | --- | --- |
| Merged parent | `96f196fa2` | Defers eligible single-tile declarations. Re-reads the others immediately. |
| Prerequisite | `7b0e12388` | Repairs loss of qualifiers on an old-style parameter object with the old reader still present. |
| Resolved | `891dbdcff` | Reuses the frontend's declaration state and projects types on demand. |

[Full IDs and trees](revisions.txt) · [combined patch check](checks/merged-patch.txt) · [prerequisite only](checks/prerequisite-patch.txt) · [architecture only](checks/architecture-patch.txt) · [local bundle import](checks/bundle.txt)

The branch is `codex/6546-resolved-merged`. The [bundle](checks/bundle.txt) needs only the merged parent. Apply `6546-merged.patch` once, or use `6546-prerequisite.patch` followed by `6546-architecture.patch`. The optional [late member correction](members/README.md) is a separate change outside all numbers below.

## What the optimizer reads

1. **The frontend owns declarations.** It resolves each declaration in source order, including unused ones. Capture keeps the binding, the frontend type and the physical field or function signature. It saves sparse facts that would be lost to C adjustments, including parameter extents, qualifiers at the declaration site, and attributes. There is no optimizer file-declaration grammar, pending token queue, member grammar or matching-parenthesis scan.
2. **A request chooses how much to build.** A direct call can ask for a return type. A full type follows pointer, array and result edges iteratively, ending at a record identity or parameter list. A pointer alone leaves a deferred record body alone. B1 can request a single field. The projected ID and attributes move with their declaration version when a stored body is read. A later declaration cannot fill an earlier version's cache.
3. **The frontend can still defer its own work.** A definition keeps its own parameter-list index, even if a prior prototype already described the argument types. A caller, a body, inline expansion or fallback may need it first. A saved frontend result supplies the remaining readers. The optimizer keeps no token range for a second declaration parse. The existing frontend storage protects any lists whose original tile B1 can reuse.
4. **The fast path stays single-threaded.** There is no worker, lock or unit-wide dependency walk. The plain compiler executable is [byte-identical on all three revisions](hashes/drivers.sha256). A [linker trap](checks/thread.txt) caught an intentional `pthread_create`. Both compiler versions then built all 1,594 objects separately and in batches without calling it. Every result matched the unwrapped builds.

## Eliminated work

The merged optimizer received **392,271** file-scope notifications. **51,585** had empty spans. Of the other **340,686**, it queued **290,508** and later consumed **27,352** of those. That leaves **50,178** immediate and **27,352** delayed reads. The prototype eliminates all **77,530** and all **6,206** record-reader calls. The **2,116,600** tokens below are the lengths of the spans actually passed back to the parser, including punctuation and skipped tokens. Counting all available spans would overstate the incremental saving by 2,686,657 tokens.

| Corpus | Files | Reads removed | Tokens in reads | Record calls | Types before → after | Signatures before → after | Fresh | Batch |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| c-testsuite | 220 | 2,752 | 40,839 | 92 | 8,163 → 5,089 | 2,203 → 198 | −2.56% | −8.19% |
| musl | 1,336 | 33,218 | 764,641 | 2,308 | 75,507 → 35,024 | 25,085 → 670 | −4.95% | −14.98% |
| Lua | 33 | 9,484 | 180,369 | 429 | 10,539 → 2,116 | 6,458 → 151 | −5.35% | −8.70% |
| SQLite | 1 | 3,995 | 98,244 | 223 | 7,674 → 1,630 | 6,230 → 404 | −1.13% | −1.13% |
| SQLite shell | 1 | 1,733 | 37,682 | 71 | 2,739 → 612 | 2,069 → 212 | −1.68% | −1.68% |
| RAD Debugger | 1 | 13,939 | 740,664 | 1,594 | 26,720 → 5,718 | 18,372 → 1,764 | −1.38% | −1.38% |
| radbin | 1 | 5,794 | 124,454 | 622 | 13,029 → 1,745 | 10,644 → 376 | −2.70% | −2.70% |
| lnk | 1 | 6,615 | 129,707 | 867 | 15,221 → 3,266 | 12,198 → 1,055 | −1.55% | −1.55% |

The last two columns are changes in **estimated driver instructions at O2**. [Fresh runs](checks/matched-obj.tsv) start one compiler per file. [Batches](checks/matched-batch.tsv) use one per corpus. Both use the same executable and output paths in the order merge, prerequisite, resolved, resolved, prerequisite, merge. Every repeated count agreed. The separate [per-file](units.tsv) and [aggregate](totals.tsv) tables record the work counters and a preliminary pass with different paths. The [prerequisite comparison](prerequisite/totals.tsv) measures the architectural change from the corrected old reader.

The two small-file batches went from 910,389,698 to 778,518,117 instructions. The five unity inputs went from 2,775,274,255 to 2,732,210,524. All eight batches together went from 3,876,810,660 to 3,685,247,482, a 4.94% reduction. Each input contributes its own count to these sums. The project cycle limit applies separately to each corpus and placement.

Of the 1,594 fresh runs, 1,588 fell and six increased. Five musl files were empty (+156 each). The sixth, `__year_to_secs.c`, contains a single function and no headers (+140). All six had zero file-declaration reads to save. These figures include compiler startup. The [single-step check](checks/negative.tsv) found 159 additional instructions on each empty file and 141 on the sixth.

## What was materialized

The [name census](reuse/names.tsv) counts the final file bindings just before lowering stored bodies. It counts a spelling once per file. An earlier version used by an earlier body counts toward the same spelling. Unused here means no optimizer type or result query. The frontend can still use a declaration for checking and layout.

| Input | Bindings | Already typed on merge | Full type on demand | Result only | Neither |
| --- | ---: | ---: | ---: | ---: | ---: |
| c-testsuite | 13,514 | 2,460 | 313 | 102 | 13,099 |
| musl | 294,309 | 35,996 | 2,524 | 3,335 | 288,450 |
| Lua | 18,811 | 8,693 | 456 | 1,560 | 16,795 |
| SQLite | 5,161 | 5,157 | 501 | 2,022 | 2,638 |
| SQLite shell | 2,142 | 2,138 | 255 | 511 | 1,376 |
| RAD Debugger | 18,948 | 18,942 | 3,531 | 1,059 | 14,358 |
| radbin | 10,958 | 10,952 | 971 | 318 | 9,669 |
| lnk | 12,178 | 12,172 | 1,893 | 780 | 9,505 |
| **All** | **376,021** | **96,510** | **10,444** | **9,687** | **355,890** |

The new compiler had zero projected types on those names at the snapshot. [Per-unit traces](reuse/units.tsv) show that **94.65%** of names never needed projection or a result. There were 255,684 prototypes without bodies. Only 584 needed full types and 3,609 needed results alone.

The [frontend list census](reuse/lists.tsv) counts the nonempty entries in the frontend table. Both drivers had 271,183 pending at the snapshot. They read 5,169 and 5,175 of those later. The resolved path also uses that table for definition lists that may have no live entry on the name. It made 111 more reads outside the pending and early groups. A read of the definition's own parameters can be necessary even when a previous prototype is complete. Counting only the pending slots would miss that work. Both drivers resolved 3,050 of 15,461 initially deferred record bodies.

## Storage and code size

* Logical capture data summed across files fell from **45,295,508 to 39,778,433 bytes**. Both had 47,411 stored functions, 5,764,361 body tokens and 32,612,989 bytes of token storage. Counted parameter rows rose from 29,632 to 33,327 as the new path records deferred results for reuse. Saved name versions went from 40 to 41. Name swaps went from 4,472 to 4,842. The extra version is in lnk.
* The **virtual reservation grew by 6.75 MiB** per optimizer context, from 79,564,800 to 86,642,688 bytes with `MAP_NORESERVE`. The [old](checks/layout-parent.tsv) and [new](checks/layout-resolved.tsv) layouts show both costs and offsets. New space includes sparse parameter facts, larger name-history entries and a bounded 131,072-entry type walk. The old pending declaration queue and optimizer string copy are gone.
* [Three passes per arm](checks/memory.tsv) on ordinary binaries found zero major faults. Mean minor faults fell in every workload. Average peak RSS in c-testsuite rose by about 51 KiB, from 18,936 to 18,987 KiB. The other seven averages were lower. These observations count process memory and include runtime variability.
* [Executable text](checks/footprint.txt) shrank by 18,304 bytes. The B1 hot section fell from 24,447 to 24,271 bytes.

## What differs

[Manifests](hashes/) and the [comparison summary](checks/objects.tsv) keep the eight pinned workloads separate from the additional cases. The additional set contains 273 production inputs. The standalone reader can serialize 270. It rejects [the same three](ir/rejected-O2.txt) in all modes. The regular compiler emits all three objects.

| Comparison | Pinned B1 O1 / O2 | Additional B1 O1 / O2 | Pinned objects O0 / O1 / O2 / O3 | Additional objects O0 / O1 / O2 / O3 |
| --- | --- | --- | --- | --- |
| Merge to prerequisite | 0 / 0 | 1 / 1 | 0 / 0 / 0 / 0 | 0 / 1 / 1 / 1 |
| Prerequisite to resolved | 0 / 0 | 2 / 12 | 0 / 0 / 0 / 0 | 0 / 0 / 0 / 0 |
| Merge to resolved | 0 / 0 | 3 / 13 | 0 / 0 / 0 / 0 | 0 / 1 / 1 / 1 |
| Resolved to forced early | 0 / 0 | 0 / 0 | — / 0 / 0 / 0 | — / 0 / 0 / 0 |

Each entry counts **files with unequal bytes**. There is one shared O0 path. Forcing early projection matched all **3,728** readable dumps. No field was ignored when counting differences.

**The prerequisite.** The old-style definition `tq_old(p, q, r)` declares `volatile int *q, r;`. The merged optimizer lost the qualifier on the scalar parameter. Even when the return expression masks its value with zero, reading `r` remains an observable access. The [negative run](prerequisite/parent.log) fails that case. The [corrected old reader](prerequisite/corrected.log) and new optimizer retain the required store and load. Compare [before](prerequisite/parent.s), [corrected](prerequisite/corrected.s) and [resolved](prerequisite/resolved.s). This explains the single changed supplemental object, `values-type_quals.o`, at each optimizing level.

**The rewrite.** At O1 the [four changed loads](ir/fields-O1.txt) in the two `always_inline` inputs gain volatile flags. At O2 the [108 changed instructions](ir/fields-O2.txt) have different alias IDs, including those same four flags. Forcing strict aliasing [on at O1](ir/fields-O1-strict-on.txt) gives 100 changes. Turning it [off at O2](ir/fields-O2-strict-off.txt) leaves the four flags. After recording each raw inequality, [the diagnostic reader](../irdiff.c) reconstructs the earlier module in memory by restoring just those alias IDs and flags, then checks every serialized byte including the checksum. The output objects still match the corrected old reader throughout this set.

The [95 production refusals](fallbacks.txt) and their reasons are unchanged on the pinned inputs. A refusal uses the existing fallback. It is counted separately from a successful IR build.

## Checks on declaration order

The same [3,584 generated inputs](generated/summary.tsv) ran at [O1](generated/o1/summary.tsv) and O2. Both objects and serialized IR matched between demand and forced early projection for every input. The two tile sizes gave the same objects. A mixed batch interleaved 256 inputs from each group, then repeated all 768 files at three tile settings. Each compiler matched its own isolated results.

| Cases per level | Generated input | Different raw IR files vs merge | Different objects vs merge |
| ---: | --- | ---: | ---: |
| 1,536 | Volatile with direct and derived typedefs | 1,344 | 1,344 |
| 1,536 | Same declarations without volatile | 0 | 0 |
| 512 | Redeclarations through `__typeof__`, both directions | 0 | 0 |

In the volatile group, 192 inputs spell the type directly. The others use seven equivalent spellings. All 1,536 results in the new compiler match the corresponding direct form. The merge loses two volatile flags on loads of `*p` in `g` in every derived case. For each differing dump, restoring those two bits reproduced the original bytes including checksums, at both [O1](generated/o1/d1.changes) and [O2](generated/d1.changes). Each mixed run has [224 object differences](generated/mixed.tsv) against the merge for the same reason. No change in declaration order was required to expose this bug.

Compare the IR for one [direct spelling](generated/g-parent-0.txt), [derived spelling on the merge](generated/g-parent-1.txt) and [resolved type](generated/g-resolved-1.txt). In that example all three machine reads still appear on the merge. One is a memory operand of a subtraction. The flags still matter because a later optimization may remove an unmarked load. In the [first eight objects](generated/direct.tsv), GCC, Clang and the resolved compiler each generate one form of `g` across the spellings. The merge generates two. The comparison is within each compiler.

### What happens to deferred lists

The [independent trace](lists/counts.tsv) identifies each saved parameter list by file, name, storage offset and length. The merge reads **6,970** lists covering **52,562** tokens. The new compiler reads **5,668** covering **42,325** tokens. Both need 5,668 distinct lists. The savings are 1,302 repeat parses and 10,237 token positions. Some identifier numbers change between compilers. Matching the [old](lists/before-words.txt) and [new](lists/head-words.txt) offsets, names, lengths, token kinds, identifier spellings and literal values gives byte-identical lists. This trace includes reads through paths outside the frontend table census above.

The [fresh](checks/lowered.tsv) and [batched](checks/batch-by-unit.tsv) traces show 1,727 tile entries each. Six files need multiple tiles, including all five unity files. The expanded input at the lowering boundary is the same across compilers in each mode. The batch consumes 19,159 more token positions than fresh processes across [195 musl files](checks/musl-tokens.tsv). Process reuse changes the input seen by lowering in both compilers. All measurements compare the same mode on both sides.

### Additional correctness controls

* [Target attributes](checks/history.tsv) leave one saved declaration version under both tile settings. The [record controls](checks/order.tsv) verify all 64 combinations of query order, placement and attributes. [Completion of arrays](checks/versions.tsv) exercises both declaration orders through 4,096 held functions. The largest inputs build 25 optimizer types and one signature on demand. All 120 execution and object checks and all 60 dump comparisons within each configuration group agree.
* [The 88 valid and invalid declaration pairs](checks/diagnostics.tsv) gave 352 matching invalid diagnostics and 352 matching valid objects. [The 192 checks on one header in different contexts](checks/contexts.tsv) also match the merge. Both revisions miss diagnostics for the same two invalid cases, an incomplete type and a bit-field, in eight runs. The two reference compilers reject them.
* [Six bounded controls from DeepSeek Flash](../controls/) were reviewed and tested locally. [The results](checks/controls.log) and [the review record](REVIEW.md) separate those controls from all compiler design and measurement work.

## Unity files and cache pressure

On the merge, the second reader still handles 3,995 file declarations on SQLite and 1,733 on the shell. It queues none on either. To test the [proposed include-only policy](origin/README.md), nine variants of one binary selected groups of bindings to project early by changing one data byte. Projecting the main-file group before first use cost about 644,000 extra instructions on SQLite and 108,000 on shell. Most main-file names are used, but most such uses need only the result type.

[The cache model](cache/changes.tsv) estimates fewer L1 data and L2 line fills in all eight workloads. On shell the changes were −0.22% at L1D and −1.56% at L2. On SQLite they were −0.37% and −1.36%. These are simulated means from three runs per side. The model cannot settle the cycle question.

[The sweep build](placements/build.log) produced eight code placements for each of the [two revisions](placements/revisions.txt). Each driver reproduced all 1,594 batch objects, for [25,504 local checks](placements/placements.tsv). The [manifest](placements/manifest.txt) identifies the drivers. The 9700X measurement and 1% limit remain open for this implementation.

## Further measurements on this intermediate build

The [complete native batches](checks/steps-corpora.tsv) single-stepped the uninstrumented placement-zero drivers. [The counter](../METHOD.md#single-step-cross-check) folds repeated stops on one instruction and includes startup and library code. It recorded 67,021,688 → 61,550,730 on c-testsuite (−8.16%), 845,456,525 → 718,733,151 on musl (−14.99%) and 116,439,794 → 114,501,712 on SQLite shell (−1.66%). The corresponding estimates were −8.19%, −14.98% and −1.68%. These full batches belong to `891dbdcff`. The [final run](../frontend/README.md#native-instruction-check) sampled 39 files and checked each individual increase.

[The generated headers](checks/headers-matched.tsv) add 0, 32, 256, 1,024 or 4,096 unused declarations in seven patterns. The resolved driver materializes 28 types and one signature throughout, even when the frontend must retain many inline bodies. The [type-density experiment](TYPES.md) varies the fraction used. Its full-use typedef case costs 0.20% more estimated instructions. The [projection-order experiment](prefill/README.md) separates the cost of asking for available information early from the cost of the common walk. [The instruction profile](PROFILE.md) assigns the removal and replacement costs to assembler symbols.

[The live B1 comparison](production/README.md) checked 12,200 built bodies on the pinned workloads and 12,829 more in the supplemental set at O2, including bodies that the standalone reader does not exercise. It compared the serialized bytes before the next optimizer stage. All pinned bodies matched. The [supplemental field changes](production/current-flags.txt) and the old-style parameter fix explain every unequal live body.

See [the rejected trials](trials/README.md) for the signature and redeclaration controls and the retained failed experiments. The [offline build](checks/offline.log) started from a local repository with only the merge and `6546-merged.bundle`. It reproduced the ordinary and optimized compiler binaries, the type checks and the generated headers. The [final report](final/README.md) uses `6546-final.bundle` to repeat the comparison with the subsequent alias fix.
