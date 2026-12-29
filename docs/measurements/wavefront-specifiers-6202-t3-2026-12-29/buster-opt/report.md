`buster-opt -O2`, head `7635474fc` over its base `dcd5860e2` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `e08015ac8091c59d`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds unless marked. Short runs bound the full ratio below 1.0075 and within 0.50 percentage points of the estimate. Controls and spreads use the observed rounds only.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 0.9961 (15 rounds) | 0.9888 (15 rounds) | 1.0056 (19 rounds) | 0.9989 (15 rounds) | 0.9970 (23 rounds) | 0.9948 (17 rounds) | 0.9975 (17 rounds) | 0.9979 (15 rounds) | **0.9971** | 1.0056 | 0.9991 | 1.08% |
| shell | 0.9968 (15 rounds) | 0.9952 (15 rounds) | 1.0061 (21 rounds) | 1.0005 (15 rounds) | 0.9992 (21 rounds) | 0.9953 (19 rounds) | 0.9988 (19 rounds) | 0.9971 (23 rounds) | **0.9986** | 1.0061 | 1.0001 | 1.20% |
| lua33 | 0.9961 (15 rounds) | 0.9986 (15 rounds) | 0.9990 (15 rounds) | 1.0014 (13 rounds) | 0.9989 (17 rounds) | 0.9940 (17 rounds) | 0.9975 (17 rounds) | 0.9996 (15 rounds) | **0.9981** | 1.0014 | 0.9996 | 0.93% |
| musl1336 | 1.0079 | 1.0064 (23 rounds) | 1.0035 (19 rounds) | 1.0090 (first 1.0148) | 1.0071 | 1.0008 (19 rounds) | 0.9940 (17 rounds) | 1.0043 (17 rounds) | **1.0041** | 1.0090 | 0.9987 | 1.33% |
| ctest220 | 1.0071 (23 rounds) | 1.0062 (23 rounds) | 1.0031 (19 rounds) | 1.0071 | 1.0066 | 1.0026 (21 rounds) | 1.0015 (21 rounds) | 1.0030 (19 rounds) | **1.0047** | 1.0071 | 1.0022 | 1.17% |

Timed again with twice the copies:

| cell | ratio | main again | main copies' spread |
| --- | --- | --- | --- |
| musl1336 at p1584 | 1.0090 | 1.0071 | 1.03% |

Within the 1% gate: the slowest placement reads 1.0090.
evidence result speed buster-opt sqlite3 within 1.0056
evidence input sqlite3 14a3058d7a4e2831
evidence result speed buster-opt shell within 1.0061
evidence input shell 3c93cce10b411fd2
evidence result speed buster-opt lua33 within 1.0014
evidence input lua33 ae759aa057977678
evidence result speed buster-opt musl1336 within 1.0090
evidence input musl1336 704cedacf9b758d1
evidence result speed buster-opt ctest220 within 1.0071
evidence input ctest220 0b1828ccf6750458

Compared: base `dcd5860e20eb70346ad65de344049c9fd8840783` with the tree `af2bcfd83db31af537fea55f408b4f4a0f4ed2aa`, head `7635474fcfa7a0e57b77f2631282680fef580cdf` with the tree `b92bcbe17a5b9e547fcac374999e1c649d9c8109`. The manifest `e08015ac8091c59d` has the hashes of what was compared.
evidence base dcd5860e20eb70346ad65de344049c9fd8840783 af2bcfd83db31af537fea55f408b4f4a0f4ed2aa
evidence head 7635474fcfa7a0e57b77f2631282680fef580cdf b92bcbe17a5b9e547fcac374999e1c649d9c8109
evidence program base buster-opt+0 51948e72bb4a5a71
evidence program base buster-opt+1056 ee2ab26556602a7e
evidence program base buster-opt+1584 a6172e5072c3afe6
evidence program base buster-opt+2112 a00ec9e22d95f7d6
evidence program base buster-opt+2640 1eaa967a5f28d3f5
evidence program base buster-opt+3168 290c6a562cc49b6d
evidence program base buster-opt+3696 7a51f2fb6b3e58f1
evidence program base buster-opt+528 e0597e38ebeab084
evidence program head buster-opt+0 340fbbc40b18629d
evidence program head buster-opt+1056 37449870dc3186da
evidence program head buster-opt+1584 45d72425214098df
evidence program head buster-opt+2112 81c8386614ea47af
evidence program head buster-opt+2640 3561bdc45643569d
evidence program head buster-opt+3168 481cbab1a3e30586
evidence program head buster-opt+3696 0b48827d55b179c5
evidence program head buster-opt+528 5a6e22bbbe19c9c7
evidence end
