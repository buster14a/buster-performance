# One declaration reader for Wavefront optimizer capture

**Keep [#7005](https://github.com/buster14a/buster/pull/7005) on main.** It also removed the separate optimizer type table. The [December 31 checks on main](main/README.md) cover header demand, the one-thread path and the review cases. The experiment below isolates a different change, retaining the optimizer table and filling it on demand. Applying it on top of main would bring that table back.

The [four commits](https://github.com/buster14a/buster/compare/96f196fa2bb077c881eb0ba32e10f01ab003cb7b...e1ac7d45ca1ba73c56f0ffa3cfbf064d7848eb41) compare `e1ac7d45c` with `96f196fa2`. **The optimizer no longer parses file-scope declarations or record fields.** It uses frontend bindings and creates optimizer types when a consumer asks for them. Both small translation units and multi-tile unity builds take this path. The plain compiler stays byte-identical. The optimizer starts no additional threads.

Across 1,594 pinned inputs this removes **77,530 declaration parses covering 2,116,600 tokens**, plus 6,206 record-reader calls. All **3,188 serialized IR dumps and 6,376 objects** match the merged compiler byte for byte. [Supplemental controls](#where-the-bytes-differ) found differences, including an old-style parameter bug isolated in the first commit. The [implementation and reproduction instructions](#source-and-reproduction) use only local inputs.

[Issue #6546](https://github.com/buster14a/buster/issues/6546) was closed by [#6786](https://github.com/buster14a/buster/pull/6786) while the [initial experiment](../README.md) was running. That merge defers some optimizer parses and is the baseline here. This comparison measures the work still left after the merge. The [review record](../merged/REVIEW.md) covers the public feedback.

**The 9700X cycle result and the 1% per-workload limit remain unverified for these commits.** The hardware results on #6786 and #7005 apply only to their respective implementations.

## What changed

* **Declaration facts come from the frontend.** Capture takes the resolved binding, type word and type code, list identity and physical field numbers. The optimizer's declaration grammar, attribute parser, record reader, parenthesis scan and token replay queue are gone. The frontend still diagnoses unused declarations. Capture keeps sparse facts that C type adjustments can erase, including written qualifiers, static parameter extents, alias rules and function attributes.
* **The consumer sets the depth.** A direct call can request the result alone. B1 can request a field or a single parameter type. A full request follows type constructors iteratively, stopping at record identities. A pointer to a record leaves an unused body deferred. The scratch stack uses the existing optimizer type limit of 131,072 entries. Exhaustion reports a compilation error.
* **Each deferred parameter list has a single frontend result.** A caller, a definition, an inline expansion or a fallback can be its first reader. A definition retains its own list handle even when a compatible prototype uses different names or bounds. The frontend keeps the required data alive across tiles.
* **The cache follows scope.** A held function sees the bindings in scope at its definition. The history journal exchanges type and attribute cache entries with those bindings, including an empty slot when a version has never been requested. There is no graph of possible identifier dependencies. `--opt-eager-decls` asks the same projector to materialize available types earlier, providing a second order for the tests.
* **The one-thread path stays direct.** The [plain compiler](hashes/drivers.sha256) has the same digest on the merge, qualifier prerequisite and current branch. The [thread trap](thread.txt) caught a deliberate `pthread_create` and returned status 97. The wrapped optimizer compiled all 1,594 files singly and in batches with zero calls and matching outputs. The change adds no worker pool, queue or synchronization.

## Work per workload

These percentages measure **estimated O2 driver instructions**. A fresh process compiles one file. A batch compiles a workload in one process. The five unity workloads each have one input. Each percentage compares sums for that row. The [fresh](checks/matched-obj.tsv) and [batch](checks/matched-batch.tsv) comparisons used the same executable name, paths, arguments and environment in each arm. I ran the merge, prerequisite and prototype in order, then in reverse. All repeats agreed exactly.

| Workload | Files | Second reads removed | Tokens in those reads | Record calls removed | Fresh | Batch |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| c-testsuite | 220 | 2,752 | 40,839 | 92 | −2.54% | −8.17% |
| musl | 1,336 | 33,218 | 764,641 | 2,308 | −4.93% | −14.98% |
| Lua | 33 | 9,484 | 180,369 | 429 | −5.35% | −8.70% |
| SQLite | 1 | 3,995 | 98,244 | 223 | −1.13% | −1.13% |
| SQLite shell | 1 | 1,733 | 37,682 | 71 | −1.68% | −1.68% |
| RAD Debugger | 1 | 13,939 | 740,664 | 1,594 | −1.37% | −1.37% |
| radbin | 1 | 5,794 | 124,454 | 622 | −2.69% | −2.69% |
| lnk | 1 | 6,615 | 129,707 | 867 | −1.53% | −1.53% |

The two small-file batches together fell from 910,393,120 to 778,511,530 instructions (−14.49%). The five unity inputs fell from 2,775,280,531 to 2,732,402,738 (−1.54%). Across all eight batches the total fell from 3,876,820,026 to 3,685,423,436 (−4.94%). Using the qualifier prerequisite as the baseline gives the same rounded percentage. Each workload must eventually pass the cycle criterion independently.

The [work counters](totals.tsv) distinguish notification from parsing. The merge received 392,271 notifications, including 51,585 empty spans. It queued 290,508 of 340,686 nonempty declarations, replayed 27,352 of those and read the remaining 50,178 immediately. Only the 50,178 immediate and 27,352 replayed spans count as eliminated reads. SQLite and its shell queued none. [Individual files](units.tsv) also have preliminary estimates with different paths. The table uses the later matched comparisons.

The optimizer built **55,200 types**, down from 159,592, and **4,830 signatures**, down from 83,259. Logical capture storage fell from 45,295,508 to 39,778,433 bytes. Both revisions retained 32,612,989 bytes of tokens and 47,411 functions. These savings come from avoiding duplicate interpretation.

## Where the work went

[Per-symbol counting](profile-totals.tsv) assigned inlined code to its caller. The sums reproduced the estimate for every fresh process and batch in both arms. The [grouping rules](profile.awk) keep the two shared constructors separate. The other changes include inlining, code motion and static data layout.

| Batch | Removed reader | New type requests and bookkeeping | Shared constructors | All other changes | Net instructions |
| --- | ---: | ---: | ---: | ---: | ---: |
| [c-testsuite](profile/batch-ctest220.tsv) | −5,720,747 | +443,159 | −310,802 | +148,652 | −5,439,738 |
| [musl](profile/batch-musl1336.tsv) | −94,909,665 | +5,556,271 | −5,439,161 | −31,649,297 | −126,441,852 |
| [SQLite](profile/batch-sqlite3.tsv) | −6,571,409 | +2,798,303 | −635,085 | +29,927 | −4,378,264 |
| [SQLite shell](profile/batch-shell.tsv) | −2,545,476 | +698,184 | −234,316 | +152,004 | −1,929,604 |
| All eight | −182,985,583 | +25,052,667 | −12,657,638 | −20,806,036 | −191,396,590 |

**Small increases.** Of 1,594 fresh processes, 1,514 used fewer estimated instructions, two tied and 78 used more. The increases totalled 4,420 instructions, with a maximum of 67 in c-testsuite and 448 in musl. Of these 78 inputs, 77 had no optimizer declaration parse available to remove. The remaining input, `ctest220-0087`, had one ten-token parse.

For these 78 processes, [basic-block counts](profile/strings.tsv) showed unchanged numbers of calls to `strlen` and `memchr`. The vector routines examine aligned 64-byte blocks. Across the 78 runs, `strlen` took 4,004 extra loop iterations (+24,024 instructions), and `memchr` took 135 extra iterations with a different exit mix (+2,274 instructions). The rest of the driver saved 21,878 instructions. In every one of the 78 cases the increase in these two functions exceeded the total increase. [Varying the output directory length](checks/lengths.tsv) by 0 through 63 bytes changed both absolute counts and left all 4,992 paired differences exactly unchanged.

**Space.** The optimizer's virtual reservation per context grows by 6.75 MiB, from 79,564,800 to 86,642,688 bytes with `MAP_NORESERVE`. This includes the bounded type walk, parameter facts and larger history entries. [Executable text](checks/footprint.txt) shrinks by 18,304 bytes and the B1 hot section by 176 bytes. In [three batch passes per revision](checks/memory.tsv), mean peak resident memory was lower on each workload. The difference ranged from 11 KiB on c-testsuite to 1,531 KiB on RAD Debugger. The small differences are within the scale of process variation. Average minor faults fell in each workload, with no major faults.


## Where the bytes differ

All comparisons start from raw dumps or objects. The [binary reader](../irdiff.c) is used to explain differences only after recording them. The controls distinguish the [qualifier prerequisite](../merged/prerequisite/) from replacing the parser. The 273 supplemental inputs include 270 the standalone reader can dump and [three it rejects](../merged/ir/rejected-O2.txt) on every revision. The production compiler emits all 273 objects.

| Comparison | Pinned IR O1 / O2 | Pinned objects O0 / O1 / O2 / O3 | Supplemental IR O1 / O2 | Supplemental objects O0 / O1 / O2 / O3 |
| --- | --- | --- | --- | --- |
| Merge → qualifier prerequisite | 0 / 0 | 0 / 0 / 0 / 0 | 1 / 1 | 0 / 1 / 1 / 1 |
| Prerequisite → prototype | 0 / 0 | 0 / 0 / 0 / 0 | 2 / 12 | 0 / 0 / 0 / 0 |
| Merge → prototype | 0 / 0 | 0 / 0 / 0 / 0 | 3 / 13 | 0 / 1 / 1 / 1 |
| Prototype → forced early | 0 / 0 | shared / 0 / 0 / 0 | 0 / 0 | shared / 0 / 0 / 0 |

Each cell counts files with unequal bytes. O0 uses a shared plain driver. [The object ledger](objects.tsv) and [per-file manifests](../merged/hashes/) cover all levels. Both modes match in every one of the 3,728 readable dumps, including the supplemental set. The 95 [pinned production refusals](checks/fallbacks.txt) and their reasons also match the merge.

* **One changed supplemental object.** In an old-style definition, `volatile int *q, r;` makes the scalar parameter `r` volatile too. The [merge failed the new test](../merged/prerequisite/parent.log). The separate prerequisite restores the observable access in `tq_old`. This accounts for `values-type_quals.o` at O1, O2 and O3. The architecture and alias corrections leave all 1,092 supplemental objects identical to that prerequisite.
* **Additional IR metadata.** Against the prerequisite, [O1](../merged/ir/fields-O1.txt) adds the four volatile flags lost in two `always_inline` inputs. At [O2](../merged/ir/fields-O2.txt), 108 instructions change alias ID, four of which also gain those flags. Restoring the listed fields in a diagnostic copy reproduces the preceding bytes including the checksum. All original differences remain in the count.

## More than one alias layer

Consider this declaration.

```c
typedef int I __attribute__((may_alias));
typedef I *P __attribute__((may_alias));
int f(P *p) { return **p; }
```

Both loads require the broad alias rule. Keeping just one type word allowed an outer typedef to displace the pointee's rule. The [earlier correction](../merged/final/README.md) still assigned an ordinary alias class to 12 of the 36 loads in the [small control](checks/layers.tsv).

The current revision keeps the common case in one word. A second explicit `may_alias` uses the existing sparse type-note pool to keep the inherited layers. Projection tests the applicable layers against the resolved type at each step, including adjusted array and atomic wrappers. An ordinary pointer around an attributed typedef retains its own alias rule. This uses no additional reserved storage relative to `86a243a03`. The [capture regression](checks/capture.log) also exercises a 300-pointer chain.

The [generator](layers-gen.c) enumerates every attribute mask at depths zero through eight in ten forms. The [independent reader](layers-read.c) checks each load slot against the mask. The [results](checks/layer-counts.tsv) cover 10,220 functions and 81,940 loads, including 1,022 atomic loads.

| Revision | Different classes | Of those, too narrow |
| --- | ---: | ---: |
| Merge | 17,918 | 3,063 |
| Single-word version | 30,840 | 30,840 |
| Layered version | 0 | 0 |

[Clang](layers-clang.awk) gave the same classes for 81,429 loads. It used a broader class for the remaining 511 unannotated atomic accesses. All three Buster revisions agree on these 511. The check distinguishes this conservative difference from losing an explicit alias rule.

The [execution check](checks/layer-execution.tsv) compares 72 objects across the merge, earlier revision, current revision and early projection. Objects agree within each input group and optimization level, for both tile sizes. GCC and Clang callers made **125,583,360 calls in 144 runs**. The differing alias metadata is observable in IR even though these callers all pass.

The [isolated comparison](checks/isolated-batch.tsv) of the last two revisions gives −356,816 instructions across eight batches (−0.0097%). For [fresh processes](checks/isolated-obj.tsv) the change is +31,652 (+0.0006%). This small net difference includes layout changes. The intermediate revision ran twice at the same paths after the primary six passes. Columns are arranged by revision for comparison.

## Native instruction check

[Single stepping](../METHOD.md#single-step-cross-check) counts the original release executables, including userspace startup and libraries. It collapses repeated stops at the same instruction address. The [39 selected files](../merged/checks/steps-inputs.tsv) use the same sample as the intermediate run. The two c-testsuite groups contain 13 and 12 files. The musl group takes one file from each of 14 intervals. The original issue did not identify its musl sample.

| [Group](checks/steps.tsv) | Merge | Prototype | Change | Assembly estimate |
| --- | ---: | ---: | ---: | ---: |
| c-testsuite sample | 11,321,418 | 10,686,061 | −5.61% | −5.66% |
| musl sample | 16,298,378 | 14,724,121 | −9.66% | −9.67% |

Every [fresh-process increase](checks/negative.tsv) was also checked in both native drivers and the two counted builds. The objects matched the parent in every run. The native count rose on all 78 selected files, including five empty inputs. Their total went from 13,237,464 to 13,241,943 (+4,479 instructions, +0.034%). The assembly estimate rose by 4,420. Individual changes differed from the estimates by at most three instructions. This selected group checks the sign and size of the small regressions. It cannot estimate a corpus average. The [complete native batches](../merged/checks/steps-corpora.tsv) used the earlier `891dbdcff` only. No timing under the tracer enters the results.

## What demand avoided

At the start of lowering stored function bodies, [376,021 file bindings](reuse/names.tsv) already had the required frontend facts. The merge had also built optimizer types for 96,510 names. The prototype had built none on these bindings. Count a spelling once per file, including use of any earlier visible declaration of the same name.

| Query by the end of lowering | Names | Share |
| --- | ---: | ---: |
| Full type | 10,444 | 2.78% |
| Only the result | 9,687 | 2.58% |
| Neither | 355,890 | 94.65% |

Among 255,684 prototypes without a body, 584 needed a full type and 3,609 needed only a result. The [per-file census](reuse/units.tsv) also shows where work moved into the frontend. The [parameter list trace](lists/counts.tsv) includes definitions whose parameters are no longer reachable through the latest binding. Both revisions needed 5,668 distinct lists. The merge read 6,970 lists covering 52,562 tokens. The prototype read the 5,668 lists once, covering 42,325 tokens. The distinct [tokens before](lists/before-words.txt) and [after](lists/head-words.txt) match by spelling and value. This removes 1,302 repeated reads covering 10,237 positions in addition to the file-scope work above.

**Request timing.** A separate [six-way comparison](prefill/matched.tsv) inserts the same diagnostic walk in every driver. It examines 16,466,597 identifier positions, finding 104,296 ready names and 271,725 pending names, including empty lists. Each mask requests different eligible types before ordinary lowering. The six [text sections match](prefill/drivers.sha256). [All six](prefill/verified.txt) reproduced all 1,594 objects and all 1,594 O2 IR dumps. Reversing the run order reproduced every count.

| Requests during the common walk | Extra estimated instructions across eight batches |
| --- | ---: |
| Functions | 8,253,123 |
| Typedefs | 16,581,607 |
| Objects | 4,035,214 |
| Fields | 1,823,713 |
| All four | 29,986,575 |

The last comparison goes from 3,934,120,823 to 3,964,107,398 instructions (+0.76%). By workload the increase was 2.62% in c-testsuite, 2.10% in musl, 1.09% in Lua and 0.14% to 0.28% in the unity files. Effects overlap because types are shared. [The method](../merged/prefill/README.md#repeat) specifies the insertion site and masks.

Ordinary compilation skips the walk entirely. The diagnostic switch `--opt-eager-decls` changes the request order and also adds a walk on every input. In the [separate replay](checks/work-replay.log) that switch costs 130.63% on batched musl, where identifiers accumulate. It makes a useful order check. Its cost includes that extra scan. The matched walk above isolates the effect of requesting eligible types early.

**Generated headers.** The [35 matched pairs](checks/headers-matched.tsv) keep the body fixed. With 4,096 unused entries the estimated savings ranged from 21.30% for scalars to 56.67% for aliases. The [file and token counts](header-counts.tsv) explain why the number of declarations alone does not predict the cost. The alias input had just three remaining optimizer reads, while the complete-record input had 16,387.

## Review cases and compiler checks

The [review notes](../merged/REVIEW.md) identify the original reports. Key checks on the final prototype include the following.

* [Scope and order](checks/order.tsv), [stored versions](checks/versions.tsv), [target attributes](checks/history.tsv) and [unused header diagnostics](checks/diagnostics.tsv) agree with the earlier experiment. The [tile trace](checks/lowered.tsv) contains 1,727 entries. Six files crossed a tile boundary, including every unity file.
* The [generated controls](checks/spellings.log) repeat the comparison across typedef spellings, volatile loads, redeclaration orders, mixed inputs and tile sizes. The checks cover 14,336 raw dumps, 28,672 ordinary objects and 9,216 mixed objects. DeepSeek Flash contributed only [six small C programs](../controls/), [checked separately](checks/controls.log).
* In the O2 [production check](checks/live.log) the compiler serialized the module immediately after constructing each body. All four arms agree on 12,200 pinned bodies (4,304,099,682 bytes per arm) and 95 refusals. The supplemental check has 12,829 bodies (867,785,273 bytes) and 1,560 refusals per arm. Of the 81 changed supplemental bodies, 80 have the same 108 metadata differences as in the standalone comparison. The other body is `tq_old`. See [how the comparison keeps original bytes](../merged/production/README.md).
* [The separate member experiment](members/README.md) shows that the historical optimizer could lose volatile accesses after late record completion. Those edits are excluded throughout. The [December 31 production test](main/README.md#review-controls-carried-over) checks this behavior directly.
* [All 22 capture groups](checks/capture.log) also passed under [MemorySanitizer](msan-opt1.log). The previous revision [fails the new assertion](checks/negative.log). The [vector gate](checks/vector.log) passed all 16 stages including QEMU startup checks and sanitizers. The execution comparison matched all 42,297 functions across 3,269,073 inputs. The separate [v3 run](checks/v3.log) covers build, optimizer and object checks. The [generated cases](checks/gen.log) also passed with the Clang linker. These gates retain their listed known failures. Their success means zero unexpected failures.
* For the gates, the parent was the qualifier prerequisite. Both driver builds used the same [Clang overlay](../METHOD.md#inputs-and-compilers) to point the preprocessor at installed headers. Other builds, including all measured drivers, used the original sources. [Eight code placements per revision](placements/placements.tsv) compiled the same 1,594 objects each for 25,504 local object checks. These are correctness checks only.

## Source and reproduction

[Source branch](https://github.com/buster14a/buster/tree/codex/6546-frontend) · [Revisions and trees](revisions.txt) · [Complete patch receipt](checks/frontend-patch.txt) · [Source recovery](../sources/README.md) · [DCO audit](checks/dco.txt)

| Commit | Change | Isolate it |
| --- | --- | --- |
| [`7b0e12388`](https://github.com/buster14a/buster/commit/7b0e123883958ed2dd1e2eb7403808d299f5e9b1) | Preserve the volatile scalar in an old-style parameter declaration | [Prerequisite](../merged/checks/prerequisite-patch.txt) |
| [`891dbdcff`](https://github.com/buster14a/buster/commit/891dbdcff8b01eed7dbf311490a4ed52db307710) | Replace the second parser with requests on resolved declarations | [Architecture](../merged/checks/architecture-patch.txt) |
| [`86a243a03`](https://github.com/buster14a/buster/commit/86a243a033ab9f80aabc2591283a4cf428e7ec7b) | Carry alias rules through inferred and atomic types | [Inference](../merged/final/checks/alias-patch.txt) |
| [`e1ac7d45c`](https://github.com/buster14a/buster/commit/e1ac7d45ca1ba73c56f0ffa3cfbf064d7848eb41) | Preserve every annotated pointer layer | [Multiple layers](checks/layers-patch.txt) |

**Check the evidence without a compiler checkout or benchmark inputs.** Run all examples from the root of [this record](../README.md). [audit.c](../audit.c) recomputes totals, joins the matched and per-unit tables, checks the manifests and validates the control results.

```bash
set -euo pipefail
export LC_ALL=C BUSTER_TOOLCHAIN=path
tmp=$(mktemp -d)
sha256sum --quiet -c SHA256SUMS
clang -std=c17 -O2 -Wall -Wextra -Werror audit.c -o "$tmp/audit"
"$tmp/audit" | cmp - checks/audit.txt
```

**Repeat the generated cases.** Use a local Buster repository containing the commits in [revisions.txt](revisions.txt). Set `REPO` to its absolute path. A checkout of the published branch with its history suffices. If the branch is unavailable, the [restoration procedure](../sources/README.md) recovers the commits from two upstream bases and the patches in this record. The [build settings](../METHOD.md#inputs-and-compilers) use Clang 23.1.4 and a vector-capable x86-64 Linux host. The caller tests also use GCC. Use new output directories throughout.

```bash
bash merged/replay.sh "$REPO" - "$tmp/replay"
bash frontend/run-layers.sh "$tmp/replay" "$tmp/replay/layers" "$tmp/calls"
bash merged/final/check-spellings.sh "$tmp/replay" "$tmp/spellings"
bash frontend/members/check.sh "$REPO" "$tmp/member-control"
```

The [Git replay](checks/git-replay.log) and [original bundle replay](checks/replay.log) produced identical plain and optimizing drivers for the two endpoints. The generated header tables matched in every column except the path-sensitive instruction estimate. For each of 35 inputs the replay checks every declaration and capture counter against the record. The [paired measurements](checks/headers-matched.tsv) fix the driver and output paths. [The call replay](checks/call-replay.log) repeats the layer checks. [The historical member control](members/README.md) expects the unpatched assertions to fail.

**Repeat the workload comparisons.** Set `I` to the local Wavefront input root. The [corpus list](../corpora.txt), [ordered file list](../inputs.tsv), [build and system headers](../METHOD.md#inputs-and-compilers) and [supplemental fixtures](../merged/fixtures.sh) define the inputs. These steps require GNU utilities, `pkg-config` for FreeType, development headers, static libraries and several GiB of scratch space.

```bash
bash merged/final/check-corpora.sh "$tmp/replay" "$I" "$tmp/grid"
bash merged/final/check-work.sh "$tmp/replay" "$I" "$tmp/work"
bash merged/production/compare.sh "$tmp/replay" "$I" "$tmp/live"
bash merged/production/explain.sh "$tmp/replay" "$tmp/live" "$tmp/details"
```

The [grid replay](checks/grid-replay.log) checks 11,184 raw IR hashes and 20,537 object hashes across revisions, modes and input sets. This counts every arm checked against a manifest. The smaller numbers at the top count each pinned output once per level. [The work replay](checks/work-replay.log) recovers the operations from the instrumented source and repeats the projection comparison in both process modes. The [counting method](../merged/METHOD.md#work-counts) explains how to fix paths for the instruction comparison. Header paths, libc, compiler builds and code placement can change the estimates.

**Check the implementation on main separately.** Follow [the production recipe](main/README.md#repeat-locally) with the pinned main snapshot and the prototype available locally. Neither set of checks needs to update a branch, contact a benchmark host or fetch inputs.
