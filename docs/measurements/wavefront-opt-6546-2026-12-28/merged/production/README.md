# What the object compiler actually lowered

[Report](../README.md) · [Reproduction](../METHOD.md) · [Per-file pinned results](current-main.tsv) · [Per-file supplemental results](current-extra.tsv)

I compared the bytes produced during O2 compilation at the return of each B1 read. This covers the object driver's order of requests, including early reads for inlining and the three inputs that the [standalone reader cannot serialize](../ir/rejected-O2.txt).

| Inputs | Files | Successful reads | Refusals | Bytes per revision | Merge to fix | Fix to resolved | Resolved to early |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| Eight pinned workloads | 1,594 | 12,200 | 95 | 4,304,099,682 | 0 | 0 | 0 |
| Supplemental cases | 273 | 12,829 | 1,560 | 867,785,273 | 1 | 80 | 0 |

The last three columns count unequal serializations of **the body just built, with the complete module tables at that point**. They include the checksum. An early read can be retried later. Counts are per successful read. Each refusal has the same function index and reason in the four runs. For `asm_ident`, `attr_init` and `loop_return`, the three missing standalone cases, all 43 successful reads matched and all three refusals agreed. The four instrumented compilers produced objects matching the corresponding unmodified release builds on all 1,867 inputs.

## Byte comparison

[The hook](current.inc) in a copy of `src/buster/compiler/opt/codegen.c` runs immediately after `wf_opt_codegen_read` computes `built`. On success it copies the module descriptor by value and narrows its function span to the newly added slot. It keeps the symbol, string, data and relocation tables and serializes using `wf_opt_dump_bin`. On refusal it reports the reason. The hook does not change the driver used for any work measurement.

Four processes run the merged parent, the qualifier fix with the old reader, the resolved version and its `--opt-eager-decls` mode. Each compiler is single-threaded. [The comparator](live-compare.c) reads four pipes. It checks the file marker, function index, slot count and length or refusal code, then compares each chunk of at most 64 KiB with `memcmp`. It also compares merge to resolved directly. No checksum, field mask, alias renumbering or text cleanup determines equality. The [negative controls](cmp-test.txt) change a byte, a header and the stream length. The [repeat](repeat.log) used freshly extracted trees and compared both the raw change list and every object's SHA-256 to the first runs.

[The changes](current-different.tsv) identify each frame. Columns `from` and `to` number the four compilers in the order above, starting at zero. `function` is the zero-based function descriptor index. `live` is the module's function count at the read. It can decrease after a rewind. The numeric suffix in a [dump filename](current-modules.tsv) is the one-based attempt within that input, including refusals.

* The fix changes just one body, `tq_old`. [Before](tq-before.ir), two no-ops and a bitcast take the place of a parameter object and its accesses. [After](tq-after.ir), the object has a slot and a volatile store and load. This is the only [difference beyond alias IDs and added volatile flags](current-unexplained.txt) in the live bodies.
* The rewrite changes 80 bodies across 12 inputs. The [108 instruction changes](extracted-fields.txt) agree one for one with the [standalone O2 observations](../ir/fields-O2.txt), including the four added volatile flags. The [diagnostic replay](explain.log) first verified the bytes and the dump names. It then used [the separate reader](../../irdiff.c) to undo those field changes in memory and reserialize. The resulting bytes match the earlier dumps, including checksums.
* Early projection matches all 25,029 successful reads with demand projection. It also matches all 1,655 refusals. This is an order check that uses the same type projector twice. The other two compilers are independent checks against the old reader.

## Why the first diagnostic reported more differences

The [first hook](live.inc) serialized the whole module after each read. There are [1,594 pinned](bytes-main.tsv) and [273 supplemental](bytes-extra.tsv) rows. A separate run with [the hashing hook](../../stream.inc) produced the attempt tables, combined by [attempts.awk](attempts.awk). The pinned runs are in [part 1](attempts-main-1.tsv) and [part 2](attempts-main-2.tsv). The supplemental runs have their own [part 1](attempts-extra-1.tsv) and [part 2](attempts-extra-2.tsv). To concatenate either pair, skip the header of part 2. Each `=` is relative to the previous column. The direct byte comparison agreed with the hash comparison for every cumulative frame. The pinned comparison covered 68,680,212,288 bytes per arm, all equal. The supplemental comparison covered 6,700,479,073 bytes per arm, with [310 unequal frames](changed-modules.tsv).

Those frames contain old slots. The production compiler can return the previous function's storage as soon as it has emitted the function. In `src/buster/compiler/opt/b1.c`, `wf_b1_drop_rows` rewinds `insts_used` and `arena.used` while leaving the old descriptor in the array. The call after emission is in `src/buster/compiler/opt/codegen.c`. Reading all old rows in the diagnostic can count the same difference many times and can expose bytes outside the current allocation.

The old reader with the fix changed ten cumulative frames. The rewrite changed 300 more. [Fourteen frames](initial-residual.txt) could not be explained by alias IDs and additional volatile flags alone. To check those, [where.c](where.c) round-trips each changed module, records the [byte positions](locations.tsv) by slot and extracts the last body. [A separate hook](locations.inc) recorded the [arena offsets](arenas.tsv) on the three affected files. [The offset check](overlap.awk) establishes the following.

* All 1,100 differing byte positions outside the checksums in `type_quals` map to 22 distinct changed bytes in `tq_old`. Five instruction and auxiliary array references overlap the changed positions in each of ten frames.
* In frames 73 and 74 of each `always_inline` input, three earlier slots report the same changed arena byte per frame. The offsets for `ai_structs`, `ai_bytes` and `ai_snapshots` point [412 or 364 bytes past the new end](overlap.tsv) in both compilers. These differences come from examining returned storage. None is present in the current body.
* The 81 pairs extracted independently from the cumulative frames have the same [before](extracted-before.sha256) and [after](extracted-after.sha256) hashes as the live serializations and the [same changed instructions](verified.txt). Only the current-body counts above measure changes to newly built code.

## Reproduce

Use the [offline replay](../replay.sh) to populate `W` or prepare three snapshots with [the method](../METHOD.md). Supply the [pinned inputs](../../corpora.txt) at `I`. The output directories below must be new. This comparison uses Linux x86-64, Bash, Clang, pkg-config, FreeType and matching system headers. The compilers in this diagnostic are built at host O0 and emit O2 objects. They are separate from the unmodified host O3 performance binaries.

```bash
q=$K/production
bash "$q/compare.sh" "$W" "$I" "$W/production"
bash "$q/explain.sh" "$W" "$W/production" "$W/explanation"
(cd "$q" && awk -f overlap.awk arenas.tsv locations.tsv | cmp - overlap.tsv)
```

[compare.sh](compare.sh) builds all four variants and verifies the recorded per-file results. [explain.sh](explain.sh) replays only the 13 changed inputs, splits the frames with [live-split.c](live-split.c) and verifies the [fields](current-flags.txt) and [text dumps](print.c). To inspect the older cumulative diagnostic instead, apply [live.inc](live.inc) at the same site as [current.inc](current.inc) and compare against `bytes-*.tsv` and [different.tsv](different.tsv). The cumulative dumps are diagnostic evidence only. The scripts stream the data without saving gigabytes of duplicate bodies.
