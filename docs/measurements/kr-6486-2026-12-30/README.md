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
