# What the completed experiments show

**Keep the single-thread target open. There is no demonstrated 10× path.** The most promising measured change concerns how a fresh compiler first touches memory. None of the six completed comparisons supports a broad speedup for native batches. The measurements rule out specific architectures and cost budgets. They cannot establish a universal bound on every possible correct C compiler.

## Ranking for follow-up

Reference time divided by candidate time, using the sum of project times. Higher is better. The first three columns cover SQLite, its shell, Lua, musl, c-testsuite, RAD Debugger, radbin and the linker. The fourth covers just the three multi-input projects in separate processes. The final column is the weakest fresh-process project of eight. Each row has its own contemporaneous baseline. The order weighs cross-project consistency as well as total elapsed time.

| Design | Native × | Independent × | Fresh × | Fresh lists × | Lists winning every pad | Lowest fresh × |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| 1. folio | 1.0002 | 0.9993 | 1.0442 | 1.0522 | 3/3 | 0.9982 |
| 2. sleeve | 0.9975 | 1.0003 | 1.0281 | 1.0337 | 3/3 | 0.9955 |
| 3. drawer | 0.9989 | 1.0005 | 1.0330 | 1.0393 | 2/3 | 0.9883 |
| 4. guard | 0.9992 | 1.0085 | 1.0031 | 1.0039 | 1/3 | 0.9963 |
| 5. circuit | 0.9950 | 0.9972 | 0.9986 | 0.9991 | 0/3 | 0.9918 |
| 6. rank | 0.9727 | 0.9822 | 0.9979 | 1.0046 | 2/3 | 0.9526 |

The [summary](tables/summary.tsv) also gives geometric means, placement ranges and a common-placement bootstrap. See [project results](tables/paired.tsv), the per-placement files in [tables](tables), and [how the controls work](METHOD.md). An independent list starts over for each TU inside one process. It is the relevant batch test for the no-reuse constraint. The shipping native mode is a separate comparison against itself, including only reuse it already does. Singletons use their ordinary single-process measurements in all three aggregates. The fresh list measurements use 1,589 actual processes per pass. The output files and OS file cache are warm unless a control explicitly says otherwise. These are exploratory screens with few placements, not merge qualifications.

### 1. Folio merits a production feasibility test

The [overlay](patches/folio.diff) combines compact initial storage with a first-use mapping of all 8,192 logical member buckets to stable physical slots. It does not reduce the number of hash buckets. The member directory occupies 16 KiB, while the possible set storage occupies 512 KiB. Concentrating first writes reduces page faults. It introduces a dependency on lookup and makes rollback and reuse more delicate. Credit the **combination** until a matched factorial test isolates the directory.

| Fresh project | Main ms | Folio ms | Speedup | Placements faster | Δ minor faults |
| --- | ---: | ---: | ---: | ---: | ---: |
| lua33 | 27.829 | 27.554 | 1.0100× | 4/4 | -263 |
| musl1336 | 341.962 | 323.859 | 1.0559× | 4/4 | -46804 |
| ctest220 | 34.753 | 33.071 | 1.0509× | 4/4 | -2406 |

The sum falls from 404.544 to 384.484 ms. Resampling the four shared placements gives 1.0495–1.0571× for this set of runs. It cannot cover toolchain drift, project selection or the effect of trying many designs. The eight-project fresh sum is 475.271 to 455.171 ms. The geometric mean is just 1.0143×. The shipping native sum is 106.343 to 106.324 ms, well within placement variation. In the [separate uninstrumented binary counter comparison](tables/mechanisms.tsv), fresh musl saves 107.3 million whole-CPU cycles including 69.2 million kernel cycles. The measured user instruction count barely changes. The [page census](tables/pages.tsv) and the [time per launch](tables/process.tsv) supply independent checks. Do not extrapolate a startup gain to a large unity build.

### 2–3. Sleeve and Drawer identify where this fails

Sleeve groups the first tile data with the small-file tables. Its 1.0689× on fresh c-testsuite is larger than Folio's but its musl result is weaker. Drawer has a higher summed fresh result than Sleeve because of the weight of musl. It loses on fresh Lua at 0.9883×. Neither delivers a reliable native gain. Keep these as controls for first-touch cost and initial capacity. Do not add their ratios.

### 4–6. Reject as standalone architecture bets

* Guard collapses conditional preprocessing intervals. Its independent musl result reaches 1.0203× but Lua and c-testsuite fall to 0.9918× and 0.9972×. It does not transfer across the suite.
* Circuit contracts expression reductions. Even including actual eligible expressions, its native sum loses roughly half a percent. It leaves the ordering, typing, alias and side-effect paths in place. The small successful kernel has no demonstrated whole-command return.
* Rank drains bit masks as queues for names. Its native sum loses 2.73%, with no project win. Extra dependencies and control are expensive even when a temporary representation disappears. See [dynamic evidence](tables/recount.tsv) and the [per-stage models](tables/prices.tsv). A missing counter or trace is unknown. A modeled price is never a measured speedup.

### Partial evidence at the stop point

[Region's native comparison](tables/region.batch.tsv) reached 0.9980× by summed time on eight projects. Its [independent three-list comparison](tables/stregion.strict.tsv) reached 1.0016×. The [earlier unpaired screen](data/prefix.cold.pmu) suggests lower fresh-process costs on some lists. Region never completed a matched fresh comparison. There is no three-mode ranking for it. It also depends on linker adjacency. [Berth](patches/berth.diff) replaces that assumption with a single mapping owned by the driver. Its checks are local and its performance is unknown. The [other prototypes](DESIGNS.md) include source-to-token generation, bulk binding, alternate parsers, delayed macros, direct x86 production, vector encoding, and overlapping memory layouts. [Prepared commands](unrun/index.tsv) do not constitute measurements.

## What a tenfold replacement has to beat

The [hardware inventory](tables/metrics.tsv) includes per-top-level-byte, per-entered-byte, lexical-token, preprocessed-token and output-byte denominators. Here `B` counts entered source bytes and `t` counts tokens after preprocessing. The last column is one tenth of the measured cycles per token. This is the whole-command budget, including process, memory and output costs.

| Mode and project | Cycles/B | Cycles/t | Instructions/t | Branches/t | Mispredicts/t | Kernel % | 10× cycles/t |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| batch sqlite3 | 4.8839 | 72.305 | 152.520 | 20.82 | 0.94 | 7.501 | 7.23 |
| batch shell | 7.2466 | 95.379 | 189.657 | 27.75 | 1.09 | 13.251 | 9.54 |
| batch lua33 | 28.7041 | 77.743 | 159.607 | 25.62 | 0.88 | 9.007 | 7.77 |
| batch musl1336 | 59.1358 | 63.050 | 127.367 | 18.82 | 0.46 | 19.255 | 6.30 |
| batch ctest220 | 24.9431 | 156.926 | 256.297 | 42.23 | 1.22 | 28.225 | 15.69 |
| batch raddbg | 6.0947 | 51.937 | 135.095 | 18.74 | 0.35 | 15.037 | 5.19 |
| batch radbin | 7.8562 | 54.320 | 131.507 | 19.50 | 0.45 | 14.627 | 5.43 |
| batch lnk | 8.9426 | 59.495 | 138.302 | 20.02 | 0.56 | 13.179 | 5.95 |
| strict lua33 | 6.9822 | 173.757 | 338.392 | 57.38 | 1.80 | 14.402 | 17.38 |
| strict musl1336 | 7.4358 | 108.259 | 332.643 | 57.38 | 0.42 | 17.831 | 10.83 |
| strict ctest220 | 5.1228 | 200.618 | 545.117 | 95.51 | 0.68 | 21.473 | 20.06 |
| cold lua33 | 11.1783 | 278.179 | 346.088 | 58.27 | 2.36 | 34.764 | 27.82 |
| cold musl1336 | 25.5270 | 371.652 | 362.252 | 60.99 | 1.17 | 59.686 | 37.17 |
| cold ctest220 | 19.0906 | 747.622 | 499.277 | 86.46 | 1.88 | 65.770 | 74.76 |

* SQLite retires 142.1 user operations per preprocessed token. Its entire 10× budget allows at most 57.8 operations at eight per cycle even with the kernel free. The attributed body walk alone would take 8.05 cycles at this width against 7.23 available. Keeping current work and assuming perfect dispatch with zero kernel cost yields only 3.78× in the native sum. Halving that work under identical assumptions reaches 7.56×. See [model and sensitivity](LIMITS.md) for what has to disappear and where those assumptions fail.
* On c-testsuite the minimal-environment control that only reads primary sources and writes the original object lengths takes 0.298 ms against 0.249 ms for the entire native goal. Fresh processes take 4.412 ms against 3.637 ms. These are real executions of cheaper commands, not mathematical minima. They challenge any design that retains the same process and file behavior. Output bandwidth alone does not explain the gap.
* The evidence rejects 10× as a credible plan **for the tested work and service costs**. It does not show that every reorganization is impossible. The strongest measured fresh aggregate is the 1.0442× result above. There is no defensible positive lower bound on a suite-wide gain in every mode. A larger claim needs a working replacement and full paired tests.

No production rewrite was made. Existing language failures and the [fragmented FIFO defect](https://github.com/buster14a/buster/issues/6517) limit all differential claims. The [handoff](README.md) lists the exact continuation point.
