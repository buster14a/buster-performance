# Empty braces for a scalar inside an object: both drivers are within 1%

[buster#6720](https://github.com/buster14a/buster/pull/6720) (#6388) makes `{}` for an element 0, also behind an earlier value,
and keeps the size that an earlier declaration gave an array. The slowest placement is 1.0054 for `buster-cc` and 1.0042 for
`buster-opt -O2`.

## buster-cc

`buster-cc`, head `553ef0c92` over its base `ddd68523f` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `9f202de5ab727fd3`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds unless marked. Short runs bound the full ratio below 1.0075 and within 0.50 percentage points of the estimate. Controls and spreads use the observed rounds only.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 0.9964 (15 rounds) | 1.0000 (15 rounds) | 1.0054 (19 rounds) | 0.9967 (15 rounds) | 0.9966 (15 rounds) | 1.0021 (15 rounds) | 0.9999 (15 rounds) | 1.0012 (15 rounds) | **0.9998** | 1.0054 | 1.0000 | 0.84% |
| shell | 0.9964 (17 rounds) | 1.0002 (17 rounds) | 1.0001 (17 rounds) | 1.0006 (17 rounds) | 1.0006 (17 rounds) | 1.0018 (17 rounds) | 1.0026 (17 rounds) | 0.9992 (17 rounds) | **1.0002** | 1.0026 | 1.0000 | 0.61% |

Within the 1% gate: the slowest placement reads 1.0054.

Compared: base `ddd68523f1a107bb9c0165df8c6057a97ecee179` with the tree `62a56a1d4d649ea707eba6017b724dcc115f6cac`, head `553ef0c92a9de34f43ef9e108cb4537c6b768d8d` with the tree `8e240017050d64ed947e888594bbc161afc87c96`. The manifest `9f202de5ab727fd3` has the hashes of what was compared.

## buster-opt -O2

`buster-opt -O2`, head `553ef0c92` over its base `ddd68523f` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `32ea15b64f3c8be5`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds unless marked. Short runs bound the full ratio below 1.0075 and within 0.50 percentage points of the estimate. Controls and spreads use the observed rounds only.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 0.9983 (15 rounds) | 1.0042 (15 rounds) | 1.0019 (15 rounds) | 1.0021 (15 rounds) | 0.9953 (15 rounds) | 1.0026 (15 rounds) | 0.9996 (13 rounds) | 1.0025 (17 rounds) | **1.0008** | 1.0042 | 0.9990 | 1.12% |
| shell | 0.9985 (15 rounds) | 1.0016 (15 rounds) | 1.0035 (17 rounds) | 0.9989 (15 rounds) | 0.9994 (17 rounds) | 0.9988 (15 rounds) | 1.0008 (15 rounds) | 0.9992 (19 rounds) | **1.0001** | 1.0035 | 1.0002 | 0.65% |

Within the 1% gate: the slowest placement reads 1.0042.

Compared: base `ddd68523f1a107bb9c0165df8c6057a97ecee179` with the tree `62a56a1d4d649ea707eba6017b724dcc115f6cac`, head `553ef0c92a9de34f43ef9e108cb4537c6b768d8d` with the tree `8e240017050d64ed947e888594bbc161afc87c96`. The manifest `32ea15b64f3c8be5` has the hashes of what was compared.

## Files

- `cc/` and `opt/` each have the sweep's `manifest` (hashes of the programs and inputs), `machine`, `run.log` and `raw/`.
- `fuzz.py SEED COUNT` makes random nested types with initializers that have `{}` and repeated designators, and compares static and
  automatic objects of both drivers with clang's. Its paths at the top name the scratch folder and the folder of the drivers.

To run a sweep again, in a checkout of buster at `553ef0c92a`, with the pinned inputs in INPUTS:

```sh
clang -O2 src/buster/tools/dev/bench.c -o build/wf_bench -lm
build/wf_bench --sweep build DIR INPUTS                                  # BUSTER_SWEEP_DRIVER=buster-opt for opt/
build/wf_bench --sweep send DIR OWNER TITLE LINK
build/wf_bench --sweep report DIR
```
