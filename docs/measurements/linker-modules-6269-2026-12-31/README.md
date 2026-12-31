## Qualification for [buster#7014](https://github.com/buster14a/buster/pull/7014)

The [receipt](receipt.txt) covers base `2ad894a227007730f18753e84699f5bfd4e405ad` and tree `ee0e46f44f4734fb1315e51768bea11fe3b11a1f`.
The measured head is [`190c03ef1`](https://github.com/buster14a/buster/commit/190c03ef1d70e2a4692eaaae3a1ae3d80f5ecd0a). Replaying the staged move on that base, applying the hand edits over `4a3ee5c3d` and then applying `0b456a6b2` produced the same tree.
The [previous record](../linker-modules-6269-2026-12-30/README.md) qualified the tree before the [queue failure](https://github.com/buster14a/buster/actions/runs/53021244506/job/164175117865).
The job expected the old count of compilation units. The fixed workflow requires exactly one file to compile when changing the entry.
The two entry switches compiled just that file and passed ordinary dispatch locally. All 1,166 workflow policy checks passed, including a regression test for the old output format.
After buster#7210 and buster#7209 merged I rebuilt the harness and repeated all eight reports. All samples below come from the new comparison `830ddedf6119ffb8` on the Ryzen 7 9700X.

All seven scenarios passed the 1% gate after five rounds each. Across 140 builds, the largest upper confidence bound was +0.99% for clean Release wall time. No results remained open.

| Build | Wall base (s) | Head (s) | Wall change (95% CI) | CPU base (s) | Head (s) | CPU change (95% CI) | Rounds | Verdict |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | --- |
| Clean, Release | 29.16 | 28.31 | -2.88% (-6.75 to +0.99) | 182.4 | 140.7 | -22.83% (-23.10 to -22.56) | 5 | passes |
| Clean, Develop | 26.79 | 26.33 | -1.70% (-2.32 to -1.09) | 100.5 | 83.2 | -17.24% (-17.64 to -16.84) | 5 | passes |
| A declaration in the shared header | 25.96 | 26.04 | +0.32% (-0.26 to +0.89) | 64.9 | 64.2 | -1.06% (-1.16 to -0.96) | 5 | passes |
| A declaration beside the system's headers | 25.98 | 0.77 | -97.04% (-97.06 to -97.03) | 64.9 | 4.7 | -92.73% (-92.76 to -92.69) | 5 | passes |
| A declaration beside the arena's | 1.95 | 0.57 | -70.53% (-70.72 to -70.34) | 5.7 | 4.2 | -27.00% (-27.26 to -26.73) | 5 | passes |
| A function of the linker | 4.01 | 0.87 | -78.31% (-78.40 to -78.21) | 11.0 | 0.9 | -91.72% (-91.76 to -91.69) | 5 | passes |
| A function of the C compiler | 25.81 | 25.81 | +0.00% (-0.41 to +0.41) | 58.0 | 58.0 | +0.01% (-0.06 to +0.07) | 5 | passes |

[The harness report](times.report) gives wall and CPU means in seconds and the 95% intervals for the change relative to the base.
[Build inputs and samples](build-times/) include the manifest, revisions, host, log and each raw timing file. To reproduce the comparison, follow
[Comparing build times](https://github.com/buster14a/buster/blob/190c03ef1d70e2a4692eaaae3a1ae3d80f5ecd0a/docs/commands/build.md#comparing-build-times)
with the revisions above and `BUSTER_TIMES_BASE=2ad894a227007730f18753e84699f5bfd4e405ad`.

[The receipt check](finish/checks/receipt-check.txt) covers all 131 results. The seven other reports in this directory record the following checks.

- [Move](move.report) and [second application](again.report) found nothing left to move.
- [Strict comparison](code.report) found identical machine code and unchanged function addresses in five programs. Four files were identical. The file hash of `buster-ld` changed. All [33 hot functions](hot.report) kept their addresses.
- All [16 object comparisons](objects.report) passed with both driver pairs from the same `same-code` build. The inventory contained 1,927 units at each of `-O0` and `-O2`. The [C++ comparison](cxx.report) matched 38 results.
- All [30 linked files](linked.report) matched across ten inputs and three invocation modes. The daemon comparison ran with local Unix sockets available.

[Local checks](finish/checks/local.txt) account for 7,363 definitions and include the [221 files](finish/checks/standalone-files.txt) checked individually.
Develop and Release each passed 19 groups on `9c50c6112`. AddressSanitizer, ThreadSanitizer and MemorySanitizer each passed all 18 applicable groups, with the own-linker group skipped by the inventory.
On this head, all five build configurations had zero files to compile. The SHA-256 hashes of all ten tested executables stayed the same.
[Six open branches](finish/checks/open.txt) gave the two previously known exceptions. Branch buster#6915 has a different conflict in `modules.txt`. Branch buster#6684 adds an include of `tests/linker/options.c` to a file in the move.

The [reproduction scripts](../linker-modules-6269-2026-12-30/finish/) and [commands](https://github.com/buster14a/buster/blob/190c03ef1d70e2a4692eaaae3a1ae3d80f5ecd0a/docs/commands/receipt.md) describe the checks. The object comparison uses both the base and candidate drivers built for the hot-function report.
