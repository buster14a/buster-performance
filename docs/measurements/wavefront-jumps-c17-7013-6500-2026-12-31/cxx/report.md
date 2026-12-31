`buster-cxx`, head `6119989fc` over its base `852594069` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `c614f950d714a143`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds unless marked. Short runs bound the full ratio below 1.0075 and within 0.50 percentage points of the estimate. Controls and spreads use the observed rounds only.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| headers | 0.9977 (17 rounds) | 1.0052 (19 rounds) | 0.9986 (17 rounds) | 0.9988 (17 rounds) | 1.0002 (21 rounds) | 0.9993 (15 rounds) | 1.0012 (15 rounds) | 1.0015 (17 rounds) | **1.0003** | 1.0052 | 1.0016 | 2.44% |

Within the 1% gate: the slowest placement reads 1.0052.
evidence result speed buster-cxx headers within 1.0052

Compared: base `8525940699526326696df5d6b7d620a9ca5e2d2c` with the tree `ad07b1dd2593846c94f51604fbe8ab9c9b94e23b`, head `6119989fc454129e33d9782ee12c39d664826943` with the tree `fb78cf97c14e051d5ef49984bb1d7d131d5d1544`. The manifest `c614f950d714a143` has the hashes of what was compared.
evidence base 8525940699526326696df5d6b7d620a9ca5e2d2c ad07b1dd2593846c94f51604fbe8ab9c9b94e23b
evidence head 6119989fc454129e33d9782ee12c39d664826943 fb78cf97c14e051d5ef49984bb1d7d131d5d1544
evidence program base buster-cxx+0 a6fd35b008828bc8
evidence program base buster-cxx+1056 3bdf35b4da4001c3
evidence program base buster-cxx+1584 a00757347f98ea12
evidence program base buster-cxx+2112 d6f81bada7c34d9a
evidence program base buster-cxx+2640 b9dd73bc791fd4e3
evidence program base buster-cxx+3168 cfd3b3e0caba293d
evidence program base buster-cxx+3696 dd69ade12b07ba78
evidence program base buster-cxx+528 c084c3152dd72c85
evidence program head buster-cxx+0 3abe8dc3e42f5e7f
evidence program head buster-cxx+1056 dfe1f399957a070d
evidence program head buster-cxx+1584 521cf8669e3df4d3
evidence program head buster-cxx+2112 ee899918630621aa
evidence program head buster-cxx+2640 239339f58c6e2bff
evidence program head buster-cxx+3168 835c9902d61b330a
evidence program head buster-cxx+3696 a47b134c92aefe02
evidence program head buster-cxx+528 d8ad0d0ffd89df35
evidence end
