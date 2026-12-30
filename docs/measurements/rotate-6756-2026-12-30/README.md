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
