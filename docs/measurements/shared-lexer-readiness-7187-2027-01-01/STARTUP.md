# Startup decisions on the Ryzen 7 9700X

**All 176 workload and placement comparisons passed.** The deciding wall-time ratio peaked at 1.003581 on direct ctest220 against the matched private control. The largest optimized ratio was 0.992636 against the same control. Both jobs had strictly fewer faults per file at every placement against every reference. None of the 176 first estimates required a timing retest.

## What decides

The [earlier report](../shared-lexer-7187-2027-01-01/RESULTS.md) defines the launch cost per file using the workload's fault difference divided by the number of compiler launches. Compare the candidate and the reference inside **each** placement. For a given placement and ordering, take the median over 25 rounds after the preceding launch of the same copy. For faults take the difference of the arms' averages of those medians and divide by one or 220. Any positive difference fails. For time use the geometric mean of the per-copy ratios across both orders. A ratio strictly above 1.01 requires a fresh four-set run in place of the first two-set estimate. See the [complete recipe](REPLAY.md). Each test uses fresh outputs. The compiler runs once per file with ordinary ASLR.

The table reports two independent maxima. The pad given is for **time**. The highest fault difference can come from a different placement. A negative number in the last column means a reduction even on the least favorable pad. Display rounding has no effect on a decision.

| Reference | Route | Workload | Worst time ratio | Pad | Highest Δ faults/file |
|---|---|---|---:|---:|---:|
| Matched | -O0 | `int x;` | 0.988709 | 1056 | -1.000000 |
| Matched | -O0 | ctest220 | 1.003581 | 3168 | -0.236932 |
| Matched | -O2 | `int x;` | 0.989756 | 3168 | -0.875000 |
| Matched | -O2 | ctest220 | 0.992636 | 1056 | -1.747159 |
| Frozen paired | -O0 | `int x;` | 0.957294 | 1584 | -2.875000 |
| Frozen paired | -O0 | ctest220 | 0.996151 | 1584 | -1.226136 |
| Frozen paired | -O2 | `int x;` | 0.924366 | 3696 | -5.000000 |
| Frozen paired | -O2 | ctest220 | 0.976482 | 3696 | -5.822727 |
| Original | -O0 | `int x;` | 0.926352 | 3696 | -5.000000 |
| Original | -O0 | ctest220 | 0.987117 | 1584 | -2.539205 |
| Original | -O2 | `int x;` | 0.826934 | 1584 | -13.750000 |
| Original | -O2 | ctest220 | 0.916962 | 1056 | -14.117045 |
| Embed | -O0 | `int x;` | 0.930021 | 2112 | -5.000000 |
| Embed | -O0 | ctest220 | 0.984258 | 528 | -2.544886 |
| Embed | -O2 | `int x;` | 0.544104 | 528 | -46.000000 |
| Embed | -O2 | ctest220 | 0.797695 | 3696 | -38.605114 |
| Frozen packed | -O0 | `int x;` | 0.961226 | 1584 | -3.000000 |
| Frozen packed | -O0 | ctest220 | 0.992786 | 3696 | -1.220455 |
| Frozen packed | -O2 | `int x;` | 0.911339 | 3168 | -6.000000 |
| Frozen packed | -O2 | ctest220 | 0.967470 | 3696 | -6.856250 |
| A6 | -O0 | `int x;` | 0.921098 | 3696 | -4.875000 |
| A6 | -O0 | ctest220 | 0.985122 | 3168 | -2.542045 |

[Raw stream index](DATA.md) · [Retained inputs and reports](small) · [Full time, interval and fault table](tables/tiny-cells.tsv) · [Exact per-placement decisions](tables/startup.tsv)

### Uncertainty across fresh copies

Two independent sets give the initial between-files interval only one degree of freedom. On the 176 qualifying positions, **18 initial wall intervals** spanned 1.01, all between files. There were 13 on `int x;` and five on ctest220. The intervals between rounds did not cross the limit. The earlier point estimate still decides each row.

[22 separate measurements](tables/supplement.tsv) cover all 18, plus the four worst matched positions. In the first nine checks against the matched control, both upper bounds were at most 1.003239. The 13 additional positions covered the original direct driver, A6, frozen packed and frozen paired. Their worst new point estimate was 0.995498. Their largest upper bounds were 0.997098 between files and 0.996258 between rounds. All 22 retained a reduction in faults per launch. These are individual 95% intervals after selecting cases for follow-up. They do not have simultaneous coverage and do not replace any primary measurement.

### Default flags in the older A6 comparison

The older experiment also compared the implicit direct route to A6. We kept the explicit `-O0` comparison in the 176 decisions and repeated [the historical argument list](small/historical.tsv) separately. Neither side received an optimization flag. All 16 positions passed with no retests and lower faults per launch. The worst `int x;` ratio was 0.918812 at 3696. The worst unbatched ctest220 ratio was 0.987887 at 3168. The least favorable differences were −4.875 and −2.5375 faults per launch, respectively. See `historical` in the [decision table](tables/startup.tsv).

[The later S8a layout](successor/README.md#formal-comparison-of-s8a-with-its-private-scanner) missed four direct startup decisions under this rule. It is an alternative, like the rejected early pairs in the table. The 176 release comparisons use only the shared program `t4s`.

**What the fault limit covers.** These decisions apply to the prescribed per-file workload estimate at each placement. Repeated observations of each source separately reveal exceptions. In the [28-observation child study](FAULTS.md), 72 of 1,760 direct file-placement medians and 123 of 1,760 optimized ones exceeded the matched control. Nine optimized inputs did so at every placement. A claim of no extra fault on every individual translation unit would be false. The [directive-path investigation](outliers/README.md) narrows the cause. The isolated private-table layout in that study is an additional sensitivity check.

**References.** The matched private scanner uses the same grouping rule and a profile for its own optimizer. The frozen two-scanner and shared-scanner controls are `paired` and `packed`. Embed uses `embed2` for the optimizer so the offset moves both objects. The originals are the direct compiler and standalone optimizer. A6 is the previous direct-only layout. Each row for the optimizer in a combined program uses `--wf-opt -O2`.
