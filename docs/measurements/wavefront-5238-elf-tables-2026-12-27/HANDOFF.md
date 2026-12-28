# Handoff for [buster#5238](https://github.com/buster14a/buster/issues/5238)

Work stopped at the owner's request on 28 December 2026. The claim is released.
[Branch](https://github.com/buster14a/buster/tree/codex/5238-elf-emission) `codex/5238-elf-emission`
is pushed at [7c257cc580ce3e6d83568a3b84174d7b3c8df053](https://github.com/buster14a/buster/commit/7c257cc580ce3e6d83568a3b84174d7b3c8df053).
Its measured base is `44984253b78fc8c52df1d770e010955903999858`.
No run is pending for this session. The branch is a draft candidate.

## What is on the branch

Only `src/buster/compiler/encode.c` changes. The [pre-implementation profile](PROFILE.md)
includes the requested copy callers, address samples and the 60% condition. Folding and
compacting local text references plus final table emission take 60.71% of mapped raddbg
writer cycles. Final table emission alone takes 35.62%. The [implementation](WRITER.md)
batches ordered patches every 128 input records, packs 16 text or ordinary data relocations
at a time, prefetches both ends of a name 24 symbols ahead and bounds the common copies
to the exact slice. Section writes from #5804, the extra-section path and TLS rules stay intact.

* [All 14 default gates](CHECKS.md) passed across split invocations on the same staged
  tree, as did MSan, TSan, v3 host comparison, Release, call graph, single-return, style,
  guard pages and undefined-symbol comparison. 1,594 objects × two drivers × two output
  paths matched byte for byte. Benchpress had no QEMU for the no-AVX-512 startup check.
* [Stock raddbg trace](RESULTS.md) fell from 1.8155M to 1.587M writer cycles, lower in
  24/24 pairs. BE_STAL fell from 8.857M to 8.774M, lower in 17/24 pairs with substantial
  variation. The other three units improved on both metrics in all nine pairs each.
* [The buster-cc sweep](COLD.md) passed all 64 cells, worst 1.0074. The buster-opt
  sweep was superseded while queued, before collecting a sample. **No optimizing
  driver timing clearance.** None of the following experiments is in the branch.

## New evidence after the first candidate

[Experiment five](scripts/fifth.plan) measured 16 builds over 32 rotating cold rounds
per unit. [Experiment six](scripts/sixth.plan) used 18 builds over 36 rounds. All
builds first matched the stock object on that unit. Each experiment also took three
warm averages of seven repetitions per build. These are diagnostic builds. Cold
figures use the mapped output and fresh processes. Warm totals in the linked tables
cover only the four instrumented intervals. Each of the four exclusive runs finished
successfully.

| Fold variant | Cold raddbg kcycles | Cold SQLite kcycles | Raddbg fold BE_STAL (k) | SQLite fold BE_STAL (k) |
|---|---:|---:|---:|---:|
| Branch | 443.2 | 98.5 | 1,681.0 | 364.4 |
| Independent prefix popcounts (ep128) | 431.5 | 96.0 | 1,654.6 | 305.9 |
| Prefetch every text target 32 ahead (ef32) | 434.0 | 107.9 | 1,328.3 | 325.3 |
| Both (epf) | 422.6 | 104.6 | 1,257.5 | 306.9 |

The prefix counts compute survivor destinations directly from the low 4, 8, 12
and 16 keep bits. Eager text prefetch also brings in sites that will never be patched.
It cost cycles on SQLite. [Cold raddbg](fifth-raddbg.txt) · [cold SQLite](fifth-sqlite3.txt)
· [warm raddbg](warm-fifth-raddbg.tsv) · [warm SQLite](warm-fifth-sqlite3.tsv)
· [raw](fifth/) · [flags](scripts/early.variants) · [patch](scripts/early.patch).

| Metadata / name lookahead | Cold raddbg names (kcycles) | Warm raddbg names (kcycles) | Cold raddbg name BE_STAL (k) | Cold SQLite names (kcycles) |
|---|---:|---:|---:|---:|
| Original base | 468.7 | 295 | 3,242.7 | 91.8 |
| Branch, name only at 24 | 256.0 | 179 | 1,352.4 | 76.9 |
| 64 / 24 (zid) | 147.4 | 135 | 443.6 | 77.9 |
| 64 / 32 (d32n) | 138.2 | 128 | 368.8 | 78.3 |

The strongest follow-up is **d32n**. For a tagged identifier 64 symbols ahead, prefetch
both `ident_str_off[id]` and `ident_str_len[id]`. Change the existing guarded lookahead
for the two name endpoints from 24 to 32. Preserve the bounds on both index expressions
and the zero-length guard. Cold raddbg writer cycles fell from 1,694.5k to 1,578.1k
versus the branch. SQLite moved from 270.7k to 272.9k. Keep the tradeoff visible.
[Cold raddbg](sixth-raddbg.txt) · [cold SQLite](sixth-sqlite3.txt)
· [warm raddbg](warm-sixth-raddbg.tsv) · [warm SQLite](warm-sixth-sqlite3.tsv)
· [raw](sixth/) · [flags](scripts/ahead.variants) · [prefetch code](scripts/lines.patch)
· [distance controls](scripts/ahead.patch). The [earlier tests](TUNING.md) also explain
why the branch uses cached stores.

## Where to resume

1. Claim the remaining work on #5238, read new comments and the draft's reviews, fetch
   the branch and verify its current merge base. The code and data above are pinned so
   a different session does not need this workspace.
2. Consider the metadata change first. Evaluate the prefix counts independently.
   The combined effect of ep128 and d32n has not been measured. A separate optional
   [seventh experiment](scripts/seventh.plan) was built locally but **never run**.
   It uses 64 / 24, not 64 / 32. Apply [early.patch](scripts/early.patch) to the
   instrumented branch, then [ready.patch](scripts/ready.patch) and build with
   `scripts/build-lines scripts/ready.variants`. Reuse the base, branch and zid probes.
   The TOUCH variants prefetch checked compressed patch addresses and zero-filled
   inactive lanes. No evidence depends on that experiment.
3. [Rebuild the baseline](METHOD.md) and follow [the reproduction guide](REPRODUCE.md)
   with the selected revision, a fresh directory, your own lock attribution and the
   pinned inputs. [followup.plan](scripts/followup.plan) is a prepared, unrun alternative
   to the separate production and gate plans. Use a fresh candidate worktree and
   candidate probes. The [last plan](scripts/last.plan) records the historical continuation.
4. For a changed head repeat the affected parity, gate and stage comparisons and **both**
   full eight-placement `wf_bench --sweep` runs on benchpress. Verify the base and head
   in each revisions file before sending. If keeping this exact head and base, the
   outstanding timing is the full buster-opt -O2 sweep. Use the harness report to check
   the 1% gate and publish the exact revisions and receipts. Check hosted CI including
   no-AVX-512 startup, DCO and clean integration with current main. Address all findings
   on GitHub and wait for cleared review before queueing.

No new issue or duplicate PR is needed. The draft keeps #5238 open.
