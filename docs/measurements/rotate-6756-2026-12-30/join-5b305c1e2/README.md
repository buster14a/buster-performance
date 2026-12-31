# Rotation query measurements after #7000

[Buster #6789](https://github.com/buster14a/buster/pull/6789) has reviewed source head `a975291aa148234577fe2793a3c6efcc61d3974a`. Its clean [merge with current main](https://github.com/buster14a/buster/commit/013c230c44f8c6e62836dfe320d775b7be9adf25) has base `5b305c1e240813975f556cae2072967cc3e6d250` and tree `b21092390b7ebbf967574fa9954c1df62aa533d0`. The two sides differ in the four feature-query answers and their fixtures. The base includes #7000 and its new compiler layout. The [earlier placement hashes](../join-80efe20b3/placement-identity/README.md) only cover the documentation change before #7000.

## Optimizer and runtime objects

The [optimizer report](opt-b1d33c2d5411dc25/report.md) covers 40 cells, five corpora and eight placements on a Ryzen 7 9700X. The slowest ratio was 1.0038. All [74 runtime object pairs](runtime/same-objects.txt) matched for the default and `--wf-opt` routes. The [p0 compiler hashes](runtime/sha256.txt) match the manifest.

Use Clang 23.1.4 with the pinned inputs and the same benchmark tool. The text profile covers the common preprocessor. Use the project runtime object comparison with the p0 pair.

```sh
export BUSTER_SWEEP_BASE=5b305c1e240813975f556cae2072967cc3e6d250
BUSTER_SWEEP_DRIVER=buster-opt BUSTER_SWEEP_CORPORA=sqlite3,shell,lua33,musl1336,ctest220 \
  build/wf_bench --sweep build build/join5-6789-opt "$INPUTS" 013c230c4
s=build/join5-6789-opt
bash samerun.sh "$s/base/p0/buster-cc" "$s/head/p0/buster-cc" "$INPUTS" "$SPEEDTEST1"
```

## C and C++ drivers

All 40 cells in the [C text profile](cc-396c2cad7b83e0f6/report.md) passed, with a slowest ratio of 1.0069. All eight [C++ header measurements](cxx-5aa4500956416a3e/report.md) passed, with a slowest ratio of 1.0008. The review head, base and trial merge are identical across the three reports.

```sh
export BUSTER_SWEEP_BASE=5b305c1e240813975f556cae2072967cc3e6d250
BUSTER_SWEEP_DRIVER=buster-cc BUSTER_SWEEP_CORPORA=sqlite3,shell,lua33,musl1336,ctest220 \
  build/wf_bench --sweep build build/join5-6789-cc "$INPUTS" 013c230c4
BUSTER_SWEEP_DRIVER=buster-cxx build/wf_bench --sweep build build/join5-6789-cxx "$INPUTS" 013c230c4
```
