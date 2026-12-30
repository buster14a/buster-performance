`buster-cxx`, head `a9f0d58fe` over its base `5314f69e8` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `a7510939c9ad16fe`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds unless marked. Short runs bound the full ratio below 1.0075 and within 0.50 percentage points of the estimate. Controls and spreads use the observed rounds only.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| headers | 1.0011 (19 rounds) | 0.9988 (17 rounds) | 1.0010 (21 rounds) | 0.9977 (17 rounds) | 0.9997 (15 rounds) | 0.9986 (17 rounds) | 1.0015 (17 rounds) | 1.0006 (17 rounds) | **0.9999** | 1.0015 | 1.0009 | 0.62% |

Within the 1% gate: the slowest placement reads 1.0015.
evidence result speed buster-cxx headers within 1.0015

Compared: base `5314f69e880d337dabe4587f6babb21209ba233b` with the tree `09534e187b9b82911f5ff715c6343cde2e5516bc`, head `a9f0d58fe9e30815d5593ea76d4bba02b17a20d8` with the tree `4038a9e1f069d56a940868311b5812d3950d35de`. The manifest `a7510939c9ad16fe` has the hashes of what was compared.
evidence base 5314f69e880d337dabe4587f6babb21209ba233b 09534e187b9b82911f5ff715c6343cde2e5516bc
evidence head a9f0d58fe9e30815d5593ea76d4bba02b17a20d8 4038a9e1f069d56a940868311b5812d3950d35de
evidence program base buster-cxx+0 1f73ca1817a7687d
evidence program base buster-cxx+1056 f99b5695e5f97f32
evidence program base buster-cxx+1584 72f9ba8b97d38137
evidence program base buster-cxx+2112 43115a43c4cc94d1
evidence program base buster-cxx+2640 f3edcb5fac429cf7
evidence program base buster-cxx+3168 7ea6db331b5a9bfd
evidence program base buster-cxx+3696 e5cd4f45f11668f3
evidence program base buster-cxx+528 a93d2efe77e48d17
evidence program head buster-cxx+0 213e4722c551662e
evidence program head buster-cxx+1056 25898e894cec0a24
evidence program head buster-cxx+1584 7fda25b0960ad6ef
evidence program head buster-cxx+2112 fe7c282b16e20eb5
evidence program head buster-cxx+2640 029e1beecf5a73fa
evidence program head buster-cxx+3168 94dab5ba1b05687f
evidence program head buster-cxx+3696 fd9798d4bce29b39
evidence program head buster-cxx+528 809260f2a20be665
evidence end
