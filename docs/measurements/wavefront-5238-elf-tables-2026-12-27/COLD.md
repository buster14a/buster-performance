# Paired cold compiles on the Ryzen 7 9700X

The head is `7c257cc580ce3e6d83568a3b84174d7b3c8df053`.
Its merge base with main is `44984253b78fc8c52df1d770e010955903999858`.
The two stock drivers were built at eight placements from their own trees and flags
by `wf_bench --sweep`. For each corpus the tool starts a new process in each slot
on CPU 2 (SMT sibling offline). A batch corpus is one process compiling every file
in that corpus. Each arm runs twice in succession. The gate uses the second run, after
itself, in balanced base, head, head, base order. Four fresh executable copies per
build. The means of per-copy medians give one time on each side per pad.

A first pass takes 25 rounds or stops at an odd round from 13 to 23 when **all**
possible completions of those samples are below 1.0075 and within 0.5 percentage
points of the estimate. A result over 1.01 is retimed at that pad with eight copies
per build over 25 rounds. The slowest deciding head/base ratio must be at most
1.01. The report verifies the samples and the stopping bounds against the manifest.
See [how to run it](REPRODUCE.md#cold-compiles), [addresses](shape.tsv) and the
[layout caveat](WRITER.md#placement).

Time columns below are means over the eight placements in the same units on both
sides. Change is head minus base before rounding. Mean ratio is the mean of per-pad
ratios. Faster counts pads below 1. These are descriptive statistics. Judge a small
change against the copy spread and untouched stages, particularly if it changes sign.

## buster-cc

[Report with every pad and control](sweepcc/report.txt) · [times](sweepcc/walls.tsv)
· [manifest](sweepcc/manifest) · [revisions](sweepcc/revisions)
· [placements](sweepcc/build.log) · [raw](sweepcc/raw/) · [clocks](sweepcc/clocks.tsv)

| Input | Base ms | Head ms | Change µs | Mean ratio | Slowest | Pad | Faster |
|---|---:|---:|---:|---:|---:|---|---:|
| sqlite3 | 8.9067 | 8.8848 | -21.9 | 0.9975 | 0.9998 | p528 | 8/8 |
| shell | 3.3627 | 3.3436 | -19.0 | 0.9943 | 0.9959 | p1056 | 8/8 |
| lua33 | 7.5705 | 7.5755 | 5.0 | 1.0007 | 1.0042 | p0 | 3/8 |
| musl1336 | 25.2661 | 25.2460 | -20.2 | 0.9992 | 1.0010 | p528 | 6/8 |
| ctest220 | 2.4381 | 2.4388 | 0.8 | 1.0003 | 1.0074 | p0 | 6/8 |
| raddbg | 34.8981 | 34.8454 | -52.8 | 0.9985 | 1.0014 | p1584 | 6/8 |
| radbin | 9.7954 | 9.7856 | -9.8 | 0.9990 | 1.0016 | p528 | 4/8 |
| lnk | 12.5396 | 12.5275 | -12.2 | 0.9990 | 1.0011 | p1584 | 5/8 |

All 64 cells passed on first measurement, 1,138 rounds total. The worst reading,
ctest220 at p0, is +0.74% over 25 rounds. The same corpus is faster on six pads
and averages +0.03%. Lua averages +0.07%. The largest base-copy spread is 0.84%
on ctest220 and 0.58% on Lua. Only SQLite and shell move in the favorable direction
at every pad. Raddbg averages −0.15%, a smaller difference than its 0.44% maximum
copy spread. These data clear the regression gate. Use the paired stage results
to judge the improvement inside the writer.

## buster-opt

After the [prefetch trial](TUNING.md#prefetching-the-metadata-first), I stopped this
first candidate's optimizing sweep while it was [still queued](sweepopt/clocks.tsv).
It had measured zero cells. The [manifest](sweepopt/manifest), [revisions](sweepopt/revisions)
and [build log](sweepopt/build.log) identify the superseded run. No result or gate
claim for this driver on `7c257cc58`.
