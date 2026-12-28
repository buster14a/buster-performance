# Casts to a union and arrays from compound literals: both drivers are within 1%

[buster#6632](https://github.com/buster14a/buster/pull/6632) (#6241, #6192) makes `(union U)x` an object of its own and lets
a compound literal initialize an array in a function. The slowest placement is 1.0057 for `buster-cc` and 1.0030 for
`buster-opt -O2`.

## buster-cc

`buster-cc`, head `c74685973` over its base `9229b27d8` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `a9bbde8c3d4a2ca3`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds unless marked. Short runs bound the full ratio below 1.0075 and within 0.50 percentage points of the estimate. Controls and spreads use the observed rounds only.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 1.0016 (15 rounds) | 1.0031 (15 rounds) | 0.9984 (15 rounds) | 1.0041 (17 rounds) | 0.9985 (15 rounds) | 1.0006 (15 rounds) | 1.0008 (17 rounds) | 1.0006 (15 rounds) | **1.0010** | 1.0041 | 0.9997 | 0.96% |
| shell | 0.9961 (15 rounds) | 1.0024 (17 rounds) | 1.0001 (17 rounds) | 1.0019 (17 rounds) | 1.0012 (17 rounds) | 1.0057 (19 rounds) | 1.0030 (17 rounds) | 1.0013 (17 rounds) | **1.0015** | 1.0057 | 1.0025 | 0.72% |

Within the 1% gate: the slowest placement reads 1.0057.

Compared: base `9229b27d8dbc5ea828fffac8158dc29253173e36` with the tree `a452ad198ac5eca5eb6f8233f1f73d0d5d2e390b`, head `c74685973e16b0dd0538aecba3bc35cc1a27e793` with the tree `9b4ec2ce9b933e4788fae4b6792b017b87da7903`. The manifest `a9bbde8c3d4a2ca3` has the hashes of what was compared.

## buster-opt -O2

`buster-opt -O2`, head `c74685973` over its base `9229b27d8` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `42c5735e72eab649`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds unless marked. Short runs bound the full ratio below 1.0075 and within 0.50 percentage points of the estimate. Controls and spreads use the observed rounds only.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 0.9969 (15 rounds) | 0.9982 (15 rounds) | 0.9991 (19 rounds) | 1.0000 (15 rounds) | 0.9957 (19 rounds) | 0.9969 (15 rounds) | 1.0030 (15 rounds) | 0.9997 (17 rounds) | **0.9987** | 1.0030 | 0.9996 | 1.08% |
| shell | 1.0010 (15 rounds) | 1.0013 (15 rounds) | 1.0019 (15 rounds) | 0.9991 (17 rounds) | 0.9942 (17 rounds) | 0.9980 (15 rounds) | 0.9991 (15 rounds) | 1.0014 (17 rounds) | **0.9995** | 1.0019 | 1.0004 | 0.62% |

Within the 1% gate: the slowest placement reads 1.0030.

Compared: base `9229b27d8dbc5ea828fffac8158dc29253173e36` with the tree `a452ad198ac5eca5eb6f8233f1f73d0d5d2e390b`, head `c74685973e16b0dd0538aecba3bc35cc1a27e793` with the tree `9b4ec2ce9b933e4788fae4b6792b017b87da7903`. The manifest `42c5735e72eab649` has the hashes of what was compared.

## An earlier head

`0d61af07c` lacked the check in the typer that the review asked for. `buster-cc` was within 1% there too, with 1.0046 on
sqlite3 and 1.0059 on shell as the slowest placements (manifest `ad455ec5d7b922d3`). Its raw files aren't kept here.

## Files

`cc/` and `opt/` each have the sweep's `manifest` (hashes of the programs and inputs), `machine`, `run.log` and `raw/`.
To run one again, in a checkout of buster at `c74685973`, with the pinned inputs in INPUTS:

```sh
clang -O2 src/buster/tools/dev/bench.c -o build/wf_bench -lm
build/wf_bench --sweep build DIR INPUTS                                  # BUSTER_SWEEP_DRIVER=buster-opt for opt/
build/wf_bench --sweep send DIR OWNER TITLE LINK
build/wf_bench --sweep report DIR
```
