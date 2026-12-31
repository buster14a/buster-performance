`buster-cxx`, head `6dd584a07` over its base `80efe20b3` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `3d36739bcc875e2f`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds unless marked. Short runs bound the full ratio below 1.0075 and within 0.50 percentage points of the estimate. Controls and spreads use the observed rounds only.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| headers | 0.9987 (17 rounds) | 0.9977 (17 rounds) | 1.0009 (17 rounds) | 0.9995 (17 rounds) | 1.0003 (17 rounds) | 1.0021 (17 rounds) | 1.0030 (17 rounds) | 1.0012 (17 rounds) | **1.0004** | 1.0030 | 1.0007 | 0.54% |

Within the 1% gate: the slowest placement reads 1.0030.
evidence result speed buster-cxx headers within 1.0030

Compared: base `80efe20b3aab917333f03b6f495e8d8fa99ead6d` with the tree `756108f95664ba2ec0a35f7e56518b1708e18a9a`, head `6dd584a07328c6736b5c893ef412c331713b8564` with the tree `62a4153d79650ea7b9721f19dc77ef219b692123`. The manifest `3d36739bcc875e2f` has the hashes of what was compared.
evidence base 80efe20b3aab917333f03b6f495e8d8fa99ead6d 756108f95664ba2ec0a35f7e56518b1708e18a9a
evidence head 6dd584a07328c6736b5c893ef412c331713b8564 62a4153d79650ea7b9721f19dc77ef219b692123
evidence program base buster-cxx+0 0d776a22cfba66f6
evidence program base buster-cxx+1056 206e452099d2ecc0
evidence program base buster-cxx+1584 63ee4f2f74bc3367
evidence program base buster-cxx+2112 d49dd4166fd0f863
evidence program base buster-cxx+2640 aeccda7b58f34afa
evidence program base buster-cxx+3168 90ab49c8e50b1ace
evidence program base buster-cxx+3696 ea8044f87e35e464
evidence program base buster-cxx+528 61c5967b98157e9f
evidence program head buster-cxx+0 0d776a22cfba66f6
evidence program head buster-cxx+1056 206e452099d2ecc0
evidence program head buster-cxx+1584 63ee4f2f74bc3367
evidence program head buster-cxx+2112 d49dd4166fd0f863
evidence program head buster-cxx+2640 aeccda7b58f34afa
evidence program head buster-cxx+3168 90ab49c8e50b1ace
evidence program head buster-cxx+3696 ea8044f87e35e464
evidence program head buster-cxx+528 61c5967b98157e9f
evidence end
