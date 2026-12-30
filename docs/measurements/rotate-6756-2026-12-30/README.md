# Rotation feature queries in the C preprocessor

[Buster #6789](https://github.com/buster14a/buster/pull/6789) changes the answer to four feature queries in shared code.
The merge base is `c7289836d48750e1e4cf15cc974d41a0ed3988ac` and the head is `a975291aa148234577fe2793a3c6efcc61d3974a`.

## C++ driver

The [complete report](cxx-4be743f196cbeff7/report.md) covers all eight header placements on the Ryzen 7 9700X.
The slowest final ratio was 1.0016. The first p1056 result was 1.0129 and the automatic repeat with twice the copies was 0.9980.
Every corresponding pair of driver binaries had the same hash. The samples measure placement and run noise in this case.

The directory includes the manifest, machine identification and nine raw sample files. The harness came from Buster at
`5314f69e88`. It used the pinned Wavefront inputs and LLVM 23.1.4. Reproduce the build from that checkout with the PR and base refs available.

```sh
mkdir -p build
clang -O2 src/buster/tools/ci/fetch-pinned.c -o build/fetch-pinned
build/fetch-pinned wavefront "$INPUTS"
clang -O2 src/buster/tools/dev/bench.c -o build/wf_bench -lm
BUSTER_SWEEP_DRIVER=buster-cxx build/wf_bench --sweep build build/sweep-6789-cxx "$INPUTS" a975291aa
```

Use the shared machine's normal `wf_bench --sweep send` and `report` workflow. The [earlier C results](https://github.com/buster14a/buster-performance/tree/e1d93bcc0f/docs/measurements/c-compat-6739-2026-12-29/gates/6756/sweep-3f790a1926f4abac) are recorded separately.

## Generated programs

The [object comparison](runtime/same-objects.txt) found 74 byte-identical pairs and zero differences. It used the p528 base and head builds of `buster-opt` and the [project comparison script](../wavefront-vector-size-places-5573-2026-12-28/runtime/samerun.sh). Both invocations, `-O2` and `-O2 --wf-opt`, compiled the same 37 units on each side.

The inputs were the pinned Wavefront corpus, including SQLite 3.53.2, the Lua source files and RAD's radbin, together with [speedtest1.c](https://github.com/sqlite/sqlite/blob/version-3.53.2/test/speedtest1.c) from the matching SQLite release. The [full hashes](runtime/sha256.txt) identify the two compilers and the additional source file.

```sh
bash samerun.sh "$SWEEP/base/p528/buster-cc" "$SWEEP/head/p528/buster-cc" "$INPUTS" "$SPEEDTEST1"
```

The sweep harness names its executable `buster-cc` for every driver. The selected driver here was `BUSTER_SWEEP_DRIVER=buster-opt`.

## Optimizer

The [complete optimizer report](opt-5fc698ceb9e5056e/report.md) covers the five corpora in the `text` profile at all eight placements. The change touches the preprocessor's answers to feature queries. It leaves the implementations of the rotations unchanged. All 40 cells passed, with a slowest ratio of 1.0062 for musl at p3168. The two p528 program identifiers in the report match the generated-program comparison above.

The [manifest](opt-5fc698ceb9e5056e/manifest), [machine](opt-5fc698ceb9e5056e/results/machine) and [raw samples](opt-5fc698ceb9e5056e/results/raw) identify the comparison. Reproduce the build with the same harness, inputs and toolchain used for C++.

```sh
BUSTER_SWEEP_DRIVER=buster-opt BUSTER_SWEEP_CORPORA=sqlite3,shell,lua33,musl1336,ctest220 \
  build/wf_bench --sweep build build/sweep-6789-opt "$INPUTS" a975291aa
```
