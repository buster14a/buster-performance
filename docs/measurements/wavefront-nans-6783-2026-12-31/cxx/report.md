`buster-cxx`, head `a55ed8053` over its base `852594069` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `c731255f650966ea`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds unless marked. Short runs bound the full ratio below 1.0075 and within 0.50 percentage points of the estimate. Controls and spreads use the observed rounds only.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| headers | 0.9996 (15 rounds) | 1.0015 (15 rounds) | 1.0045 (17 rounds) | 1.0016 (15 rounds) | 0.9966 (19 rounds) | 1.0008 (19 rounds) | 1.0046 (19 rounds) | 1.0012 (19 rounds) | **1.0013** | 1.0046 | 1.0005 | 0.53% |

Within the 1% gate: the slowest placement reads 1.0046.
evidence result speed buster-cxx headers within 1.0046

Compared: base `8525940699526326696df5d6b7d620a9ca5e2d2c` with the tree `ad07b1dd2593846c94f51604fbe8ab9c9b94e23b`, head `a55ed8053bc5a5961b445a7ad58060e18ef7bea2` with the tree `6f5848f3c43517b5691291076562b56bbacdbfef`. The manifest `c731255f650966ea` has the hashes of what was compared.
evidence base 8525940699526326696df5d6b7d620a9ca5e2d2c ad07b1dd2593846c94f51604fbe8ab9c9b94e23b
evidence head a55ed8053bc5a5961b445a7ad58060e18ef7bea2 6f5848f3c43517b5691291076562b56bbacdbfef
evidence program base buster-cxx+0 a6fd35b008828bc8
evidence program base buster-cxx+1056 3bdf35b4da4001c3
evidence program base buster-cxx+1584 a00757347f98ea12
evidence program base buster-cxx+2112 d6f81bada7c34d9a
evidence program base buster-cxx+2640 b9dd73bc791fd4e3
evidence program base buster-cxx+3168 cfd3b3e0caba293d
evidence program base buster-cxx+3696 dd69ade12b07ba78
evidence program base buster-cxx+528 c084c3152dd72c85
evidence program head buster-cxx+0 ee960949fc2bb599
evidence program head buster-cxx+1056 fb6afa40a7d0c213
evidence program head buster-cxx+1584 4d11c3b2b1a66d48
evidence program head buster-cxx+2112 d0da05f7b8bddccf
evidence program head buster-cxx+2640 8d6f19a5cb02a591
evidence program head buster-cxx+3168 339ab06d14fe28c2
evidence program head buster-cxx+3696 69a6b5f2eb1b1508
evidence program head buster-cxx+528 29ee896c858f53ad
evidence end
