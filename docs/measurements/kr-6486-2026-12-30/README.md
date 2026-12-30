# Old-style declarator boundaries in the Wavefront tile reader

[Buster #6569](https://github.com/buster14a/buster/pull/6569) at `c00a15b25ab69157dcd9db887f65b049a477a4b5` over `5314f69e880d337dabe4587f6babb21209ba233b`.

## C driver

The [complete report](cc-af22c61bf724e46b/report.md) covers the default profile for a change to the declarator boundary test. It does not change the lexer, the preprocessor or how the large-unit path works. The slowest ratio of the 16 cells was 1.0042. The comparison held the Ryzen 7 9700X for 28.53 seconds. The [manifest](cc-af22c61bf724e46b/manifest), [raw samples](cc-af22c61bf724e46b/results/raw) and [machine](cc-af22c61bf724e46b/results/machine) came from the same run.

Using the PR checkout, the pinned Wavefront inputs and Clang 23.1.4, build the test binaries with the standard harness.

```sh
clang -O2 src/buster/tools/dev/bench.c -o build/wf_bench -lm
BUSTER_SWEEP_DRIVER=buster-cc build/wf_bench --sweep build build/sweep-6569-buster-cc "$INPUTS" c00a15b25a
```

## C++ placement check

The [initial Clang 23.1.4 C++ build](cxx-placement-refusal.log) failed before timing. Base placements p0 and p1584 coincided in the low 12 bits of three addresses, including `wf_handle_directive`. This set was never sent to the machine.

## Optimizer and generated programs

The [complete optimizer report](opt-4b76342fa052515d/report.md) covers the same two default corpora. All 16 cells passed. The slowest ratio was 1.0034. The comparison held the Ryzen 7 9700X for 98.07 seconds. See the [manifest](opt-4b76342fa052515d/manifest), [raw samples](opt-4b76342fa052515d/results/raw) and [machine](opt-4b76342fa052515d/results/machine).

The [object comparison](runtime/same-objects.txt) and [driver and input hashes](runtime/sha256.txt) cover 37 units built with `-O2` and with `-O2 --wf-opt` on both revisions. All 74 pairs were byte-identical. The driver pair comes from p0 of the optimizer manifest. The comparison used the [same script](../wavefront-vector-size-places-5573-2026-12-28/runtime/samerun.sh) and the [SQLite 3.53.2 speed test](https://github.com/sqlite/sqlite/blob/version-3.53.2/test/speedtest1.c) with the pinned inputs.

```sh
BUSTER_SWEEP_DRIVER=buster-opt build/wf_bench --sweep build build/sweep-6569-buster-opt "$INPUTS" c00a15b25a
s=build/sweep-6569-buster-opt
bash samerun.sh "$s/base/p0/buster-cc" "$s/head/p0/buster-cc" "$INPUTS" "$SPEEDTEST1"
```

## C++ driver

Using the cloud workspace's Debian Clang 22.1.8 on both sides, the unchanged harness accepted all eight default placements for all seven symbols. The [complete C++ report](cxx-8f2207703a1bad0c/report.md) has a slowest ratio of 1.0021. The [manifest](cxx-8f2207703a1bad0c/manifest) shows that the base and head executables at each pad were identical. The [rejected Clang 23.1.4 builds](cxx-rejected-hashes.txt) also match within each pair. The measured variation cannot be attributed to changed C++ code. The run held the Ryzen 7 9700X for 19.57 seconds. See [raw samples](cxx-8f2207703a1bad0c/results/raw) and [machine](cxx-8f2207703a1bad0c/results/machine).

The compiler on PATH for this build was Debian Clang 22.1.8. The C and optimizer measurements used Clang 23.1.4. No padding or placement rule was changed.

```sh
BUSTER_TOOLCHAIN=path BUSTER_SWEEP_DRIVER=buster-cxx build/wf_bench --sweep build build/sweep-6569-cxx-cloud "$INPUTS" c00a15b25a
```
