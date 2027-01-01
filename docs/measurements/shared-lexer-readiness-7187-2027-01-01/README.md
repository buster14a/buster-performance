# Trial 4 and its matched private scanner

**576 of 576 completed [corpus and placement comparisons](RESULTS.md) passed.** The highest deciding ratio so far is 1.006248 on shell at pad 1584 against the frozen packed build in direct mode. [All 176 startup checks](STARTUP.md) passed with fewer faults per launch at each placement. Some [individual inputs](FAULTS.md) and complete batches had more faults. The remaining reference sweeps are running.

[Identical release outputs, standard tests and sanitizer limits](CORRECTNESS.md) · [Hardware counters and faults](COUNTERS.md) · [Sweep results](RESULTS.md) · [Deciding cells](tables/cells.tsv)

[Source patch](build/lexer.patch) · [Change from packed and paired](build/layout.patch) · [Block profiles](build/lean-profiles) · [Private optimizer profile](build/paired-profile) · [Final orders and linker scripts](build/release) · [Release Makefile](build/release.mk) · [Replay](REPLAY.md)

The [standalone token check](token/README.md) caught a lost space in both preprocessors. [All 50 clean observations and 44 unaffected controls passed](token/summary.tsv). In a [second experiment](token/single/README.md) one change to the single compiled scanner made both modes read `<=` as `>=`. Both references caught all four wrong results. The 48 clean checks and 44 unaffected controls passed. The prototype remains independent of G1 and G2 on [#5715](https://github.com/buster14a/buster/issues/5715). There is no production Step 2, shared walk, merge or change to #6915.

[Baseline](REPRODUCTION.md) · [Layout trials](LAYOUTS.md) · [Review](REVIEW.md) · [Raw samples](DATA.md) · [Archived files](ARCHIVED.tsv) · [Child probes](tables/screen.tsv) · [Individual-file limits](FAULTS.md) · [Qualification table](tables/qualification.tsv)

## Matched startup verdict

**All 32 positions passed with the selected programs.** At every placement the signed difference in faults per file was negative. The slowest ratio of 1.003581 is the direct ctest220 comparison at 3168. Its between-files 95% interval is 1.000648–1.006522. The worst optimized ratios are below one. Neither workload triggered the time retest in either mode.

| Trial 4 vs matched private | Worst time ratio | Pad | Smallest reduction in faults/file |
|---|---:|---:|---:|
| Direct, `int x;` | 0.988709 | 1056 | 1.000 |
| Direct, ctest220 | 1.003581 | 3168 | 0.237 |
| Optimized, `int x;` | 0.989756 | 3168 | 0.875 |
| Optimized, ctest220 | 0.992636 | 1056 | 1.747 |

The [two-order measurements](tables/tiny-cells.tsv) use fresh outputs, normal ASLR and a new process for each source. Rows `tuned0` and `tuned2` compare the [selected executable](build/t4s.sha256) with [its matched private scanner](build/t4p.sha256). Five first-run between-files intervals extend across 1.01. The unrounded point estimates decide the gate. Fresh-copy checks are separate. See [the full decision table](tables/startup.tsv) for exact integer fault numerators and denominators.

[Nine additional matched comparisons](tables/supplement.tsv) used fresh files at those five positions and each of the four worst positions. In every one both wall-time upper bounds were below 1.01 and there were fewer faults per file. The largest upper bound was 1.003239. [Another 13 fresh comparisons](STARTUP.md#uncertainty-across-fresh-copies) covered the remaining initial intervals that crossed the limit. The intervals refer to separate comparisons, without simultaneous coverage. These checks do not replace the first estimates.

The [frozen paired and original driver results](tables/tiny.tsv) use separate measurements. Worst direct and optimized wall ratios over paired were 0.996151 and 0.976482. Against the original drivers they were 0.987117 and 0.916962. All four maxima came from unbatched ctest220. The optimized route used at least 13.75 fewer faults per launch on `int x;` and 14.11 fewer on ctest220 versus the standalone optimizer at every pad.

Worst startup ratios versus Embed were 0.984258 direct and 0.797695 optimized. The optimized comparison uses the [two-object placement](checks/embed2-O2.places), which shifts optimizer code as well as the direct code. Its early glibc initialization remains a large part of that comparison. The matched private scanner also uses delayed initialization.

The W pairs (`wmatch0/2` and `match0/2`) also cleared the time and fault thresholds. They are retained for diagnosis because they use either the unstable tie ordering, overly broad read-only placement, or both. The selected candidate resolves the [review findings](REVIEW.md). No position or input was removed from an experiment to achieve a pass.

---
Agent session: 6b37965b-b60c-83eb-a08a-69fae63b607b (Codex thread ID, no share URL is exposed)
Model: OpenAI / GPT-6

Agent session: [private session](https://app.t3.codes/threads/b3daff85-79c6-4426-92d5-e5f035648cec/mcp%3Ae3d43258-001e-41db-8e2f-f64397e78ad6)
Model: Google Antigravity / gemini-4-neon (thought_level=xhigh)
