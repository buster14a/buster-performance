# Shared lexer readiness for Buster #7187

**Pass on the [published workload tests](RESULTS.md).** Trial 4 passed **704 of 704** corpus and placement comparisons on the Ryzen 7 9700X. The highest deciding slowdown was **0.6248%**. All [176 startup comparisons](STARTUP.md) had fewer faults per compiler launch on both unbatched workloads at every tested placement. The slowest startup ratio was 1.003581.

**There are still individual regressions.** The test in the [preceding report](../shared-lexer-7187-2027-01-01/RESULTS.md) divides each placement’s launcher fault difference by the number of files. [Individual source medians](FAULTS.md) rose in 72 of 1,760 direct file-placement combinations and 123 of 1,760 optimized ones against the matched private scanner. Four optimized combinations were higher in all 28 paired launches. A literal requirement of zero increases on **every source** fails. Optimized whole-batch counts also rose in 50 of the 64 matched corpus cells.

[Replay from a Git checkout](REPLAY.md) · [Controller exits](checks/sweep-status.log) · [Raw samples by commit](DATA.md) · [Decision table](tables/qualification.tsv) · [Review and corrections](REVIEW.md) · [Clean replay](checks/clean-replay.log)

## What changed

We rebuilt the [earlier packed and paired experiment](REPRODUCTION.md) from clean sources at [f52284f647](https://github.com/buster14a/buster/tree/f52284f647). It again missed optimized startup, reaching 1.016044 on the one-declaration file and 1.011345 on unbatched ctest220. The additional read-only faults were inside the shared scanner.

Gemini 4 Neon at xhigh led the performance work. The release changes the link order and grouping of read-only data. It brings the vector mask and classification table into the first 64 KiB of the image, already reached by a header access. It clusters code reached from the scanner and the optimizer entry without selecting a configuration per pad. The [loads and counters](COUNTERS.md) show where the original cost went. The control has two trained scanners and uses the same grouping policy. The direct advantage depends in part on the [choice of data placement](FAULTS.md#how-much-depends-on-data-placement).

[Source patch](build/lexer.patch) · [Layout delta from packed and paired](build/layout.patch) · [Block profiles](build/lean-profiles) · [Private optimizer profile](build/paired-profile) · [Orders and linker scripts](build/release) · [Clean release build](build/release.mk)

## Worst corpus ratios

Each entry is the maximum over eight corpora and eight verified offsets. Both drivers use explicit levels. The original optimizer is standalone and all combined programs use `--wf-opt -O2`. The table shows wall time divided by the reference time. The unrounded numbers decide the limit.

| Reference | Direct `-O0` | Optimized `-O2` |
|---|---:|---:|
| Matched private scanner | 1.005725 · shell 2640 | 1.005531 · SQLite 3168 |
| Frozen paired | 1.004356 · shell 3696 | 1.005847 · Lua 2640 |
| Frozen packed | 1.006248 · shell 1584 | 1.003931 · lnk 528 |
| Original drivers | 1.002398 · raddbg 2112 | 0.999601 · SQLite 2112 |
| Embed | 1.005981 · Lua 2640 | 1.004712 · SQLite 2640 |
| A6 | 1.005911 · Lua 2640 | Direct only |

[All cells](tables/cells.tsv) · [Full comparisons, stopping bounds and copy variation](RESULTS.md) · [Matched experiment](MATCHED.md)

## Startup against the matched private scanner

The time and fault columns are independent maxima over eight placements. Negative fault differences are reductions. Each file starts its own process.

| Workload | Worst time ratio | Time pad | Highest Δ faults/file |
|---|---:|---:|---:|
| Direct, `int x;` | 0.988709 | 1056 | -1.000000 |
| Direct, ctest220 | 1.003581 | 3168 | -0.236932 |
| Optimized, `int x;` | 0.989756 | 3168 | -0.875000 |
| Optimized, ctest220 | 0.992636 | 1056 | -1.747159 |

All 22 extra [fresh-copy measurements](tables/supplement.tsv) kept both wall-time upper bounds below 1.01. No supplementary run replaces the first measurement. The [trial history](LAYOUTS.md) preserves rejected layouts and the [later S8a check](successor/README.md#formal-comparison-of-s8a-with-its-private-scanner) passed all optimized launch tests but missed four direct fault decisions. We did not advance it to the full sweeps.

## Correctness decision

The [independent token observation](token/README.md) detected the shared loss of a space in stringizing. A second [single-lexer check](token/single/README.md) made both modes read `<=` as `>=` through one table edit. All 10 affected checks were caught and all 98 clean and 88 unaffected comparisons passed. G1 and G2 on [#5715](https://github.com/buster14a/buster/issues/5715) were pending. These results cover a standalone part of G3.

Both routes entered exactly the same tile scanner and core at every pad. Each of the 132 linked lexer functions appears once. Static direct specialization survives in 1,428 functions that reference the fixed front. [Release equivalence](CORRECTNESS.md) covers 25,504 native object comparisons and 2,544 command and diagnostic checks. All 16 standard gates have passing results across two hosts. The initial Arch failures and the extra, known libpng sanitizer failure are documented separately. The [diagnostic pointer correction](../shared-lexer-7187-2027-01-01/checks/paste-diagnostic-only.patch) is absent from the measured programs.

This is evidence for [#7187](https://github.com/buster14a/buster/issues/7187). It leaves the production steps, both body walkers and the #6915 hold unchanged.

---
Agent session: 6b37965b-b60c-83eb-a08a-69fae63b607b (Codex thread ID, no share URL is exposed)
Model: OpenAI / GPT-6

Agent session: [private session](https://app.t3.codes/threads/b3daff85-79c6-4426-92d5-e5f035648cec/mcp%3Ae3d43258-001e-41db-8e2f-f64397e78ad6)
Model: Google Antigravity / gemini-4-neon (thought_level=xhigh)
