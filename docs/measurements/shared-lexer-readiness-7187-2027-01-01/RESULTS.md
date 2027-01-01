# Shared lexer results on the 9700X

**Pass.** 704 of 704 completed corpus comparisons met the unrounded 1% limit. The slowest deciding comparison was 1.006248 (0.6248% slowdown) on shell at pad 1584 in `packed0`.

[Controller exits](checks/sweep-status.log) · [Full-precision cells](tables/cells.tsv) · [Per-corpus maxima](tables/sweeps.tsv) · [Startup](STARTUP.md) · [Active scanner and output checks](CORRECTNESS.md) · [Matched pair](MATCHED.md) · [Replay](REPLAY.md) · [Raw samples](DATA.md)

## Every comparison

Each row covers SQLite, shell, Lua 33, musl 1336, ctest220, Raddbg, Radbin and lnk at offsets 0, 528, 1056, 1584, 2112, 2640, 3168 and 3696. The table shows the largest deciding wall ratio for the candidate over the specified reference. A value above one means slower. The [release hashes](build/t4s.sha256) are identical across comparisons at the same offset. A row is complete only with 64 decisions. This is diagnostic evidence for a disposable build at [f52284f647](https://github.com/buster14a/buster/tree/f52284f647).

| Reference | Route | Worst ratio | Input and placement | Retests | Over 1% | Controller |
|---|---|---:|---|---:|---:|---|
| Matched private | Direct | 1.005725 | Shell at 2640 | 0 | 0 | [report](sweeps/tuned0/report-final.txt) |
| Matched private | Optimized | 1.005531 | SQLite at 3168 | 0 | 0 | [report](sweeps/tuned2/report-final.txt) |
| Frozen paired | Direct | 1.004356 | Shell at 3696 | 0 | 0 | [report](sweeps/paired0/report-final.txt) |
| Frozen paired | Optimized | 1.005847 | Lua 33 at 2640 | 0 | 0 | [report](sweeps/paired2/report-final.txt) |
| Original drivers | Direct | 1.002398 | Raddbg at 2112 | 0 | 0 | [report](sweeps/original0/report-final.txt) |
| Original drivers | Optimized | 0.999601 | SQLite at 2112 | 0 | 0 | [report](sweeps/original2/report-final.txt) |
| Embed | Direct | 1.005981 | Lua 33 at 2640 | 0 | 0 | [report](sweeps/embed0/report-final.txt) |
| Embed | Optimized | 1.004712 | SQLite at 2640 | 0 | 0 | [report](sweeps/embed2/report-final.txt) |
| Frozen packed | Direct | 1.006248 | Shell at 1584 | 0 | 0 | [report](sweeps/packed0/report-final.txt) |
| Frozen packed | Optimized | 1.003931 | lnk at 528 | 0 | 0 | [report](sweeps/packed2/report-final.txt) |
| A6 | Direct | 1.005911 | Lua 33 at 2640 | 0 | 0 | [report](sweeps/fresh0/report-final.txt) |

The [matched private control](build/t4p.sha256) uses two compiled scanners and the new placement policy. The frozen [paired](build/paired.sha256) and [packed](build/packed.sha256) programs are byte-for-byte rebuilds of the preceding two- and one-scanner experiments. The [original drivers, Embed and A6](build/control-binaries.sha256) come from the earlier pinned builds. Embed uses the build that also shifts the optimizer for that route. A6 exists only on the direct route. The combined executable uses explicit `-O0` and `--wf-opt -O2`. The original optimizer uses `-O2`.

## Worst placement within each corpus

Each cell is the maximum of eight deciding ratios. The suffix of the pair key gives the optimization level. The [full-precision table](tables/sweeps.tsv) identifies each worst placement and the [cell table](tables/cells.tsv) preserves both first and deciding ratios.

| Pair | SQLite | Shell | Lua 33 | musl 1336 | ctest220 | Raddbg | Radbin | lnk |
|---|---:|---:|---:|---:|---:|---:|---:|---:|
| tuned0 | 1.002613 | 1.005725 | 1.002139 | 1.000922 | 1.005591 | 1.003235 | 1.002005 | 1.004560 |
| tuned2 | 1.005531 | 1.004393 | 1.005236 | 1.005511 | 1.003228 | 1.001872 | 1.004067 | 1.004177 |
| paired0 | 1.000309 | 1.004356 | 1.002243 | 1.001798 | 1.002720 | 1.000694 | 1.002205 | 1.001774 |
| paired2 | 1.003904 | 1.002109 | 1.005847 | 1.001146 | 0.999208 | 1.002283 | 1.003221 | 1.003375 |
| original0 | 0.999961 | 1.000657 | 0.999840 | 0.997814 | 1.001753 | 1.002398 | 1.000568 | 1.001428 |
| original2 | 0.999601 | 0.991070 | 0.978000 | 0.972308 | 0.972174 | 0.991445 | 0.992936 | 0.992793 |
| embed0 | 0.999982 | 1.002806 | 1.005981 | 1.001714 | 1.005696 | 1.002676 | 1.002431 | 1.003306 |
| embed2 | 1.004712 | 0.994790 | 0.983882 | 0.976507 | 0.967107 | 0.995652 | 0.996452 | 0.999752 |
| packed0 | 1.000845 | 1.006248 | 0.998957 | 1.002296 | 1.001137 | 1.002669 | 1.004772 | 1.001789 |
| packed2 | 1.003657 | 0.999504 | 1.002021 | 1.002772 | 0.996676 | 0.999675 | 0.999937 | 1.003931 |
| fresh0 | 1.001142 | 1.000841 | 1.005911 | 1.000252 | 1.005326 | 1.003809 | 1.001317 | 1.002190 |

## Decision rule

The pinned `wf_bench --sweep --clocks` runs each corpus in a fresh process. For multi-source corpora this is one batch. At each position it makes two sets of fresh program files, with two copies of each build per set. It computes the ratio of the two arms' averages of the per-copy wall medians after the same file ran immediately before. The first run uses up to 25 rounds. Only a first unrounded ratio above 1.01 requires the four-set retest. That fresh result decides. Both the [original reader](../shared-lexer-7187-2027-01-01/tools/reference/build_sweeps_index.py) and the [additional C reader](tools/decide.c) check the raw samples. A favourable average across pads cannot offset a miss.

All 704 cells met the early-stop rule after 13 to 23 measured rounds. No cell required a retest. Even the largest upper bound for completing the remaining rounds, 1.007491 on direct ctest220 against Embed at pad 2640, stayed below the 1% limit.

### Early stopping and controls

For a short run, the controller bounds the ratio of the final medians even if the remaining observations had extreme values. It stops early only when the upper bound is below 1.0075 and the possible shift in either direction is at most 0.005. This is a bound within that measurement. It does not predict variation across later measurements. The last two columns report maxima across individual cells. The control compares the base build with a second copy of itself. Spread describes variation among its measured copies. Each is based on the observed rounds only.

| Pair | Short runs | Largest short upper bound | Largest absolute control deviation | Largest base spread |
|---|---:|---:|---|---|
| tuned0 | 64 | 1.006926 | 0.996% · ctest220 at 528 | 2.006% · SQLite at 1056 |
| tuned2 | 64 | 1.007371 | 0.930% · musl 1336 at 1584 | 1.531% · musl 1336 at 0 |
| paired0 | 64 | 1.006537 | 0.986% · ctest220 at 2640 | 1.771% · ctest220 at 2640 |
| paired2 | 64 | 1.007392 | 1.080% · musl 1336 at 1584 | 1.688% · musl 1336 at 1584 |
| original0 | 64 | 1.005440 | 1.565% · ctest220 at 528 | 2.045% · ctest220 at 528 |
| original2 | 64 | 1.002199 | 0.891% · musl 1336 at 528 | 1.534% · musl 1336 at 528 |
| embed0 | 64 | 1.007491 | 0.885% · SQLite at 528 | 2.042% · SQLite at 528 |
| embed2 | 64 | 1.007247 | 1.035% · SQLite at 1584 | 2.130% · SQLite at 1584 |
| packed0 | 64 | 1.007360 | 1.002% · ctest220 at 1584 | 1.545% · ctest220 at 1584 |
| packed2 | 64 | 1.006995 | 1.014% · musl 1336 at 0 | 1.286% · musl 1336 at 0 |
| fresh0 | 64 | 1.007297 | 0.995% · ctest220 at 3168 | 1.738% · Shell at 3168 |

Five of 704 base self-comparisons differed from one by more than 1% in absolute value. The largest was 1.015653 for direct ctest220 against the original driver at pad 528. The candidate ratio there was 0.996019, with an early-stop upper bound of 0.997899. These controls describe copy variation. They limit confidence in small speed differences across future runs. The stated gate checks the candidate's ratio on the measured files at every pad.

## Faults over the whole compilation

The [startup measure](tables/startup.tsv) is faults per compiler launch for unbatched ctest220 or `int x;`, checked at every placement. All 176 launch decisions had strictly fewer faults per file. The smallest reduction was 0.236932 on direct ctest220 against the matched control. Individual sources [can still fault more](FAULTS.md).

The numbers below are **whole-process** differences in faults per corpus run. They cover parsing, code generation, object writing and other activity beyond startup. They are separate from the per-launch test. [Resource rows](tables/resources.tsv) include both observations when a retest occurs. The summary uses only deciding rows.

| Pair | Positive cells of 64 | Minimum Δ | Maximum Δ | ctest220 minimum Δ | ctest220 maximum Δ |
|---|---:|---:|---:|---:|---:|
| tuned0 | 0 | -1.5 | 0 | -0.25 | 0 |
| tuned2 | 50 | -0.5 | 3.5 | 1.25 | 3.5 |
| paired0 | 1 | -4 | 0.25 | 0 | 0.25 |
| paired2 | 0 | -8.25 | -2.75 | -7.25 | -5 |
| original0 | 2 | -3 | 0.25 | -0.25 | 0.25 |
| original2 | 32 | -10 | 8.5 | -10 | -4 |
| embed0 | 1 | -1.25 | 0.25 | 0 | 0.25 |
| embed2 | 0 | -20 | -3.5 | -19.75 | -15.5 |
| packed0 | 3 | -4 | 0.5 | 0 | 0.5 |
| packed2 | 0 | -18.5 | -15.25 | -18.5 | -16.5 |
| fresh0 | 2 | -1.5 | 0.5 | -0.25 | 0.5 |

The [hardware counters and traces](COUNTERS.md) identify the original two table loads and the release changes. The [individual-file study](outliers/README.md) examines directive helpers on inputs with persistent increases. A claim of fault-free improvement on every individual translation unit or whole compiler invocation is unsupported.
