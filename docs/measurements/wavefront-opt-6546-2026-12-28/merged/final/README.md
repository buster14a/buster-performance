# One declaration reader for Wavefront optimizer capture

**Historical results for `86a243a03` on `96f196fa2`. See [`e1ac7d45c`](../../frontend/README.md) and [the production follow-up](../../frontend/main/README.md).** This revision drops an inner `may_alias` when two typedefs in the same type carry the attribute. The [later check](../../frontend/checks/layer-counts.tsv) quantifies the error.

The frontend resolves the declaration. The optimizer asks for a result, a particular field or a full type when a caller needs it. The same path covers small translation units and unity builds. The plain compiler is byte-identical and the optimizer starts no additional thread.

Across 1,594 pinned inputs the change removes 77,530 second reads of file declarations, covering 2,116,600 tokens, plus 6,206 record-reader calls. **All 3,188 serialized B1 modules and 6,376 objects match the merge byte for byte.** The [additional tests](#where-the-bytes-differ) expose real differences outside those workloads.

[Issue #6546](https://github.com/buster14a/buster/issues/6546) was closed by [#6786](https://github.com/buster14a/buster/pull/6786) while the first experiment was running. The baseline here includes that merge. This is a separate local implementation. The project's Ryzen 9700X sweep and the 1% per-corpus limit **remain unverified for these commits**. The public PR's cycle results belong to a different implementation.

## What changed

* The frontend hands capture the resolved binding, type word and type code, parameter-list identity and physical fields. The optimizer's declaration grammar, attribute parser, member reader, parenthesis search and token replay queue are gone. The frontend continues to diagnose unused declarations. When C's type adjustments would lose information, capture keeps sparse facts such as written qualifiers, static extents, alias rules and function attributes.
* A direct call can request the result alone. A full request follows type constructors iteratively, using frontend identities for records and signatures. A pointer does not force the record body. B1 can ask for a single field or the parameter type needed for a conversion. The scratch stack is bounded by the optimizer's 131,072-type limit. An exhausted limit reports an error. There is no small fixed dependency frontier.
* A definition keeps its own frontend parameter-list handle. A declaration with a compatible prototype can still have different parameter names or variably modified bounds. The first reader can be a caller, the definition, inline expansion or fallback. Later readers share the frontend result. Retained lists use frontend storage with the required lifetime across tiles.
* A stored function sees the declarations in scope at its definition. Its cache entries move with the saved binding when the journal changes versions. The new type projector follows resolved types, so it does not need a traversal of possible identifier dependencies. The `--opt-eager-decls` control asks for the same information early. It provides a second projection order for the tests.
* The [ordinary compiler](hashes/drivers.sha256) has the same SHA-256 digest on the merge, prerequisite and final revision. The [thread test](thread.txt) first caught a deliberate `pthread_create` call and exited with status 97. A wrapped optimizer then built every pinned object singly and in batches, with zero calls and matching output. The one-thread path contains no new pool, queue or synchronization.

## Work per workload

These are **changes in estimated O2 driver instructions**. Fresh runs start a new compiler for each file. A batch uses one process per workload. Each percentage compares sums within that row. The five unity inputs are single-file workloads. [The raw comparisons](checks/matched-obj.tsv) and [the batches](checks/matched-batch.tsv) use the same executable name, arguments, inputs, output paths and environment on each side. The sequence was merge, prerequisite, final, final, prerequisite, merge. Every repetition agreed.

| Workload | Files | Second reads removed | Tokens in those reads | Record calls removed | Fresh | Batch |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| c-testsuite | 220 | 2,752 | 40,839 | 92 | −2.56% | −8.17% |
| musl | 1,336 | 33,218 | 764,641 | 2,308 | −4.94% | −14.97% |
| Lua | 33 | 9,484 | 180,369 | 429 | −5.34% | −8.68% |
| SQLite | 1 | 3,995 | 98,244 | 223 | −1.11% | −1.11% |
| SQLite shell | 1 | 1,733 | 37,682 | 71 | −1.66% | −1.66% |
| RAD Debugger | 1 | 13,939 | 740,664 | 1,594 | −1.37% | −1.37% |
| radbin | 1 | 5,794 | 124,454 | 622 | −2.69% | −2.69% |
| lnk | 1 | 6,615 | 129,707 | 867 | −1.53% | −1.53% |

The two small-file batches together fell from 910,390,941 to 778,599,956 instructions. The five unity inputs fell from 2,775,280,445 to 2,732,625,833 (−1.54%). All eight batches together fell from 3,876,818,129 to 3,685,778,355 (−4.93%). Starting instead from the prerequisite gives −4.93% to two decimal places. The individual rows matter for the project's performance decision.

The [work counters](totals.tsv) distinguish a notification from a parse. There were 392,271 notifications, including 51,585 empty spans. The merge queued 290,508 of 340,686 nonempty declarations and eventually replayed 27,352 of them. It read 50,178 immediately. Only the 50,178 immediate and 27,352 replayed spans count as eliminated reads here. On SQLite and its shell the merge queued none. The [measurements per file](units.tsv) also include preliminary instruction estimates with differing paths. The table above uses the later matched runs.

Across the eight workloads the optimizer built **55,200 types instead of 159,592** and **4,830 signatures instead of 83,259**. Logical capture bytes fell from 45,295,508 to 39,778,433. Both runs stored 32,612,989 bytes of tokens and 47,411 functions. This removes redundant interpretation of those tokens. It makes no claim to eliminate the frontend's own work.

There is a space tradeoff. The optimizer's **virtual reservation grows by 6.75 MiB** per context, from 79,564,800 to 86,642,688 bytes with `MAP_NORESERVE`. It includes the bounded type walk, parameter facts and larger history entries. [Executable text](checks/footprint.txt) shrinks by 18,304 bytes and the B1 hot section by 176 bytes.

Of 1,594 fresh processes, 1,588 executed fewer estimated instructions. Five empty musl inputs cost 156 more each. A sixth, `__year_to_secs.c`, cost 154 more. All six had zero file-declaration reads available to save.

## Where the work went

[Per-symbol counting](profile-totals.tsv) assigns inlined code to its caller. The sum of those counters independently reproduced the primary estimate for all 1,594 fresh processes and all eight batches on each side. The [grouping rules](profile.awk) keep the two shared constructors separate. Net change includes shifts between functions and any changes to code outside the named groups.

| Batch | Removed reader | New type requests and bookkeeping | Shared constructors | All other changes | Net instructions |
| --- | ---: | ---: | ---: | ---: | ---: |
| [c-testsuite](profile/batch-ctest220.tsv) | −5,720,747 | +448,930 | −310,802 | +144,317 | −5,438,302 |
| [musl](profile/batch-musl1336.tsv) | −94,909,665 | +5,654,881 | −5,439,161 | −31,658,738 | −126,352,683 |
| [SQLite](profile/batch-sqlite3.tsv) | −6,571,409 | +2,878,687 | −635,085 | +32,612 | −4,295,195 |
| [SQLite shell](profile/batch-shell.tsv) | −2,545,476 | +716,646 | −234,316 | +152,401 | −1,910,745 |
| All eight | −182,985,583 | +25,402,342 | −12,657,638 | −20,798,895 | −191,039,774 |

For the six increases, [string block counts](profile/strings.tsv) show the same number of calls to `strlen` and `memchr`. Additional blocks in these functions account for +162 instructions on each empty file and +154 on the sixth file. The rest of the driver accounts for −6 and zero respectively. These tiny changes include startup and depend on code and string layout. [Details of the counter](../PROFILE.md) describe the method on the preceding build.

In [three batch passes per revision](checks/memory.tsv), the final compiler's mean peak resident set was lower in each workload. The difference ranged from 19 KiB in c-testsuite to 1,601 KiB in RAD Debugger. The small differences are within the scale of process variation. The first SQLite run on the merge incurred one major fault. All other runs had zero. Average minor faults fell in each workload.

## Where the bytes differ

All comparisons start from raw dumps or objects. The [binary reader](../../irdiff.c) is used to explain differences only after recording them. The controls distinguish the [qualifier prerequisite](../prerequisite/) from replacing the parser. The 273 supplemental inputs include 270 the standalone reader can dump and [three it rejects](../ir/rejected-O2.txt) on every revision. The production compiler emits all 273 objects.

| Comparison | Pinned IR O1 / O2 | Pinned objects O0 / O1 / O2 / O3 | Supplemental IR O1 / O2 | Supplemental objects O0 / O1 / O2 / O3 |
| --- | --- | --- | --- | --- |
| Merge → qualifier prerequisite | 0 / 0 | 0 / 0 / 0 / 0 | 1 / 1 | 0 / 1 / 1 / 1 |
| Prerequisite → final | 0 / 0 | 0 / 0 / 0 / 0 | 2 / 12 | 0 / 0 / 0 / 0 |
| Merge → final | 0 / 0 | 0 / 0 / 0 / 0 | 3 / 13 | 0 / 1 / 1 / 1 |
| Final → forced early | 0 / 0 | shared / 0 / 0 / 0 | 0 / 0 | shared / 0 / 0 / 0 |

Each cell counts files with unequal bytes. O0 uses a shared plain driver. [The object ledger](objects.tsv) and [per-file manifests](../hashes/) cover all levels. Both modes match in every one of the 3,728 readable dumps, including the supplemental set. The 95 [pinned production refusals](../fallbacks.txt) and their reasons also match the merge.

* **One changed supplemental object.** In an old-style definition, `volatile int *q, r;` makes the scalar parameter `r` volatile too. The [merge failed the new test](../prerequisite/parent.log). The separate prerequisite restores the observable access in `tq_old`. This accounts for `values-type_quals.o` at O1, O2 and O3. The architecture and alias correction leave all 1,092 supplemental objects identical to that prerequisite.
* **Additional IR metadata.** Against the prerequisite, [O1](../ir/fields-O1.txt) adds the four volatile flags lost in two `always_inline` inputs. At [O2](../ir/fields-O2.txt), 108 instructions change alias ID, four of which also gain those flags. Restoring the listed fields in a diagnostic copy reproduces the preceding bytes including the checksum. All original differences remain in the count.

## Inferred and atomic types

An early version lost `may_alias` when the declared type came from an expression. For example, given a typedef `I` carrying `may_alias`, loads through `__typeof__(glob) *p` for `extern I glob` and through `_Atomic I *q` could be assigned the ordinary integer alias class. An optimizer could then assume two accesses do not overlap. An object comparison alone missed this error.

The correction uses 24 spare bits of the optimizer build's expression record to identify the selected declaration or physical field. The record stays 16 bytes. The frontend can now pass through the alias rule and callback qualifiers for the inferred type. Atomic wrapping and array pointer markers are reconciled with the underlying type. A mixed conditional conservatively keeps the broader rule.

The [87-function input](alias.c) has [95 loads](loads.tsv). The [independent decoder](load-tags.c) checks the expected class of each slot and pointee separately. The [Clang comparison](clang-tags.awk) checks optimized LLVM load metadata. The merge disagrees with 22 expectations, including 19 overly narrow classes. Both [the initial prototype](checks/initial-alias.sha256) and [the intermediate version](alias-ir.sha256) are too narrow in 46 places. **The corrected version satisfies all 95 expectations**, including three volatile and five sequentially consistent atomic loads. Clang uses the ordinary integer class for six mixed conditionals where the corrected compiler conservatively uses the universal class.

The [execution control](run-alias.c) links each object with a separately compiled GCC caller and a Clang caller. All [24 objects](run-alias.tsv) across four modes, three levels and two tile sizes have the same hash. All 48 runs passed, covering 17,104,896 calls and 196,608 callbacks. This control found a metadata error. It did not demonstrate a runtime failure.

The [same-path estimate](checks/isolated-batch.tsv) isolates this correction at +523,404 instructions across all batches (+0.0142%). Its largest percentage cost was +0.0205% on c-testsuite. The table above includes this cost. [Fresh counts](checks/isolated-obj.tsv) include both repetitions of all four builds. The intermediate compiler was measured twice at the same paths after the six primary passes. Columns are arranged for comparison.

A separate [`__auto_type` control](auto.c) follows 14 file-scope initializers through 16 functions. The [17 loads](auto-loads.tsv) agree with Clang on alias class, volatility and atomicity. The merge lost three volatile flags and had five differing classes, including one overly narrow class. The intermediate version retained the flags but had 13 overly narrow classes. All [24 compiler objects](run-auto.tsv) match, and the GCC and Clang [callers](run-auto.c) checked each initializer and executed 3,145,728 calls across the 48 runs.

## Source and reproduction

The [source archive instructions](../../sources/README.md) give an offline route to all three commits. Use `86a243a03` as the second argument to `merged/replay.sh` for this revision. The bundle names below refer to the original checks.

The three [local commits](revisions.txt) are on `codex/6546-resolved-types`. Each carries a [sign-off](checks/dco.txt). Use one of these starting points.

| Have | Apply | Result |
| --- | --- | --- |
| Merged parent `96f196fa2` | [`6546-final.patch`](checks/final-patch.txt) | `86a243a03` tree |
| Qualifier prerequisite `7b0e12388` | [`6546-resolved.patch`](checks/resolved-patch.txt) | Same tree |
| Intermediate prototype `891dbdcff` | [`6546-alias.patch`](checks/alias-patch.txt) | Same tree |
| Repository containing `96f196fa2` | [`6546-final.bundle`](checks/bundle.txt) | All three commits |

The links above give the digests and the verified tree IDs. The bundle and patches are external to this evidence archive. Use the bundle to retain the commits. The earlier patches and bundles are historical results.

From the extracted evidence directory, check the archive and recompute the arithmetic with the following commands.

```bash
sha256sum --quiet -c SHA256SUMS
tmp=$(mktemp -d)
clang -std=c17 -Wall -Wextra -Werror -O2 audit.c -o "$tmp/audit"
"$tmp/audit" | cmp - checks/audit.txt
```

For a fresh local build on a vector-capable x86-64 Linux host, set `REPO` to the path of a local repository with the merge, `BUNDLE` to the path of `6546-final.bundle` and `I` to the optional [pinned input root](../../corpora.txt). Use the toolchain in [the method](../METHOD.md). Each command takes a new output directory. All compilation products and Git objects stay under the scratch root.

```bash
bash merged/replay.sh "$REPO" "$BUNDLE" "$tmp/replay"
bash merged/final/check-spellings.sh "$tmp/replay" "$tmp/spellings"
```

The first command verifies the bundle and trees and builds the parent and final compilers. It runs the generated headers, type checks and [alias checks](check-alias.sh). Neither command needs the external corpora. To import the branch in an existing repository, use `git -C "$REPO" fetch "$BUNDLE" refs/heads/codex/6546-resolved-types` and inspect `FETCH_HEAD`.

With the input root and matching system headers, these commands exercise the recorded compiler workloads and the live B1 comparison. They do not run a timing sweep.

```bash
bash merged/final/check-corpora.sh "$tmp/replay" "$I" "$tmp/grid"
bash merged/final/check-work.sh "$tmp/replay" "$I" "$tmp/work"
bash merged/production/compare.sh "$tmp/replay" "$I" "$tmp/live"
bash merged/production/explain.sh "$tmp/replay" "$tmp/live" "$tmp/details"
```

The [review record](../REVIEW.md) lists the public cases and the checks that address them. These commits have no public review or CI result. DeepSeek Flash's contribution was limited to [six small C controls](../../controls/), reviewed and [run locally](checks/controls.log).
