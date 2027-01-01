# The cost of a dormant optimizer on the Ryzen 7 9700X

[Report and disassembly](RESULTS.md) · [Rebuild and replay](REPLAY.md) · [Raw files](https://github.com/buster14a/buster-performance/tree/2f10dc6b5225d0e21f1d547bcd91206c9f617a09/docs/measurements/dormant-optimizer-7195-2027-01-01) · [Archive index](ARCHIVED.tsv)

The disposable executable passed the **plain `-O0`** wall-time gate against the freshly laid out `buster-cc` on [frozen buster](https://github.com/buster14a/buster/commit/f52284f6477a5f5e152c898d10e7bf29f80410f1). It compiles the front end and parts of lowering twice. The single shared front end proposed in [#7187](https://github.com/buster14a/buster/issues/7187) is still unproven. We checked optimized objects and diagnostics at `-O2` but **did not time `-O2`**.

| Plain compile | Slowest ratio | Where |
|---|---:|---|
| Eight corpora, eight placements | 1.004965 | Lua, pad 528 |
| One process for each of the 220 C tests | 1.009766 | Pad 1056, after retest |
| One process for `int x;` | 1.009410 | Pad 2112 |

The unbatched ctest220 result just clears 1.01. Its 95% interval across files was 1.00807–1.01147. Both that interval and the interval across rounds include the limit.

## Evidence for [#7195](https://github.com/buster14a/buster/issues/7195)

- **Rebuild the measured pair** with [build/rebuild](build/rebuild). It applies the [plain layout](build/a6-layout.patch) and [driver patch](build/embedded.patch) in a new directory, includes the [linker rule](build/ro.ld) and verifies the [plain](build/A6.sha256) and [combined](build/embed.sha256) executables. The recipe is for a disposable build only.
- **Trace the extra work** in the [SQLite instruction table](trace/sqlite3.tsv), [executed instructions](trace/sqlite3.samples) and [counter comparisons](counters/final-agg/sqlite3-G1.txt). The [link-only sweep](sweeps/link-report/report-final.txt) held the plain compiler objects fixed.
- **Check the gate** in the [combined sweep](sweeps/embed-report/report-final.txt), [startup ledger](small/small-final/runs/locks-ledger.tsv), [unrounded results](review.txt) and [one-process output checks](small/small-final/postflight.txt).
- **Check the stored evidence** with `bash tools/replay` from this directory in a Git clone. [SHA256SUMS](SHA256SUMS) covers this tree. [RAW.sha256](RAW.sha256) covers all 302 files in the [raw commit](https://github.com/buster14a/buster-performance/commit/2f10dc6b5225d0e21f1d547bcd91206c9f617a09). The script reads the archive in temporary storage and leaves the checkout alone.

This follows the [original four trials](https://github.com/buster14a/buster-performance/blob/a60932a6805ac481e87fe5fefd5bdc06e1846a5f/docs/measurements/one-engine-trials-7195-2026-12-31/RESULTS.md). No compiler code was submitted. Later steps and the hold on [#6915](https://github.com/buster14a/buster/issues/6915) are unchanged.
