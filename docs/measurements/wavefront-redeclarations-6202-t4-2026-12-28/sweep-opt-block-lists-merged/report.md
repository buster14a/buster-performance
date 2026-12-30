`buster-opt -O2`, head `8f122a66a` over its base `f821eb1cf` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `6cda25c535916138`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds unless marked. Short runs bound the full ratio below 1.0075 and within 0.50 percentage points of the estimate. Controls and spreads use the observed rounds only.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 1.0026 (15 rounds) | 0.9973 (15 rounds) | 0.9911 (15 rounds) | 1.0002 (15 rounds) | 1.0041 (15 rounds) | 0.9918 (15 rounds) | 0.9970 (15 rounds) | 0.9992 (15 rounds) | **0.9979** | 1.0041 | 0.9992 | 0.71% |
| shell | 1.0035 (17 rounds) | 1.0010 (15 rounds) | 1.0003 (15 rounds) | 1.0017 (15 rounds) | 1.0014 (15 rounds) | 0.9940 (15 rounds) | 0.9965 (15 rounds) | 0.9997 (15 rounds) | **0.9998** | 1.0035 | 0.9992 | 0.85% |

Within the 1% gate: the slowest placement reads 1.0041.
evidence result speed buster-opt sqlite3 within 1.0041
evidence input sqlite3 14a3058d7a4e2831
evidence result speed buster-opt shell within 1.0035
evidence input shell 3c93cce10b411fd2

Compared: base `f821eb1cf0af300901154e65caa027c94d44115e` with the tree `66cc2a03c3208e362548d6161ecf3067ca230330`, head `8f122a66aa8d414c40c43532d1baf67baa10a693` with the tree `a7e07d11f0b31aed7aad5bf38be97712ed6db052`. The manifest `6cda25c535916138` has the hashes of what was compared.
evidence base f821eb1cf0af300901154e65caa027c94d44115e 66cc2a03c3208e362548d6161ecf3067ca230330
evidence head 8f122a66aa8d414c40c43532d1baf67baa10a693 a7e07d11f0b31aed7aad5bf38be97712ed6db052
evidence program base buster-opt+0 e74c5c149d2e62fc
evidence program base buster-opt+1056 f74b872ee86f0413
evidence program base buster-opt+1584 bab06cad073f94c2
evidence program base buster-opt+2112 9cc5c08884d2f5a7
evidence program base buster-opt+2640 6ee8b7f6a1dad07f
evidence program base buster-opt+3168 c1a179a8b638e109
evidence program base buster-opt+3696 e56ef994567381e0
evidence program base buster-opt+528 cbd6ee4b454e6400
evidence program head buster-opt+0 8fa9d32f8a23cca3
evidence program head buster-opt+1056 04626b8ef4c2edf2
evidence program head buster-opt+1584 89fe9f513177c74b
evidence program head buster-opt+2112 21237520d777b4f1
evidence program head buster-opt+2640 a0fc1022349b9c09
evidence program head buster-opt+3168 29ada42112b8b61a
evidence program head buster-opt+3696 001e67cebfbef8cb
evidence program head buster-opt+528 4cb415ec92076284
evidence end
