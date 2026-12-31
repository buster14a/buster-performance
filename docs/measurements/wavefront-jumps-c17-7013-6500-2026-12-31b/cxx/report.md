`buster-cxx`, head `440b5f2aa` over its base `6c8ecaa0a` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `bbcfcb69038439c1`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds unless marked. Short runs bound the full ratio below 1.0075 and within 0.50 percentage points of the estimate. Controls and spreads use the observed rounds only.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| headers | 1.0007 (17 rounds) | 0.9971 (17 rounds) | 1.0008 (17 rounds) | 0.9999 (17 rounds) | 0.9973 (17 rounds) | 1.0015 (15 rounds) | 1.0010 (15 rounds) | 0.9990 (17 rounds) | **0.9997** | 1.0015 | 1.0011 | 1.11% |

Within the 1% gate: the slowest placement reads 1.0015.
evidence result speed buster-cxx headers within 1.0015

Compared: base `6c8ecaa0a0b2cf7beaddca238058d9b3d29cd009` with the tree `0031f6b79aa4d0ddbaca9b5a115f9531252d1c9d`, head `440b5f2aac5e09d8a000215dc29891fb37b9ae7b` with the tree `90344706664cbca8a392c9a2efe5b0f66888fe27`. The manifest `bbcfcb69038439c1` has the hashes of what was compared.
evidence base 6c8ecaa0a0b2cf7beaddca238058d9b3d29cd009 0031f6b79aa4d0ddbaca9b5a115f9531252d1c9d
evidence head 440b5f2aac5e09d8a000215dc29891fb37b9ae7b 90344706664cbca8a392c9a2efe5b0f66888fe27
evidence program base buster-cxx+0 42c21157f664cd47
evidence program base buster-cxx+1056 765e6589fce944e7
evidence program base buster-cxx+1584 c8fc76499ec07fd9
evidence program base buster-cxx+2112 98c8ae82f9a38d5f
evidence program base buster-cxx+2640 5c2702f633846b3f
evidence program base buster-cxx+3168 324c175b309fbbaf
evidence program base buster-cxx+3696 a22f387f9063b5f8
evidence program base buster-cxx+528 23a15a55bfe7f8c2
evidence program head buster-cxx+0 2987a89a5a53191e
evidence program head buster-cxx+1056 5e704340597f813b
evidence program head buster-cxx+1584 82465a6e14d26bf8
evidence program head buster-cxx+2112 da084f65890c79ed
evidence program head buster-cxx+2640 f478afeef500709f
evidence program head buster-cxx+3168 95126484acc3f178
evidence program head buster-cxx+3696 295568de43947884
evidence program head buster-cxx+528 04b5ed0946dcbb35
evidence end
