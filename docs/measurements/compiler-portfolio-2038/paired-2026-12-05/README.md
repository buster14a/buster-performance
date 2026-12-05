# Paired compiler portfolio on Benchpress, 5 December 2026

This run measures the unchanged [v1 corpus](../v1/README.md) using the
paired compiler capture proposed in [Buster PR #4144](https://github.com/buster14a/buster/pull/4144).
The native input and harness pin is `83cdd8b8c57a6988ca360dd1608cdfa196319325`.
Both compilers were built in Release for Zen 5 with Clang 23.1.4 and debug
information disabled. See the [source, build and harness identities](raw/identities.txt).

| Role | Buster commit |
| --- | --- |
| Base and same-base control | [8ec8ec8e2459](https://github.com/buster14a/buster/commit/8ec8ec8e2459ad457cabbdf0ee1796cb27d6c340) |
| Candidate | [e4cb8961a46a](https://github.com/buster14a/buster/commit/e4cb8961a46ac274f9b52775393eaaa8fcc2889e) |

The A/A cohort uses the base for all three roles. The base/candidate cohort
uses the two revisions above and repeats the same base binary for the third
role. Each case/core pair uses four six-round Williams blocks. One warmup
per role precedes those blocks. Before timing, the producer qualifies both
binaries against the v1 oracle and compares each selected core count with
that binary's one-core output in the same working directory. Every
observation retains its checked output inventory digest.

The primary metric is settled process-tree latency with a 3% practical
budget per case. The paired reader derives uncertainty from four blocks
on one executable pair and host. It checks the same-base interval before
issuing a budget verdict. A/A observations share a host and executable
and cannot establish a precise long-run false-alert rate. The retained
diagnostic measures include summed process-tree CPU and a single-process
driver RSS peak. The prior [instruction and cgroup memory measurements](../benchpress-pilot-2026-11-30/README.md#per-case-results)
used separate instrumented acquisitions on the same corpus.

## Coverage and measured cost

| Cohort | Profile | Case/core pairs | Locked command time | Wrapper time with waits |
| --- | --- | ---: | ---: | ---: |
| A/A | nightly | 25 | 145.344 s | 807.850 s |
| A/A | targeted | 5 | 60.855 s | 901.557 s |
| Base/candidate | nightly | 25 | 144.303 s | 636.473 s |
| Base/candidate | targeted | 5 | 58.643 s | 267.929 s |

The 16 acquisitions used 409.145 seconds inside the locked commands and 2613.809 seconds including handoffs and waits. The longest base/candidate nightly block took 37.496 seconds against a 150-second profile limit. The compiler builds were separate acquisitions. The build log reports 74.1 and 74.5 seconds for Release compilation.

The paired cohort reported 13 passes, 17 inconclusive results, and 0 established regressions. The separately acquired A/A cohort reported 18 of 30 same-base intervals inside the symmetric budget and 0 same-base regression alerts.

The one-core strict Tier 1 object case had a +19.759% point estimate with an interval of +7.642% to +33.240%. Its same-base interval crossed the budget, so its verdict was inconclusive.

[Per-case acquisition time, settled latency, uncertainty, throughput, CPU and peak RSS](cases.tsv) · [Per-block command and wrapper times](blocks.tsv)

## Replaying the record

The capture commands and receipts are in [raw](raw). Each captured case
has a BMF manifest, ordered process observations, exact commands, reference
and lane output digests, and placement and process-load records. The
[acquisition wrapper](acquire.sh) records both the interval inside the real
host lock and the outer interval that includes waiting. Unrelated lock
holder titles and command lines are omitted from the published logs. The
timestamp receipts and acquisition status are preserved.

Use a Buster checkout containing the paired reader in PR #4144.

```sh
sha256sum --strict --check SHA256SUMS
bash replay.sh /path/to/buster /path/to/new-report
```
