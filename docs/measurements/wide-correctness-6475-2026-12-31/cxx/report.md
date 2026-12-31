`buster-cxx`, head `5258641ae` over its base `00c4f1354` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `e42f2dd135bcf366`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds unless marked. Short runs bound the full ratio below 1.0075 and within 0.50 percentage points of the estimate. Controls and spreads use the observed rounds only.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| headers | 1.0016 (17 rounds) | 0.9984 (17 rounds) | 1.0005 (15 rounds) | 1.0037 (17 rounds) | 0.9952 (15 rounds) | 0.9975 (17 rounds) | 1.0023 (15 rounds) | 1.0065 (23 rounds) | **1.0007** | 1.0065 | 0.9999 | 1.05% |

Within the 1% gate: the slowest placement reads 1.0065.
evidence result speed buster-cxx headers within 1.0065

Compared: base `00c4f13545d6069dea482620e79df6b9d09d778f` with the tree `c1516a8aff7b6844c33ffd6f1672f84f9fc092e3`, head `5258641aeb353b437ec008767ab59bad2867cd68` with the tree `ea6109374d5db50ff94a8a8a7c79ac022ff44b61`. The manifest `e42f2dd135bcf366` has the hashes of what was compared.
evidence base 00c4f13545d6069dea482620e79df6b9d09d778f c1516a8aff7b6844c33ffd6f1672f84f9fc092e3
evidence head 5258641aeb353b437ec008767ab59bad2867cd68 ea6109374d5db50ff94a8a8a7c79ac022ff44b61
evidence program base buster-cxx+0 e50bcc968fdc591a
evidence program base buster-cxx+1056 d48fdd5515643a8c
evidence program base buster-cxx+1584 6047779140259e84
evidence program base buster-cxx+2112 5061dbac30d841ab
evidence program base buster-cxx+2640 32676ab82bc79a12
evidence program base buster-cxx+3168 bdd4dce57dd92765
evidence program base buster-cxx+3696 b8a45fc481cd5c7c
evidence program base buster-cxx+528 1de3d68808bb0717
evidence program head buster-cxx+0 4ebdd0b3e115eff9
evidence program head buster-cxx+1056 fb902ec4082e0db1
evidence program head buster-cxx+1584 3425285d1273fba5
evidence program head buster-cxx+2112 aef13f24439154cc
evidence program head buster-cxx+2640 6e40d95784f0eef0
evidence program head buster-cxx+3168 e8080e9912d13b9a
evidence program head buster-cxx+3696 1ccd80a8cda6634b
evidence program head buster-cxx+528 8e4934b83e051e3c
evidence end
