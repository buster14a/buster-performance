# Whole projects and the conditional ceiling

## Native driver

The six native comparison files derive solely from [the per-project samples](../../runs/).
They add projects within a round. This gives each of the 1,593 sources
one compilation. The seven-project geometric mean in the
[design notebook](https://github.com/buster14a/buster/blob/codex/wf4961-delta-cad166/docs/wavefront-delta.md)
instead gives each project equal weight.

Group the original records by round and side. Retain the main and
shelf10 sides identified in [arms.tsv](../../arms.tsv). For each pair
of keys require all seven distinct projects. Sum columns 5 through
16 and take the minimum of column 17. The units sum to 1,593 and
objects sum to 16,314,624 bytes in every row, including round zero.
All observed running fractions are 1. Each round is a sum of measured
times or counters. Project visits need not be adjacent in clock time.

The first line in each group of commands below reads individual
projects. The second reads the combined traversal. Set the paths and
build the reader as described in the [reproduction guide](../../).

```bash
for run in port-time shapes-count
do
    ARM0=0 ARM1=3 "$R/stats" "$E/runs/$run.tsv"
    ARM0=0 ARM1=3 "$R/stats" "$E/analysis/whole/$run.tsv"
done
for run in hull-time beam-count quiver-count hulls-count
do
    ARM0=0 ARM1=1 "$R/stats" "$E/runs/$run.tsv"
    ARM0=0 ARM1=1 "$R/stats" "$E/analysis/whole/$run.tsv"
done
```

| File | Measured rounds | Reference median | shelf10 median | Median paired ratio |
| --- | ---: | ---: | ---: | ---: |
| [port-time](port-time.tsv) | 16 | 432.875 ms | 389.740 ms | 1.11113× |
| [hull-time](hull-time.tsv) | 14 | 433.377 ms | 389.787 ms | 1.11196× |
| [shapes-count](shapes-count.tsv) | 16 | 2992.060 M instructions | 2583.065 M instructions | 1.15834× |
| [quiver-count](quiver-count.tsv) | 16 | 2992.060 M instructions | 2583.065 M instructions | 1.15834× |
| [beam-count](beam-count.tsv) | 16 | 2992.060 M instructions | 2583.065 M instructions | 1.15834× |
| [hulls-count](hulls-count.tsv) | 20 | 2992.060 M instructions | 2583.065 M instructions | 1.15834× |

The runs reuse binaries, never compilation results. Repetition checks
variation across runs without addressing variation across builds.

## Which changes could possibly double throughput?

The [round table](phase-budget.tsv) replays the
[phase probe](../../probes/#driver-and-compiler-phases) from
[its original child records](../../queries/profile-chrono.txt).
It preserves the per-round stage totals in ms,
including round zero, with the original field names from
[phase.c](../phase.c). Take `matrix[i][a][r]->values` in that reader
before sorting. For the aggregate, add the seven vectors at each
round and recompute the overhead percentage from the two totals.
The median of each of the first 26 numeric columns after the round
number over rounds 1 through 16 agrees with the published
[phase medians](../phases.tsv) to all six printed places on all 14
project and build combinations. The two builds are the pin and
`harbor2`, an earlier integration. Only the pin is used for the table
below.

Let `T = probe_ms`, `N = native_ms`, `F = lex + intern + pp` and
`C = F + body`. Times are exclusive. Includes have their own clock.
These hypothetical ratios assume that only the specified work
changes. Each calculation happens within a round before taking
medians. Outside costs may change in a different compiler.

* The pool share is `C/T`. Halving its cost gives `T/(T-C/2)`.
* Erasing the pool gives `T/(T-C)`. The sensitivity column gives
  `N/(N-C)`, crediting the entire measured pool even when it contains
  instrumentation and using the uninstrumented wall time as the total.
* The last columns give the percentage of that pool one would have to
  eliminate for each target, `100 × (1-1/target) × T/C`. More than 100%
  means the target requires work outside the pool too.

| Project | Pool share | Half cost | Free | Sensitivity | Needed for 2× | Needed for 10× |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| SQLite | 80.6% | 1.675× | 5.160× | 5.786× | 62.0% | 111.6% |
| Lua | 59.4% | 1.423× | 2.465× | 2.616× | 84.1% | 151.4% |
| musl | 36.6% | 1.224× | 1.578× | 1.616× | 136.5% | 245.7% |
| c-testsuite | 34.5% | 1.208× | 1.527× | 1.554× | 145.0% | 260.9% |
| RAD Debugger | 68.4% | 1.520× | 3.167× | 3.253× | 73.1% | 131.5% |
| radbin | 71.2% | 1.553× | 3.472× | 3.736× | 70.2% | 126.4% |
| lnk | 73.0% | 1.575× | 3.700× | 3.952× | 68.5% | 123.3% |
| All source files | 43.2% | 1.275× | 1.760× | 1.812× | 115.8% | 208.4% |

The generous aggregate sensitivity estimate ranged from
1.803× to 1.822×
across the 16 rounds. Crediting all front and body time still leaves
a median 22.34 ms to find elsewhere for a 2× traversal.
These counterfactuals describe the measured cost structure.
They do not impose an architectural lower bound on another compiler.

## Separate follow-up

A later wall comparison, `hulls-time` with an extra s, used 20
measured rounds in the order of the five
[hulls-count compilers](../../runs/hulls-count.cmd). The recorded
[summary](hulls-time-summary.tsv) compares side 1, `shelf10`,
with side 3, `hull9`. Its last two columns are the within-run
bootstrap interval from [stats.c](../stats.c). These seven lines
were transcribed from the report before the development environment
disconnected. The underlying per-round timing log was not available
at this checkpoint. None of the estimates above relies on this run.
