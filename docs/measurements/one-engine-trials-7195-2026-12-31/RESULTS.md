# Can one executable compile at `-O0` within 1% of `buster-cc`?

**Neither combined compiler met the 1.01 limit.** Against a freshly laid out `buster-cc`, the worst ratios were **1.0256** starting from the plain compiler and **1.0333** starting from the optimizer. Both occurred on batched ctest220. With the linker also in the file and a new process per input, the worst ratio was **1.0332**, with **2.03 more page faults per file** on average.

The extra structure fields and all six sets of unused checks stayed within 1% on SQLite and shell. The measurements rule out shipping the two builds as tested. They leave open whether a different implementation can meet the target.

[Issue 7195](https://github.com/buster14a/buster/issues/7195) covers step 1 of [the plan](https://github.com/buster14a/buster/issues/7187). All trials used [one frozen base](https://github.com/buster14a/buster/commit/f52284f6477a5f5e152c898d10e7bf29f80410f1) after #7175 and #7014. All compiler builds were disposable. David decides whether to proceed to step 2.

## The 1% budget on Zen 5

The [counter runs](counts-live/INDEX.md) used CPU 2 of the Ryzen 7 9700X with its sibling offline, existing output and four independent executable copies at one placement. The reference is the fresh plain compiler, A6. The 42 balanced jobs yielded 8,964 samples with all counters running 100% of the time. The table gives medians. User and kernel cycles are separate medians. The whole-program median uses their sum in each sample.

| Fresh reference | SQLite | Shell |
|---|---:|---:|
| Expanded tokens with sweep flags | 689,270 | 199,255 |
| User instructions per token | 152.008 | 184.446 |
| Branch mispredictions per token | 0.747 | 0.876 |
| User instructions per cycle | 2.313 | 2.316 |
| User + kernel cycles, millions | 45.291 + 2.981 | 15.868 + 1.702 |
| Whole cycles, millions | 48.284 | 17.568 |
| **1% in cycles, millions (per token)** | **0.483 (0.701)** | **0.176 (0.882)** |
| Page faults | 243 | 100 |
| Retired user operations, millions | 101.151 | 35.166 |
| Ideal cycles at eight operations per cycle, millions | 12.644 | 4.396 |
| L1 instruction cache / Op Cache misses, millions | 4.193 / 6.700 | 1.789 / 2.725 |
| L2 instruction requests / hits, millions | 1.905 / 1.760 | 0.818 / 0.776 |
| L2 data requests / hits, millions | 1.374 / 1.224 | 0.411 / 0.352 |

At 25.6–35 cycles per misprediction, another 0.01 per token would consume 0.256–0.350 cycles per token. That is roughly 37–50% of SQLite’s margin. This estimate and the ideal throughput bound cannot be added to predict wall time.

The [SQLite census](counts-prep/denominators/sqlite3-sweep-flags.txt) uses `SQLITE_THREADSAFE=0` and `SQLITE_OMIT_LOAD_EXTENSION`. [Without them](counts-prep/denominators/sqlite3-plain-flags.txt) the count rises to 702,364. The plan’s December 31 row borrowed a December 26 denominator. The earlier command was reconstructed, so its original denominator remains uncertain.

## What one engine adds

These are the seven rows in the plan’s “What it costs today” table. Where two results appear, SQLite comes first. Ratios divide candidate wall time by reference wall time. The worst of eight placements decides against 1.01, with a fresh four-set retest whenever the unrounded two-set result exceeds 1.01. Exact equality passes.

The first two rows and the last compare A2b, the optimizer with the plain compiler’s build flags and a fresh layout, with A6. Forced capture is off in A2b only for this non-SPMD control. The intervals for the first two rows are 95% paired-round bootstrap intervals conditional on those four copies at one placement. Placement ranges elsewhere describe observed variation.

| Added work | Step | Measured cost | Uncertainty | What we learned |
|---|---:|---|---|---|
| Front end and memory plan, user cycles | 2 | +1.178M / +0.383M | +1.111–1.233M / +0.356–0.416M | Matching build flags and layout training still leaves user work. This comparison also includes startup and code placement. |
| Same comparison, kernel cycles | 2 | +0.314M / +0.239M and +92 / +84 faults | +0.286–0.364M / +0.227–0.261M | Capture alone cannot explain the faults. The plain startup and initial read removed 85 / 76 in a separate comparison. |
| Startup, options and unused code | 3 | Full executable on unbatched ctest220, +2.775 µs and +2.027 faults per file on average | Ratios 1.01985–1.03320 across placements | All eight retests exceeded 1.01. The extra faults also exceed the plan’s limit. |
| Mode test at each walk step | 4 | Mean 0.99929 / 0.99988 | Worst 1.00475 / 1.00698 | The unused switch fits here. No active hooks were timed. |
| Position test at micro-op stores | 5 | Four-helper replay, mean 1.00149 / 1.00260 | Worst 1.00345 / 1.00778 | Both this form and the extended checks fit. Individual vector lanes were not tested. |
| Position tests in lexer and preprocessor | 5 | One per 64-byte block, mean 0.99809 / 0.99915 | Worst 1.00198 / 1.00225 | This placement of inactive tests fits. The cost of recording positions remains unknown. |
| First two rows together, whole runs | 2 | Mean 1.02953 / 1.03571 | Ranges 1.02728–1.03154 / 1.03190–1.04129 | All 16 retests exceeded 1.01 despite matching objects. |

[User and kernel counts for SQLite](counts-live/live-20270101T004243Z/aggregates/agg-A-sqlite3-G1.txt) · [Shell counts](counts-live/live-20270101T004243Z/aggregates/agg-A-shell-G1.txt) · [Trial A measurements](sweeps-a/all-cells-full-precision.tsv) · [Trials B and D](sweeps-bd/all-cells-full-precision.tsv) · [Trial C](sweeps-c/all-comparisons.tsv)

## Which work remains in the combined compiler?

The [real baseline](baseline/elf-43-summary.txt) produced different objects. Per warning mode, both drivers accepted 401 of 424 inputs and rejected the same 23 with matching messages. Of the 401, **43 objects differed** despite identical machine instructions in `.text`. The unmodified optimizer forces capture of function bodies at `-O0` for SPMD. Its timing against A6 averaged 1.12485 / 1.11104 and is diagnostic only. The [capture-off control](trial-a/INDEX.md) restored matching objects on ordinary inputs but failed an SPMD case.

At one placement the capture-off change removed 61.6% / 51.9% of the cycle gap while changing output. Within the equal-output group, matching the build flags and training a layout saved 2.32% / 2.65% of cycles. Omitting optimizer setup saved another 0.67% / 1.03% against its own predecessor. Adopting the plain startup and first read saved 0.56% / 0.58% against the preceding build.

| [Eight-placement comparison](sweeps-a/INDEX.md) | Over 1.01 after retests | Worst ratio |
|---|---:|---:|
| Plain compiler first with optimizer included (A4R / A6) | 63 of 64 | 1.0256 |
| Optimizer first with plain startup (A4 / A6) | 64 of 64 | 1.0333 |
| A4R against the committed layout | 48 of 64 | 1.0224 |
| Fresh layout alone against committed layout | 0 of 16 | 1.0020 |
| Optimizer fields alone (A5 / A6) | 0 of 16 | 1.0022 |
| A4R against fields alone | 15 of 16 | 1.0200 |

The first three comparisons cover eight workloads. The rest cover SQLite and shell. With the optimizer dormant, A4R still retired 2.937M / 0.922M more user instructions than A6. The fields-only result makes those extra instructions worth investigating. The runs do not isolate specific checks from layout changes.

## Small files and the cost of the linker

[Trial C](sweeps-c/INDEX.md) used the stock `--pair --both-orders` runner, 25 rounds and new outputs. Its predeclared wall statistic was the between-files estimate, tested before rounding. Each ctest220 sample ran 220 separate compiler processes. Both sides include the launcher and waits.

| Change on ctest220 | Mean wall change | Worst wall ratio | Mean extra page faults per file |
|---|---:|---:|---:|
| Link the dormant optimizer into the plain driver | +1.976% | 1.02996 | +1.743 |
| Add the literal `cc` command | +0.109% | 1.00625 | −0.009 |
| Link in `buster-ld` | +0.552% | 1.00914 | +0.292 |
| Full executable against fresh plain compiler | +2.746% | 1.03320 | +2.027 |

Each change uses its own preceding build as reference. The full comparison was measured directly. The literal command added up to 0.0057 faults per file on two placements, within the observed control variation. The linker added faults on every placement. Its worst between-files ratio was 1.00914 while the between-rounds estimate there was 1.01044.

The full executable took 103.837 µs per file versus 101.062 µs. At its worst placement the 95% wall intervals were 1.03111–1.03530 between files and 1.03249–1.03487 between rounds. Both lower bounds exceeded 1.01 at every placement. Comparing identical executables gave 0.99650–1.00071 across placements.

On `int x;` the full build peaked at 1.00986 with 44 faults on each side. The two intervals there, 0.99153–1.02852 and 0.99744–1.01890, are too wide to resolve a 1% effect.

## Sharing the walks

All 96 [inactive-check comparisons](sweeps-bd/INDEX.md) met the limit against the committed plain compiler. Combining the mode test and four store checks peaked at 1.00644. The extended store checks peaked at 1.00554 alone and 1.00769 with the mode test. Grouped writes got one check per group. These results cannot choose the engine for `-g`. #6915 stays on hold.

The [shared statement loop](trial-d/INDEX.md) matched the original optimizer’s output at each level. Worst ratios were 1.00923 at `-O0` after one required retest and 1.00605 at `-O2`. The production gate expected the old split symbol. The [check counting the real shared loop](trial-d/logs/d1v2-wf-gates-strict.log) found **27,668 hot bytes**, up from 24,145. That exceeds the 24 KiB budget by 3,092 bytes even though Zen 5 has a 32 KiB instruction cache. The build remains diagnostic. David has been asked whether the timing result alone warrants a disposable expression-walk trial. None has run.

The host GCC made six listed calling-convention cases pass unexpectedly. With [the pinned GCC](trial-d/logs/d1v2-wf-gates-diag-calls-gcc20260810.log), all 43,200 pairings matched expectations. The size failure remained.

## Evidence and limits

The [record index](README.md) links the patches, binary hashes and commands. The [archive map](ARCHIVED.tsv) identifies the Git commits holding 768 files of raw evidence. The timed pairs used the same inputs and a fixed source timestamp. Trial A checked outputs at the first placement before timing and [all placements afterward](sweeps-a/object-equivalence-all-pads.txt). B and D checked every placement before timing. C checked all 7,072 outputs before and after timing on the 9700X.

An offline interval calculation failed after one initial duplicate-control run. Its [raw samples and timer output survived](sweeps-c/AUDIT-NOTE-RECOVERED-P0-TINY.md), but its original command, start time and hold duration were lost. All 80 deciding comparisons have directly recorded holds. The corrected checker matched all 1,176 printed timing and cycle statistics.
