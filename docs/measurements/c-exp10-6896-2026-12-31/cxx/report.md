`buster-cxx`, head `e6bcd38b2` over its base `121f20e2c` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `c42056b4084ace6d`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds unless marked. Short runs bound the full ratio below 1.0075 and within 0.50 percentage points of the estimate. Controls and spreads use the observed rounds only.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| headers | 0.9978 (15 rounds) | 1.0001 (21 rounds) | 0.9994 (17 rounds) | 0.9984 (15 rounds) | 0.9957 (17 rounds) | 1.0077 | 0.9993 (17 rounds) | 1.0000 (15 rounds) | **0.9998** | 1.0077 | 1.0002 | 0.94% |

Within the 1% gate: the slowest placement reads 1.0077.
evidence result speed buster-cxx headers within 1.0077

Compared: base `121f20e2cd45f65504e7a6a24e8e15cac48b23d1` with the tree `ea6109374d5db50ff94a8a8a7c79ac022ff44b61`, head `e6bcd38b266f5020743cb1476d4c4b1e7885395d` with the tree `b498f8b3eaf41a8133524889f83908f91e3d3951`. The manifest `c42056b4084ace6d` has the hashes of what was compared.
evidence base 121f20e2cd45f65504e7a6a24e8e15cac48b23d1 ea6109374d5db50ff94a8a8a7c79ac022ff44b61
evidence head e6bcd38b266f5020743cb1476d4c4b1e7885395d b498f8b3eaf41a8133524889f83908f91e3d3951
evidence program base buster-cxx+0 4ebdd0b3e115eff9
evidence program base buster-cxx+1056 fb902ec4082e0db1
evidence program base buster-cxx+1584 3425285d1273fba5
evidence program base buster-cxx+2112 aef13f24439154cc
evidence program base buster-cxx+2640 6e40d95784f0eef0
evidence program base buster-cxx+3168 e8080e9912d13b9a
evidence program base buster-cxx+3696 1ccd80a8cda6634b
evidence program base buster-cxx+528 8e4934b83e051e3c
evidence program head buster-cxx+0 76793d710a7e3725
evidence program head buster-cxx+1056 01206ffd4091ec9a
evidence program head buster-cxx+1584 03ac49b52a13a4f3
evidence program head buster-cxx+2112 345b064798083203
evidence program head buster-cxx+2640 a3ee7f01dcd46a52
evidence program head buster-cxx+3168 2bfd8e2d88031a77
evidence program head buster-cxx+3696 1e13f2c1a51dbeac
evidence program head buster-cxx+528 21b54e7f0a3939b8
evidence end
