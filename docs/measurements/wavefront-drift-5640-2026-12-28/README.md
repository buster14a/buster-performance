# Wavefront fixed-anchor drift on the 9700X

[Issue 5640](https://github.com/buster14a/buster/issues/5640) · December 28, 2026 · offline analysis only

**Use the fixed reference to find intervals worth investigating. The archive cannot certify a 1% wall-time regression.**
Six of eight cold workloads ended more than 1% slower than the first complete eight-corpus base.
The clearest accumulation of small steps is in a separate instruction trace. Across 25 observed
steps below 1% each, `radbin` added 3.05% and `lnk` 2.58%. `FILE_SCOPE` contributed most.
The 9700X's warm counters point to that same stage over the overlapping part of the interval.

[Replay and evidence map](METHOD.md) · [Frozen choices and secondary checks](PLAN.md) · [All tables](tables/)

## What the counters cover

For one cold process on one Zen 5 core writing a standalone object, use the matching warm profile's
`toks` as the single reference denominator T. For example, [SQLite at dd18efec6](tables/counters.tsv)
has T = 671,742. Production retired 156.497 instructions/T at 2.263 IPC, or **69.155 user cycles/T**,
plus 4.993 kernel cycles/T. Its 0.97083 branch misses/T price at 24.85–33.98 cycles/T at 25.6–35
cycles/miss before overlap. The observed IPC already includes stalls. Even at eight instructions/cycle,
this instruction stream alone needs 19.56 cycles/T. Neither calculation gives a floor for a different algorithm.

The [separate cache pass](../wavefront-skip-carries-2026-12-26/counters/base-cache.log#L14-L18)
gives 5.588 L1I tag misses, 9.626 Op-Cache misses and 0.244 L2 data read-block events/T.
These counts cannot establish a working set within 32 KiB of L1I, Op-Cache residency or uncovered
L2 latency. The [source table](../wavefront-skip-carries-2026-12-26/counts.tsv) uses 689,270 expanded
tokens. Using that denominator here would understate the rate relative to the stage rows.

[Warm profile 7](tables/profiles.tsv) sums to 70.250 cycles/T across nine stages. Its independent
reference is 69.979, a residual of −0.271. The cold user reading is a further −0.825 from that
reference. This difference includes driver, instrumentation and process effects. Startup alone,
planned work and irreducible work remain unknown. At `c4a534a18` the [earlier cold receipt](../wavefront-4961-ceiling-review-2026-12-17/cold/perfstat_strace_sqlite_raddbg.txt#L1-L8)
actually includes clocks. SQLite used 42.661 M user + 2.908 M kernel cycles in 8.25 ms of task
time (5.523 GHz effective), with 8.262 ms elapsed. No clock or kernel estimate is borrowed across runs.

## Cold wall time by corpus

The [December 22 proposal](https://github.com/buster14a/buster/issues/5640#issuecomment-7936259469)
names `c03ccb09c`. Its two surviving four-copy protocols cover different workloads and layouts.
The last column compares only nominal p0 against the individual old p0 captures. Changes to arguments,
builds and input provenance make those ranges historical context. They are **not confidence intervals**.

For the repeated eight-pad analysis the fixed base is `010fbb96b`, December 23, the earliest complete
main base with the same input digest. The final observed base is `39a4d4c44`, December 28,
201 first-parent merges later and seven short of the pinned tip. The [trajectory](tables/trajectory.tsv)
covers 25 base revisions. Positive percentages mean slower. The three batches are labeled with their unit counts.

| Corpus | Fixed ms | Final ms | Change | After other | Omit one pad | First two-build alert | Final p0 vs Dec 22 |
|---|---:|---:|---:|---:|---:|---|---:|
| sqlite3 | 8.803 | 8.937 | +1.53% | +1.48% | +1.46…1.65% | `7ae4aa971` | +2.97…3.17% |
| shell | 3.291 | 3.373 | +2.47% | +2.55% | +2.43…2.54% | `9f10350c5` | +3.48% |
| Lua ×33 | 7.511 | 7.581 | +0.94% | +0.91% | +0.80…1.02% | `7ae4aa971` | −1.55…−1.34% |
| musl ×1,336 | 25.199 | 25.289 | +0.36% | +0.22% | +0.26…0.49% | none | −0.66…−0.56% |
| ctest ×220 | 2.375 | 2.452 | +3.27% | +3.54% | +3.18…3.36% | `91ddff4aa` | +4.44…4.87% |
| raddbg | 33.398 | 34.825 | +4.27% | +4.28% | +4.18…4.45% | `ee9bb872c` | +5.95…6.28% |
| radbin | 9.501 | 9.748 | +2.60% | +2.57% | +2.51…2.72% | `ee9bb872c` | +4.17…4.77% |
| lnk | 12.080 | 12.528 | +3.70% | +3.73% | +3.61…3.84% | `ee9bb872c` | +5.32…6.66% |

The same six exceed 1% at the end in both main slots, after dropping the slowest copy per cell,
and using only rounds 1–13. Lua ended at +0.85% and +1.02% in the two slots. Its earlier alert cleared.
The sign reversal for the Lua and musl batches against December 22 illustrates how much the anchor matters.

### Where several small observations added up

[All maximal intervals](tables/windows.tsv) keep improvements within the run and break at any
absolute step ≥1%. These are **observed** steps. Sparse builds leave the individual merges between
observations unresolved. A window is a descriptive search result, independent of the fixed-base alert.

| Corpus | First → last | Merges | Steps up / observed | Largest increase | Net |
|---|---|---:|---:|---:|---:|
| shell | `010fbb96b → 9f10350c5` | 89 | 4 / 5 | +0.553% | +1.229% |
| ctest220 | `010fbb96b → 9f10350c5` | 89 | 4 / 5 | +0.788% | +1.105% |
| radbin | `9c22dcb85 → 9f10350c5` | 23 | 4 / 4 | +0.954% | +1.765% |
| shell | `597acf929 → 64f3782a4` | 19 | 3 / 3 | +0.645% | +1.121% |
| lua33 | same | 19 | 2 / 3 | +0.618% | +1.120% |
| radbin | same | 19 | 3 / 3 | +0.598% | +1.262% |
| ctest220 | `4f3f37c27 → 39a4d4c44` | 30 | 2 / 4 | +0.886% | +1.012% |

Three qualifications change the reading.

1. At `9f10350c5 → 597acf929` all eight jumped **1.13–2.57%**. That is a separate break,
   spanning 18 merges, including changes to the engine and `wf_bench`. SQLite's remaining 18
   observations added just 0.20%. Its final +1.53% does not demonstrate a chain of small regressions.
2. `ba27ff747 → 64f3782a4`, the last step of three windows above, reuses all eight base binaries.
   Even `raddbg` moved +0.99% there. An unchanged binary cannot confirm the preceding alert.
3. The [separate two-corpus series](tables/pair_trajectory.tsv) ends one merge later at `26eed78a3`,
   SQLite +1.65%, shell +2.45%. Its denser early sampling shows only +0.76% for shell through
   `6c0e48538` (19 steps, 82 merges). It has [no maximal small-step window over 1%](tables/pair_windows.tsv).
   Exact timing of the increase is sensitive to which builds were captured.

## Which stages grew

### 9700X warm counters

[Stock stage receipts](warm.tsv) reproduce both endpoints of the December 17–21 comparison.
The following deltas use the independent uninstrumented warm reference. Stage changes are
millions of instructions. [All nine stages, branch misses and residuals](tables/changes.tsv)
are available for each contrast.

| Unit, `c4a534a18 → 611c17495` | Cycles M | Δ cycles | Instructions M | Δ instructions | STRUCT | FILE_SCOPE | FUNC_BODY |
|---|---:|---:|---:|---:|---:|---:|---:|
| sqlite3 | 42.024 → 44.738 | +6.46% | 97.367 → 102.656 | +5.43% | +1.418 | +0.757 | +2.523 |
| shell | 14.417 → 15.139 | +5.01% | 35.066 → 36.600 | +4.37% | +0.320 | +0.363 | +0.630 |
| raddbg | 153.762 → 150.717 | −1.98% | 495.637 → 481.913 | −2.77% | +19.456 | −22.025 | −12.349 |
| radbin | 44.484 → 42.298 | −4.91% | 133.723 → 126.027 | −5.76% | +1.055 | +3.191 | −9.433 |
| lnk | 56.534 → 54.824 | −3.02% | 158.611 → 153.458 | −3.25% | +1.132 | +2.913 | −7.263 |

- **SQLite** grew mostly before `9bd9f8e99`. By then `FUNC_BODY` had added 2.008 M of its
  eventual 2.523 M and `STRUCT` all 1.418 M. Across the full interval those stages added 1.036 M
  and 0.610 M cycles. For **shell**, `FUNC_BODY` added 0.225 M cycles and `FILE_SCOPE` 0.116 M.
  Tokens and functions stayed fixed on both. Micro-op counts changed on all five inputs.
- **RAD** totals hide opposing stage movements, especially `STRUCT` in `raddbg` and `FILE_SCOPE`
  in `radbin` and `lnk`. RAD tokens changed by +8,033, +11 and +122 respectively. Function counts
  changed by −50, −52 and −50. Treat the long comparison as a workload change as well as a code change.
- **Narrow the interval to `9bd9f8e99 → 611c17495`**, 13 merges. With stable token and function
  counts, RAD warm instructions rose **1.36%, 1.73%, 1.39%** respectively. `FILE_SCOPE` contributed
  1.09, 1.39 and 0.84 percentage points of the starting total. Warm cycles moved +1.42%, +0.68%,
  −0.07%. The trace below supplies the intervening steps. No matching batch stage series survives
  in this selection.

### Fixed-flag RAD instruction trace

The [Pin ledger](../wavefront-file-scope-ledger-2026-12-22/) is from a container build.
Its 67 sampled revisions give [66 changes per unit](tables/trace.tsv). At the same narrow endpoints
as above it reads **+1.32%, +1.99%, +1.36%** in 12 observed steps. `radbin` first crossed 1%
at `fa118f437` (the interval ending at #5658), `raddbg` and `lnk` at `262bae712` (#5659).
On `radbin`, #5653 alone added 0.971%, including 0.745 points in `FILE_SCOPE`.
The next observed step added 0.458%, including 0.368 points there.

[Trace windows](tables/trace_windows.tsv) over 1% after cutting at changed input, changed
instrumentation and any ≥1% absolute step follow. Stage contributions use the initial whole compile
as denominator, in percentage points. All other stages and the unassigned remainder are in the table file.

| Unit | First → last | Steps / merges | Max rise | FILE_SCOPE | FUNC_BODY | Total |
|---|---|---:|---:|---:|---:|---:|
| raddbg | `9bd9f8e99 → c6e9b9b51` | 21 / 29 | 0.582% | +1.115 | +0.422 | +2.035% |
| radbin | `9bd9f8e99 → 6141fb520` | 25 / 35 | 0.971% | +1.765 | +0.738 | +3.049% |
| lnk | same | 25 / 35 | 0.745% | +1.168 | +0.774 | +2.582% |
| raddbg | `e5323c4bb → c84554ebc` | 25 / 33 | 0.759% | +1.651 | +0.882 | +2.601% |
| radbin | `34d31352a → c84554ebc` | 7 / 11 | 0.890% | +1.109 | +0.521 | +1.592% |
| lnk | same | 7 / 11 | 0.757% | +0.910 | +0.519 | +1.252% |

#5733 reduced `raddbg` by 2.81%. #5745 enabled more RAD input via predefines and raised totals
1.11%, 4.19% and 3.10%. #5785's function-typedef search raised `radbin` and `lnk` by 2.53%
and 2.08%, largely recovered by #5818. #5799 added trace-only work. Counting those events as
small conformance costs would obscure the other changes. These stage observations predate the cold
eight-pad history. They cannot explain its individual wall-time alerts.

### What the remaining receipts establish

The [December 21 log](../wavefront-4961-ceiling-2026-12-21/log.md#L108-L111) reports
45.12 → 45.87 M user cycles (+1.66%), 102.30 → 103.53 M instructions and no SQLite step above
0.4 M cycles. **The 55-step claim is report-only.** There are 69 first-parent merges from
`611c17495` to `f6e67882f`. Filtering to the engine and driver gives 54 plus the starting tree.
That could explain 55 points. The per-step readings and their exact selection are missing.
The separate warm files give 44.738 → 45.774 or 45.554 M cycles and 102.656 → 104.159 M
instructions. Preserve both setups. The log used each tree's flags, and cautions against mixing
in a third 41.13 M cycle setup. The later #5816, #5818, #5821 and #5823 savings cannot simply
be subtracted from the series.

Later, `f7c7ae062 → 05bdbfe16` spans #6526 and #6527. `FUNC_BODY` added 1.956 M instructions on
SQLite and 6.839 M on `raddbg` while whole warm cycles increased just 0.53% and 0.15%.
This jump merits inspection separately from the earlier trace. Reps changed from three to five.
Over the broader `dd18efec6 → 44984253b` interval, warm user cycles **fell** 2.27–2.90% on the
four available units. All four cold counter readings also fell. SQLite nevertheless added 0.737 M
warm instructions. This is why a change in instructions alone cannot establish a wall-time loss.

## Offline detection and calibration

**Prespecified screen.** Compare each main slot's after-self time with its own fixed start. Investigate when
both exceed +1% for the same workload on two consecutive distinct builds. Always show the point
estimates, after-other result, copy spread and pad sensitivity. Leave the anchor fixed through
improvements, failures and alerts. Neither a crossing nor silence qualifies a build.

[Simulation](tables/calibration.tsv) · [Controls](tables/controls.tsv) · [Held-out checks](tables/pair_controls.tsv)

| Noise from three repeated sets of identical binaries | One crossing | Two consecutive | Three consecutive¹ |
|---|---:|---:|---:|
| No drift, any corpus in 8 checks | 12.76% | 2.62% | 0.31% |
| No drift, any corpus in 24 checks | 16.33% | 7.33% | 1.34% |
| No drift, 24 checks, common +0.50% session bias | 82.65% | 61.21% | 34.94% |
| No drift, 24 checks, common +1.25% session bias | 100% | 100% | 100% |

¹ Exploratory. Omitting one repeated set at a time gives **0–18.07%** for two crossings and
**0–6.08%** for three. Within-session copy noise alone produced zero null alerts in 20,000
histories. It misses between-session movement. These are conditional simulation rates.

| Injected change to one corpus | Net after 8 checks | Two-crossing detection by 8 | By 24 | Median first alert by 24 |
|---|---:|---:|---:|---:|
| +0.10% each of first eight | +0.80% | 0–23.28% | 0–59.23% | usually unreached |
| +0.20% each | +1.61% | 74.02–100% | 96.57–100% | 7 |
| +0.25% each | +2.02% | 88.13–100% | 100% | 5–6 |
| +0.50% each | +4.07% | 100% | 100% | 3–4 |
| Immediate +1.00% | +1.00% | 32.19–56.64% | 48.01–72.01% | sometimes unreached |
| Immediate +1.50% | +1.50% | 85.43–100% | 90.35–100% | 2 |

Ranges span the eight targets. Alarms below or exactly at the budget are false crossings of
the strict threshold. The small pool cannot support a simultaneous 95% guarantee.

- The identical-arm [#6528 control](../benchpress-clocks-6528-2026-12-27/) stays within ±0.225%
  across corpora. In the [held-out delay](../wf-bench-sweep-trial-2026-12-23/#plant-the-control-which-must-fail),
  adding 200,000 loop iterations moved SQLite +0.511% and shell +1.096% before conditional retries.
  The shell slots read +1.268% and +0.925%. Even the first crossing fails the two-slot requirement,
  and there is only one build. The screen can miss a real delay.
- In the two-corpus holdout, **5 of 37** overlapping identical-binary contrasts moved SQLite
  more than 1% in magnitude. `bf6e5c289 → 9229b27d8` moved −2.018% with identical `wf_bench`
  and eight identical base hashes. The two slots moved −2.045% and −1.991%. Removing the
  slowest copy still gives −2.002%. Different heads, sessions and preceding work remain possible causes.

**Disposition.** Prioritize the early SQLite and shell `FUNC_BODY` intervals and the RAD `FILE_SCOPE`
steps above for code inspection. Treat the across-corpus December 24–25 break and the two-corpus
SQLite reversal as unresolved session or build effects. Archived evidence lacks verified matched hot
offsets across revisions, independent order reversals and enough same-binary sessions. The formal
advisory comparison remains inconclusive. No baseline promotion, gate change, compiler execution
on a workload, or hardware request is part of this record.
