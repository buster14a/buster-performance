`buster-cxx`, head `a975291aa` over its base `c7289836d` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `4be743f196cbeff7`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds unless marked. Short runs bound the full ratio below 1.0075 and within 0.50 percentage points of the estimate. Controls and spreads use the observed rounds only.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| headers | 0.9968 (19 rounds) | 1.0008 (19 rounds) | 0.9980 (first 1.0129) | 1.0006 (17 rounds) | 0.9977 (17 rounds) | 1.0005 (19 rounds) | 1.0016 (17 rounds) | 0.9997 (17 rounds) | **0.9995** | 1.0016 | 1.0004 | 1.41% |

Timed again with twice the copies:

| cell | ratio | main again | main copies' spread |
| --- | --- | --- | --- |
| headers at p1056 | 0.9980 | 0.9966 | 1.46% |

Within the 1% gate: the slowest placement reads 1.0016.
evidence result speed buster-cxx headers within 1.0016

Compared: base `c7289836d48750e1e4cf15cc974d41a0ed3988ac` with the tree `d3284aebd7cee70745b35614482f2fdf86a88138`, head `a975291aa148234577fe2793a3c6efcc61d3974a` with the tree `23a67060f7799929ef346d8e8e5fa173f9083ec3`. The manifest `4be743f196cbeff7` has the hashes of what was compared.
evidence base c7289836d48750e1e4cf15cc974d41a0ed3988ac d3284aebd7cee70745b35614482f2fdf86a88138
evidence head a975291aa148234577fe2793a3c6efcc61d3974a 23a67060f7799929ef346d8e8e5fa173f9083ec3
evidence program base buster-cxx+0 f051fd604681c664
evidence program base buster-cxx+1056 13306f7d3fdba8d2
evidence program base buster-cxx+1584 84f87a91cc513fa4
evidence program base buster-cxx+2112 2aed28abbe8b4c1f
evidence program base buster-cxx+2640 af4de1cba85e777e
evidence program base buster-cxx+3168 4999891a61fb46f7
evidence program base buster-cxx+3696 561dc1ff1a7aaeaf
evidence program base buster-cxx+528 2ca974d4aa345682
evidence program head buster-cxx+0 f051fd604681c664
evidence program head buster-cxx+1056 13306f7d3fdba8d2
evidence program head buster-cxx+1584 84f87a91cc513fa4
evidence program head buster-cxx+2112 2aed28abbe8b4c1f
evidence program head buster-cxx+2640 af4de1cba85e777e
evidence program head buster-cxx+3168 4999891a61fb46f7
evidence program head buster-cxx+3696 561dc1ff1a7aaeaf
evidence program head buster-cxx+528 2ca974d4aa345682
evidence end
