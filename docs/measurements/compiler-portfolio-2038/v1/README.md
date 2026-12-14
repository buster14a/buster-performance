# Buster compiler portfolio v1

[Case catalogue](cases.tsv) · [historical cost reference](cost-reference.tsv) ·
[buster#2038](https://github.com/buster14a/buster/issues/2038)

The cases cover fresh invocation, preprocessing through nested headers,
semantic checking, default and strict Tier 1 object emission, DWARF, and
source-to-executable builds. The scaling cases distinguish function lanes on
one large unit, translation-unit lanes on similar-sized units, and the
handoff of idle translation-unit lanes to one large unit. Each observation
completes the work count in the catalogue. An executable is run only for
correctness.

## Frozen inputs

| Input | Identity and provenance |
| --- | --- |
| Synthetic sources | [generate.c](generate.c) emits 32 nested guarded headers with 1,024 macro-generated declarations, 64 small functions in separate units, their caller and a skewed 1,024-function unit. [generated.sha256](generated.sha256) identifies all generated files, including the preprocessing oracle. |
| Original fixtures | [status42.c](status42.c) and [sqlite-query.c](sqlite-query.c) use Apache-2.0 WITH LLVM-exception, as do the generator and the portfolio wrapper. |
| SQLite | SQLite 3.53.2 public-domain amalgamation and shell from the existing `preprocessor-391e729af658` CI release. The SQLite manifest pins all four source files. The object recipes reuse the compile-time workload's feature definitions with the frozen include tree. The shell enables math functions and disables extension loading and threading. |
| musl | [Eight modules](musl-sources.txt) from the frozen Zig 0.14.1 corpus's musl 1.2.5 tree, mostly MIT with upstream notices. The selector and order are fixed. Use the existing per-file-job options and generated headers from that release. |
| Buster | `tools/ci/nightly.c` at [a847fd0e6253](https://github.com/buster14a/buster/blob/a847fd0e625358fe201e364f709a91a5545fdc18/tools/ci/nightly.c), under the source's terms. The case uses the frozen GNU17 macro snapshot and headers. |
| Process harness | [procbench.c from #672](https://github.com/buster14a/buster-performance/blob/01f3acd4ac1499e51260b630313342a20b7ee5fc/docs/measurements/whole-build-672-2026-11-12/scripts/tools/procbench.c), pinned by SHA-256 during preparation. |

The input archive's SHA-256 is
`ceb39bf938cd7a7469bbb53646c3318d0cbfdac4d37b6d05b183c4fd0b9898c2`.
[The CI artifact](https://github.com/buster14a/buster-performance/releases/tag/ci-corpora-preprocessor-391e729af658)
carries the source and header provenance, the packages used in the frozen tree
and their licensing notices. The portfolio references these inputs by hash.
Use a fresh `v2/` directory for a changed workload, work count, flags, input
or oracle. Preserve the old directory and use a new comparison series.

## Prepare and qualify

Use a reviewed exact commit of this repository containing both the portfolio
and the pinned probe. From the Buster checkout, with CI Clang and its
`llvm-dwarfdump` on `PATH`:

```sh
portfolio=/path/to/buster-performance/docs/measurements/compiler-portfolio-2038/v1/portfolio.sh
git fetch origin a847fd0e625358fe201e364f709a91a5545fdc18
bash tools/ci/fetch-corpus.sh /path/to/corpus
"$portfolio" prepare "$PWD" /path/to/corpus /path/to/new-prepared
"$portfolio" list nightly
"$portfolio" check musl-objects /path/to/new-prepared "$PWD/build/compiler" 2,3,4,5 /tmp/new-check
```

Substitute actual CPU IDs from the host topology here and below. Hold
Benchpress's shared lock for builds and checks on that host. Keep the prepared
tree and corpus immutable for a campaign. Preparation checks the four tree
manifests, their file closures, generated fixtures, frozen Buster source and
the probe. Qualification checks the prepared fixture and probe hashes again.

Every result checks the compiler under test on the first CPU and again, where
requested, on the supplied CPU set. It uses independent expectations or
Clang-built references. The checker must reject an invalid static assertion in
the header-heavy case. The SQLite object must link into a Clang-built API probe
that queries in-memory data. Its debug variant also passes
`llvm-dwarfdump --verify` and contains both debug-info and line sections. The
musl and skew cases compare each relocatable ELF's defined public symbols. The
strict Tier 1 case rejects fallback and links the object into a program whose
exit status must be 42. The many-unit link checks that all 64 calls contribute
to its result. The SQLite shell must report the expected arithmetic result and
library version. The single-lane and selected-lane product hashes must agree
within each build. For base and candidate, independently qualify both builds
against the same oracle and use the same corpus, flags and CPU order. Code
changes can produce different object bytes across revisions.

## Run one case and core count

Run a Release build on Benchpress. Supply the source commit and the
`build-benchmarks.sh config-id` digest associated with that build:

```sh
export PORTFOLIO_SOURCE=$(git rev-parse HEAD)
export PORTFOLIO_BUILD_CONFIG=$(bash tools/ci/build-benchmarks.sh config-id "$PORTFOLIO_SOURCE")
EXCLUSIVE_OWNER=portfolio EXCLUSIVE_TITLE='Compiler portfolio v1' \
EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/2038 \
    ~/buster-fast-bench/exclusive.sh \
    "$portfolio" run sqlite-object /path/to/new-prepared "$PWD/build/compiler" 2,3,4,5 /tmp/new-block
```

Use nested CPU sets for 1, 2, 4 and 8 physical cores, keeping CPU 2 first on
Benchpress. Pass one online CPU per physical core and leave its SMT sibling idle
or offline. The receipt records the allowed affinity, selected IDs, topology,
SMT status, governors where available, THP policy, busy processes and load.
Use the same sibling, governor and runtime policies on each side. Source,
compiler binary, case, recipe, corpus and oracle identities are recorded
alongside the measurements. A fresh output directory holds one case and core
count. The wrapper gives the command group 180 seconds plus five seconds of
kill grace. Keep raw results and the shared lock's acquisition and release
lines together. Only a result with the final `complete` marker passes the
capture checks. Keep interrupted directories as partial evidence and retry
into a new directory.

Warm recipes use tmpfs outputs, one discarded warmup before each of nine
observations, and a fresh process for each invocation. The final output must
match the preflight. The cold runtime row resets only its private runtime
snapshot before each of five observations and checks every output. Its OS page
cache can be warm. Keep cold cache and storage I/O experiments in their own
series.

## Measures and interpretation

- Primary latency uses `settle_ns`, from child release through exit of all
  descendants reaped by the probe. `wall_ns` is the direct child's wait and
  can finish before exit-helper work. Throughput divides the catalogue's
  useful work count by settled latency. A one-unit case always counts one
  completed translation unit, including at higher core counts.
- `total_cpu_us` sums user and system time of the command and separately
  reaped descendants. It counts CPU time on all worker threads and processes
  covered by their wait resource use. Raw TSV retains page faults and late
  resource fields for diagnosing changes in page state.
- `maxrss_kib` is the driver's wait4 high-water mark, which includes its
  worker threads in the same address space and can include pre-exec memory.
  For an aggregate tree measurement on a host with a delegated cgroup v2
  memory controller, set `PORTFOLIO_CGROUP` to the parent. The separate warm
  memory collection records `memory.peak` in a new leaf, including the
  probe, descendants and attributable cache. Its accounting covers the
  full diagnostic collection. Without a delegation it remains unmeasured.
- `PORTFOLIO_PMU=1` captures inherited user and kernel retired instructions
  for the process tree. Missing, zero or multiplexed counts invalidate that
  capture. The ordinary timing block leaves PMU disabled. Run PMU,
  allocation/copy tracing, stage clocks or further layout experiments as
  separate diagnostics for a case whose end-to-end result needs explanation.
- Each block retains the samples and the minimum, median and maximum by
  metric. This is within-block spread. Repeated observations of one binary
  are insufficient to certify an effect across layouts. Report every case
  and core count even when a summary spans several workloads.

## Nightly and targeted profiles

The proposed nightly profile uses the ten `nightly` cases and every core
count listed for each, for 25 independently bounded blocks per snapshot
when enabled. The other two rows, PMU runs, aggregate-memory diagnostics and
retesting with extra placements are targeted. Request a named case and CPU
set through the same recipe. A 180-second limit per block gives a 75-minute
command-time ceiling before kill grace and dispatch overhead. Use the
measured `block-ns` per row and the runner's actual lock hold, including
setup and teardown, to calibrate a tighter nightly allocation before
admission. The existing nightly ledger continues to require the complete
mandatory inventory for each state.

The [cost-reference](cost-reference.tsv) sums successful `settle_ns` values,
including recorded warmups, from the indicated labels under `raw/FILE/runs.tsv`
in [the reviewed #672 record](https://github.com/buster14a/buster-performance/tree/01f3acd4ac1499e51260b630313342a20b7ee5fc/docs/measurements/whole-build-672-2026-11-12).
The eight selected historical cohorts account for 31.863 seconds of process
measurement. Related workloads differ as labeled. Qualification, lock overhead,
new v1 cases and full v1 nightly cost still require an on-host pilot.

The existing [paired verdict reader](https://github.com/buster14a/buster/blob/2b8c2209e9889cd8d529730936dd94bdb7396187/docs/performance/readers.md#paired-performance-verdicts)
accepts the repository's `time-runs-v2` evidence. Its SQLite syntax-only case
already supplies a paired semantic-check observation with same-base controls.
For new cases, keep the settled-work observations descriptive until a bounded
producer and calibrated plan establish complete pairs, sampling order, the
independent units, and practical budgets. See [#2036](https://github.com/buster14a/buster/issues/2036)
for resumable blocks and [#1432](https://github.com/buster14a/buster/issues/1432)
for PR request identities and reporting.
