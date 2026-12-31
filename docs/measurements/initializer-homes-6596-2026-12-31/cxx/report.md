`buster-cxx`, head `506917468` over its base `5a5e5d269` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `8f3d165213c4678c`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds unless marked. Short runs bound the full ratio below 1.0075 and within 0.50 percentage points of the estimate. Controls and spreads use the observed rounds only.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| headers | 1.0005 (17 rounds) | 1.0024 (15 rounds) | 0.9965 (15 rounds) | 0.9981 (17 rounds) | 0.9986 (17 rounds) | 1.0020 (17 rounds) | 0.9970 (15 rounds) | 0.9963 (17 rounds) | **0.9989** | 1.0024 | 1.0009 | 0.68% |

Within the 1% gate: the slowest placement reads 1.0024.
evidence result speed buster-cxx headers within 1.0024

Compared: base `5a5e5d269a4924ffbb626a9812caa23f045c1d57` with the tree `a9f64d7f1f0c47024085afc8097c2c581b980e67`, head `50691746862a5d3958ffcbca79e292d7aa1c07db` with the tree `c1516a8aff7b6844c33ffd6f1672f84f9fc092e3`. The manifest `8f3d165213c4678c` has the hashes of what was compared.
evidence base 5a5e5d269a4924ffbb626a9812caa23f045c1d57 a9f64d7f1f0c47024085afc8097c2c581b980e67
evidence head 50691746862a5d3958ffcbca79e292d7aa1c07db c1516a8aff7b6844c33ffd6f1672f84f9fc092e3
evidence program base buster-cxx+0 e995a3b261a80468
evidence program base buster-cxx+1056 0e7318f8f6752b8a
evidence program base buster-cxx+1584 f13b9dbf10fc90d5
evidence program base buster-cxx+2112 fed301dd9c0d8b17
evidence program base buster-cxx+2640 23cc252e56f71b55
evidence program base buster-cxx+3168 a54cdf55dc38ecf9
evidence program base buster-cxx+3696 635c3bb8d8cbbc64
evidence program base buster-cxx+528 361c058e2ca7bce7
evidence program head buster-cxx+0 e50bcc968fdc591a
evidence program head buster-cxx+1056 d48fdd5515643a8c
evidence program head buster-cxx+1584 6047779140259e84
evidence program head buster-cxx+2112 5061dbac30d841ab
evidence program head buster-cxx+2640 32676ab82bc79a12
evidence program head buster-cxx+3168 bdd4dce57dd92765
evidence program head buster-cxx+3696 b8a45fc481cd5c7c
evidence program head buster-cxx+528 1de3d68808bb0717
evidence end
