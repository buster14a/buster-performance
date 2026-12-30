`buster-cxx`, head `209b7e99a` over its base `5314f69e8` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `633bd059a836a6f3`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds unless marked. Short runs bound the full ratio below 1.0075 and within 0.50 percentage points of the estimate. Controls and spreads use the observed rounds only.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| headers | 1.0020 (17 rounds) | 0.9998 (17 rounds) | 0.9998 (17 rounds) | 1.0004 (19 rounds) | 0.9937 (17 rounds) | 0.9990 (17 rounds) | 1.0007 (17 rounds) | 0.9993 (17 rounds) | **0.9994** | 1.0020 | 1.0019 | 1.14% |

Within the 1% gate: the slowest placement reads 1.0020.
evidence result speed buster-cxx headers within 1.0020

Compared: base `5314f69e880d337dabe4587f6babb21209ba233b` with the tree `09534e187b9b82911f5ff715c6343cde2e5516bc`, head `209b7e99a56928c37c5bad96c700fcbf192b533a` with the tree `e4501efa8c33bc715979e5d4bb95ef7b6dafa4dd`. The manifest `633bd059a836a6f3` has the hashes of what was compared.
evidence base 5314f69e880d337dabe4587f6babb21209ba233b 09534e187b9b82911f5ff715c6343cde2e5516bc
evidence head 209b7e99a56928c37c5bad96c700fcbf192b533a e4501efa8c33bc715979e5d4bb95ef7b6dafa4dd
evidence program base buster-cxx+0 1f73ca1817a7687d
evidence program base buster-cxx+1056 f99b5695e5f97f32
evidence program base buster-cxx+1584 72f9ba8b97d38137
evidence program base buster-cxx+2112 43115a43c4cc94d1
evidence program base buster-cxx+2640 f3edcb5fac429cf7
evidence program base buster-cxx+3168 7ea6db331b5a9bfd
evidence program base buster-cxx+3696 e5cd4f45f11668f3
evidence program base buster-cxx+528 a93d2efe77e48d17
evidence program head buster-cxx+0 425c10d86cda25cb
evidence program head buster-cxx+1056 bae9bdebd2cc9436
evidence program head buster-cxx+1584 d13d541ee66875b1
evidence program head buster-cxx+2112 f3b876c7a2b4352e
evidence program head buster-cxx+2640 a13691127b663be9
evidence program head buster-cxx+3168 52145a55bf315e8f
evidence program head buster-cxx+3696 32963b39edb6a857
evidence program head buster-cxx+528 f8f149e20df645e7
evidence end
