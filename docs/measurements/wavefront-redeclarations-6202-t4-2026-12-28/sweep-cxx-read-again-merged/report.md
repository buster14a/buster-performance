`buster-cxx`, head `050e9117b` over its base `98cde024a` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `d103d09f6784e318`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds unless marked. Short runs bound the full ratio below 1.0075 and within 0.50 percentage points of the estimate. Controls and spreads use the observed rounds only.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| headers | 1.0047 (21 rounds) | 0.9936 (19 rounds) | 1.0063 (23 rounds) | 0.9984 (21 rounds) | 0.9974 (19 rounds) | 0.9944 (21 rounds) | 1.0064 (first 1.0101) | 1.0003 (21 rounds) | **1.0002** | 1.0064 | 1.0005 | 1.60% |

Timed again with twice the copies:

| cell | ratio | main again | main copies' spread |
| --- | --- | --- | --- |
| headers at p3168 | 1.0064 | 0.9981 | 1.04% |

Within the 1% gate: the slowest placement reads 1.0064.
evidence result speed buster-cxx headers within 1.0064

Compared: base `98cde024a89ee319d89537cbf228a6869e1f7ff1` with the tree `91ce32e4ec7dbb668f881a8994aaf85789560884`, head `050e9117b9cfe11fd044aa13e3459f9e8c08a0a6` with the tree `030c3f735af42de8855f889c37c5599ec794623b`. The manifest `d103d09f6784e318` has the hashes of what was compared.
evidence base 98cde024a89ee319d89537cbf228a6869e1f7ff1 91ce32e4ec7dbb668f881a8994aaf85789560884
evidence head 050e9117b9cfe11fd044aa13e3459f9e8c08a0a6 030c3f735af42de8855f889c37c5599ec794623b
evidence program base buster-cxx+0 7b78b502f48c4a1f
evidence program base buster-cxx+1056 3f684b77796c8615
evidence program base buster-cxx+1584 84c5e862bf275910
evidence program base buster-cxx+2112 e9d016d5c3661cdf
evidence program base buster-cxx+2640 d925680f670cdc52
evidence program base buster-cxx+3168 058dd8dcc3d85db2
evidence program base buster-cxx+3696 862c2abcacbbea70
evidence program base buster-cxx+528 95f0e36b3ed33ef1
evidence program head buster-cxx+0 7133a35b68cc243d
evidence program head buster-cxx+1056 bf1020499c8be0bf
evidence program head buster-cxx+1584 31cb91595053ee2e
evidence program head buster-cxx+2112 92c0541432cf739f
evidence program head buster-cxx+2640 3ae0c44b13a8ba92
evidence program head buster-cxx+3168 f0c20fa94436def2
evidence program head buster-cxx+3696 cbe53717c1ef1fd1
evidence program head buster-cxx+528 b2c4ae3fd66a1854
evidence end
