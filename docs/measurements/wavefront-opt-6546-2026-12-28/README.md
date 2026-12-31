# Using the frontend’s declaration types in Wavefront capture (#6546)

**[Production follow-up](frontend/main/README.md) · [Measured prototype](frontend/README.md) · [Rebuild offline](frontend/README.md#source-and-reproduction) · [Source history](sources/README.md)**

[Issue #6546](https://github.com/buster14a/buster/issues/6546) is closed. [#7005](https://github.com/buster14a/buster/pull/7005) removed both the optimizer's duplicate reader and its separate type table. Retain the implementation on main. This record supplies an independent experiment, the original revision history, the cases found during review and checks against main at `121f20e2c`. The prototype retains a type table and fills it on demand.

The comparison for [`e1ac7d45c`](frontend/README.md) uses `96f196fa2` as the baseline. Buster merged [#6786](https://github.com/buster14a/buster/pull/6786) on December 29, 2026 and closed #6546. The [first run on the merge](merged/README.md) measures the remaining repeated work. The [inference fix](merged/final/README.md) and the [pointer-layer fix](frontend/checks/layer-counts.tsv) address two further sets of alias cases. The [review cases](merged/REVIEW.md) and [offline audit](checks/audit.txt) cover the evolution of the prototype.

## Initial prototype on 614ae0361

On the eight pinned corpora, the optimizer no longer reads file declarations or member declarators a second time. The compiler produces identical binary IR at both tested levels and identical objects at all four levels. Batched `-O2` compilations execute an estimated **19.07% fewer instructions in c-testsuite** and **26.21% fewer in musl**. The reduction is smaller in the unity builds. These are local work counts. The [9700X cycle and 1% checks](9700x/README.md) remain open.

The parent is `614ae0361`, including the scanner improvement in [#6747](https://github.com/buster14a/buster/pull/6747). The measured compiler is `d65ca5dab`, including the record-attribute corrections and [lexer-batch fix](history/README.md). Both the [combined patch](checks/patch.txt) and [local Git bundle](checks/bundle.txt) reproduce the measured tree. The work began on December 28 and the final checks ran on December 29, 2026 UTC. See [revisions](revisions.txt), [how to repeat the comparison](METHOD.md) and [the review cases](REVIEW.md). The following numbers apply only to the initial prototype. The two comparisons have different baselines and their percentages cannot be added.

## What changed

* **One owner for declaration semantics.** The frontend resolves the name, type word, qualifier code, field number and signature. The optimizer records sparse facts that C adjustment would discard, such as a static parameter extent or top-level qualifiers on a callback parameter. Its file-scope and field declaration grammars, attribute reader and matching-parenthesis scan are gone.
* **Project only what a consumer requests.** A scalar uses the primitive table. Derived types follow the existing frontend chain iteratively. A pointer to a record stops at its identity and leaves an unused record body deferred. B1 requests individual fields and parameters. A direct call can request just the return type. The cache moves with the binding when switching between function environments, including an empty entry for a version never requested.
* **One read of a deferred list.** A caller, the definition, an inline expansion or fallback can be first. All reuse the same frontend result. A definition keeps its own parameter names even when a previous prototype is complete. The optimizer retains no header token ranges. The frontend protects deferred lists from reuse of a tile by B1.
* **Single-threaded fast path.** There is no worker, synchronization step, whole-unit dependency pass or extra mapping per declaration. The plain compiler builds without the extra state. Its linked executable is [byte-identical](hashes/drivers.sha256) to the parent. A [link-time test](checks/thread.txt) trapped any attempt to start a worker. Both compilers produced all 1,594 matching objects in fresh and batch runs without triggering it.

## How much work went away

There were **340,686** visits to the parent’s file reader, spanning **4,803,257** tokens, and **6,206** visits to its member reader. Both readers are absent from the candidate. Span length includes punctuation and skipped material. It does not mean each token was examined. The number of body captures, **47,411**, and their **5,764,361** tokens stayed the same.

The two rightmost columns use the [assembly counter](blocks.c). Fresh means one process per translation unit. Batch means one process for the corpus, with the same ordered inputs. The other columns count the removed file-reader calls, their total span, and the types and signatures built across the units of each corpus.

| Corpus | Units | Calls removed | Tokens in spans | Types, parent → head | Signatures, parent → head | Fresh | Batch |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| c-testsuite | 220 | 12,967 | 204,784 | 14,955 → 5,078 | 8,115 → 198 | −7.06% | −19.07% |
| musl | 1,336 | 277,012 | 3,136,964 | 341,419 → 35,022 | 254,140 → 670 | −9.82% | −26.21% |
| Lua | 33 | 18,631 | 330,758 | 18,402 → 2,116 | 13,552 → 151 | −7.02% | −11.15% |
| SQLite | 1 | 3,995 | 98,244 | 7,673 → 1,629 | 6,230 → 404 | −1.07% | −1.07% |
| SQLite shell | 1 | 1,733 | 37,682 | 2,739 → 612 | 2,069 → 212 | −1.60% | −1.60% |
| RAD Debugger | 1 | 13,939 | 740,664 | 26,719 → 5,717 | 18,372 → 1,764 | −1.28% | −1.28% |
| radbin | 1 | 5,794 | 124,454 | 13,028 → 1,744 | 10,644 → 376 | −2.58% | −2.58% |
| lnk | 1 | 6,615 | 129,707 | 15,220 → 3,265 | 12,198 → 1,055 | −1.47% | −1.47% |

Together the c-testsuite and musl batches used 264,891,378 fewer estimated instructions (25.69%). The five unity inputs saved 40,779,851 (1.46%). Across all eight workloads, including Lua, the totals fell from 4,019,675,971 to 3,692,259,042 (8.15%). This sum weights each workload by the work done in these runs. The project's acceptance gate treats each corpus separately.

The [per-token breakdown](WORK.md) includes a check on token storage across tiles. Every input used exactly as many optimizer token bytes and frontend deferred tokens as the parent. [Name history](history/README.md) needed 41 saved versions across all eight corpora, compared with 40 in the parent.

Across the [individual units](units.tsv) and [corpus totals](totals.tsv), the type count fell from 440,155 to 55,183 and signatures from 325,320 to 4,830. The independent [list trace](checks/lists.tsv) identifies the same 5,209 deferred parameter lists on both sides. The parent made 6,622 reads covering 48,431 tokens. The prototype made 5,209 covering 37,168. Each span was read once.

**Outliers.** Four of the 1,594 fresh invocations counted higher on the first run. On [seven repeats](checks/outliers.tsv), the three zero-length musl sources each averaged lower. One of the 21 individual repeats on those files was higher. In c-testsuite, `00128.c` repeatedly cost about 1% more. This file reads eleven globals many times. The [function counts](profile/ctest-00128.tsv) show work in matching short declarations and resolving global names. A [trial](checks/phrase-trial.txt) that skipped more non-prototypes reduced the increase on this file to 0.073% but added 223,000 instructions across the batches. I left that change out.

**Fixed paths.** In a separate [parent, head, head, parent run](METHOD.md#rebuilding-and-fixing-the-driver-path), both passes for each arm gave the same count on every [file](checks/matched-obj.tsv) and [batch](checks/matched-batch.tsv). Two files cost more. `00045.c` used 129 more instructions (0.075%) and `00128.c` used 4,841 more (1.035%). The reductions for the complete c-testsuite and musl batches were 19.066% and 26.206%. Every batch used fewer instructions.

### Which declarations did B1 use?

The [binding census](reuse/README.md) counted 376,021 names across the translation units. B1 requested 10,444 full types and another 9,687 results only. In the SQLite shell it needed neither for 1,376 of 2,142 names. In SQLite the corresponding count was 2,638 of 5,161.

In a [separate experiment](prefill/README.md) six compilers walk the same bindings. The binaries differ by one byte in the data section. Constructing all resolved types early cost 19,984,738 additional instructions in musl and 161,116 in the shell, compared with leaving them for first use. The 9,564 binary IR dumps and 9,564 objects all matched the originals. The shipping compiler skips that walk entirely.

The [cache study](cache/README.md) responds to the [shell timing concern on #6786](https://github.com/buster14a/buster/pull/6786#issuecomment-8173420132). Across three runs this prototype had about 0.22% fewer **modeled** L1D fills on the shell and 1.72% fewer L2 data fills. All eight workloads show reductions at both levels for this placement. These estimates cannot establish the cycle limit.

### Cross-check on unmodified compilers

[Single-stepping](METHOD.md#single-step-cross-check) the first release placement counts userspace startup, padding and library code too. Every object from both methods matched its original. The [sample counts](checks/steps.tsv), [file lists](checks/steps-inputs.tsv) and [two complete workloads](checks/steps-corpora.tsv) are included. The 25 c-testsuite files follow the original sampling script. I used a separate, evenly spaced musl sample because I could not confirm the original list.

| Sample | Parent instructions | Candidate instructions | Change | Assembly estimate for these files |
| --- | ---: | ---: | ---: | ---: |
| c-testsuite, batches of 13 and 12 | 12,409,072 | 10,591,635 | −14.65% | −14.74% |
| musl, batch of 14 | 17,937,234 | 14,521,788 | −19.04% | −19.09% |
| SQLite shell, entire file | 115,995,372 | 114,152,217 | −1.59% | −1.60% |
| c-testsuite, batch of 220 | 75,248,591 | 60,945,755 | −19.01% | −19.07% |

The smaller batches share startup work among fewer inputs. Neither method measures cycles.

## Unused declarations and memory

[headers.c](headers.c) varies the unused part of an included header, keeping the body identical. At 0, 32, 256, 1,024 and 4,096 entries, every one of the 35 translation units built **28 optimizer types, one signature and two requested fields** in the prototype. All objects and O2 binary IR dumps matched the parent. The frontend still has to read declarations, and unused inline bodies still need storage.

| Header with 4,096 entries | Parent types | Parent signatures | Estimated change in instructions |
| --- | ---: | ---: | ---: |
| Prototypes | 4,129 | 4,099 | −51.61% |
| Callbacks, records and prototypes | 20,511 | 8,195 | −44.11% |
| Same, forcing layouts with `sizeof` | 24,607 | 8,195 | −38.07% |
| Inline definitions | 4,127 | 4,099 | −34.08% |
| Simple typedefs | 31 | 3 | −63.21% |
| Plain global objects | 31 | 3 | −4.20% |
| Mixed scalar globals | 31 | 3 | −4.72% |

[All sizes](header-counts.tsv) and [hashes](hashes/headers.sha256) are included. Across the eight real corpora, estimated logical capture storage fell from 59,790,324 to 39,777,889 bytes summed over individual compilations. The optimizer’s single reserved mapping **grew by 9.25 MiB**. [Name history and parameter storage](METHOD.md#where-the-reservation-changed) accounted for 7 MiB of the increase. Average peak resident memory across three runs per arm was lower on each corpus, by 16 KiB to 1.63 MiB. The small changes are within the range where run-to-run variation matters. The optimizer driver’s code section shrank by 16,576 bytes. See [footprint](checks/footprint.txt) and [per-run memory](checks/memory.tsv).

## Exact comparisons and exceptions

| Comparison | Result |
| --- | --- |
| Parent vs demand, eight corpora | [1,594 raw IR dumps at O1 and 1,594 at O2](checked.txt) identical. Production hashes of 12,200 successful function builds and the 95 refusals match. |
| Parent vs demand, full object inventory | All 1,862 objects per level match at [O0 and O2](checks/vector.log) and [O1 and O3](checks/levels.txt). No refused unit was dropped. |
| Eager vs demand, all readable fixtures | [3,718 raw dumps](checks/eager-ir.txt) match. All [production streams](checks/production.tsv) match, including the 268 supplemental units. |
| Parent vs demand, supplemental IR | Of 265 readable units, [3 differ at O1](ir/extra-O1.txt), [13 at O2](ir/extra-O2.txt). Three further units fail in the standalone reader on both sides. |
| Eager vs forced vs demand, generated declarations | [3,584 O2 modules and objects](checks/generated.tsv) agree. Both tile sizes match. The [mixed-order batch](checks/mixed.tsv) also matches at 0, 64 and 1,024 tokens. |
| Eight code placements for each compiler | [25,504 local object checks](9700x/placements.tsv) match. |

Five loads and one store gain volatile flags. [Switching strict aliasing on and off](ir/README.md) at both levels reproduces the same sets of 13 and three different units respectively. With strict aliasing enabled the other differences are alias IDs. [irdiff.c](irdiff.c) accounts for every byte of these differences in a separate diagnostic step. The raw results above are unmodified. The parent and candidate also differ in their production IR hashes for [the same 13 supplemental units](ir/production-units.txt). `asm_ident`, `attr_init` and `loop_return` lacked a standalone dump on both sides. All three still enter the production and object checks.

**Generated volatile cases.** The 512 bidirectional redeclarations and 1,536 ordinary qualifier controls match the parent. Of 1,536 volatile controls, 192 spell the type directly. The other 1,344 differ from the parent, which loses the volatile flags on two reads through `__typeof__`. In the [example source](generated/decl0001.c), `__typeof__(*ptr)` is the same type as [the direct typedef](generated/decl0000.c). Compare the [parent IR](ir/g-base2.txt) and [new IR](ir/g-heado2.txt). The new compiler preserves all three volatile loads. All 3,072 plain and volatile variants match the parent compiled using the direct spelling, in binary IR at O2 and in [objects at O1, O2 and O3](checks/direct.tsv).

## Verification

The [declaration-order check](METHOD.md#changing-declaration-versions-across-many-held-functions) goes up to 4,096 held functions and 4,096 array completions in two orders. All 120 executables gave the expected results, with matching object and IR bytes within each group.

The [independent arithmetic and manifest checks](checks/audit.txt) can run directly in the unpacked evidence directory. The [record tests](METHOD.md#query-order-and-source-of-a-declaration) include two negative controls. All 64 checks pass on the final revision. [C17 declaration diagnostics](checks/diagnostics.tsv) and valid objects match in 424 additional comparisons at two optimization levels and two tile sizes. The [192 shared-header comparisons](checks/contexts.tsv) also match. Both Buster revisions accept eight invalid contexts rejected by GCC and Clang. The [case list](METHOD.md#one-header-in-different-translation-units) distinguishes those existing gaps from the four diagnosed cases.

The [full vector gate](checks/vector.log), [AVX2 build, optimizer and object gates](checks/v3.log) and [repository checks](checks/policy.txt) passed. The [release build](checks/release.log) passed the [call-graph checks](checks/call-graph.log) and [39 graph tests](checks/call-test.log). The gate limits B1’s hot code to 24,576 bytes. The vector build used 24,399 and AVX2 used 24,397. [MemorySanitizer with origins](checks/msan-opt1.log) passed all 20 optimizer capture test groups. The [generator gate](checks/gen.log) found no unexpected result at either O0 or O2. Of 12,000 cases at each level, 11,891 agreed with GCC and Clang, 44 had a listed compiler refusal and 65 were excluded by the reference check.

[Six bounded controls](controls/) from DeepSeek Flash ran under GCC, Clang and both Buster builds. [18 deep types and both late-refusal orders](checks/control-orders.txt) matched their parent objects. [Half-precision diagnostics](checks/half.tsv) match on all 56 combinations. The existing B1 qualifier suite still lists unimplemented cases outside the declaration path. This change removes four entries from that list.
