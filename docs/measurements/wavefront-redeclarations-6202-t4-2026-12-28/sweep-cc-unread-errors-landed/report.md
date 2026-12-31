`buster-cc`, head `80efe20b3` over its base `2f64f4989` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `27804faa105d8218`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds unless marked. Short runs bound the full ratio below 1.0075 and within 0.50 percentage points of the estimate. Controls and spreads use the observed rounds only.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 1.0017 (19 rounds) | 1.0024 (17 rounds) | 1.0010 (17 rounds) | 1.0032 (17 rounds) | 0.9989 (19 rounds) | 1.0006 (17 rounds) | 1.0034 (17 rounds) | 1.0031 (19 rounds) | **1.0018** | 1.0034 | 1.0006 | 0.73% |
| shell | 0.9996 (17 rounds) | 1.0014 (17 rounds) | 0.9998 (17 rounds) | 1.0078 | 1.0024 (17 rounds) | 0.9995 (19 rounds) | 1.0039 (19 rounds) | 1.0022 (15 rounds) | **1.0021** | 1.0078 | 1.0033 | 1.10% |
| lua33 | 1.0020 (19 rounds) | 0.9997 (15 rounds) | 1.0007 (17 rounds) | 1.0014 (17 rounds) | 0.9978 (15 rounds) | 1.0061 (21 rounds) | 0.9987 (15 rounds) | 1.0030 (17 rounds) | **1.0012** | 1.0061 | 1.0013 | 0.70% |
| musl1336 | 1.0017 (21 rounds) | 0.9999 (17 rounds) | 0.9938 (17 rounds) | 1.0028 (15 rounds) | 1.0015 (17 rounds) | 1.0024 (19 rounds) | 0.9936 (15 rounds) | 1.0020 (15 rounds) | **0.9997** | 1.0028 | 0.9991 | 1.12% |
| ctest220 | 1.0010 (19 rounds) | 1.0004 (17 rounds) | 0.9960 (17 rounds) | 1.0016 (19 rounds) | 0.9967 (17 rounds) | 1.0008 (17 rounds) | 1.0005 (19 rounds) | 1.0040 (19 rounds) | **1.0001** | 1.0040 | 1.0104 | 1.58% |

Within the 1% gate: the slowest placement reads 1.0078.
evidence result speed buster-cc sqlite3 within 1.0034
evidence input sqlite3 14a3058d7a4e2831
evidence result speed buster-cc shell within 1.0078
evidence input shell 3c93cce10b411fd2
evidence result speed buster-cc lua33 within 1.0061
evidence input lua33 ae759aa057977678
evidence result speed buster-cc musl1336 within 1.0028
evidence input musl1336 704cedacf9b758d1
evidence result speed buster-cc ctest220 within 1.0040
evidence input ctest220 0b1828ccf6750458

Compared: base `2f64f4989f459c0ad5056136a8a6cc25f9378e6d` with the tree `3e720cee2fc12180216162c337403dfdd0cd0d34`, head `80efe20b3aab917333f03b6f495e8d8fa99ead6d` with the tree `756108f95664ba2ec0a35f7e56518b1708e18a9a`. The manifest `27804faa105d8218` has the hashes of what was compared.
evidence base 2f64f4989f459c0ad5056136a8a6cc25f9378e6d 3e720cee2fc12180216162c337403dfdd0cd0d34
evidence head 80efe20b3aab917333f03b6f495e8d8fa99ead6d 756108f95664ba2ec0a35f7e56518b1708e18a9a
evidence program base buster-cc+0 9c83f5d139d721df
evidence program base buster-cc+1056 a8676ea49a6bcc94
evidence program base buster-cc+1584 a66b5cf61a42010a
evidence program base buster-cc+2112 5beee64cebd3d5ac
evidence program base buster-cc+2640 792f00c961ce2edf
evidence program base buster-cc+3168 eff3272398a391a3
evidence program base buster-cc+3696 3fcae826b8e2acb4
evidence program base buster-cc+528 c3b61759e7e8ef37
evidence program head buster-cc+0 b22ba5717d2718db
evidence program head buster-cc+1056 2c3aa1a1f30daf95
evidence program head buster-cc+1584 742de6c82361eec9
evidence program head buster-cc+2112 450e688b1d18fbc1
evidence program head buster-cc+2640 61693a2c7d50f933
evidence program head buster-cc+3168 fefa6a1c59aeb555
evidence program head buster-cc+3696 9fb32e901b0f3067
evidence program head buster-cc+528 75571a41287dd71f
evidence end
