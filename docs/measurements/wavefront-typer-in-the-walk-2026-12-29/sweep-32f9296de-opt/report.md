`buster-opt -O2`, head `32f9296de` over its base `fa15a94c5` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `06dc3624f0f879fe`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds unless marked. Short runs bound the full ratio below 1.0075 and within 0.50 percentage points of the estimate. Controls and spreads use the observed rounds only.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 0.9986 (21 rounds) | 1.0041 (17 rounds) | 1.0061 (19 rounds) | 0.9973 (13 rounds) | 1.0015 (15 rounds) | 0.9920 (15 rounds) | 0.9970 (15 rounds) | 1.0014 (15 rounds) | **0.9998** | 1.0061 | 0.9995 | 0.92% |
| shell | 0.9991 (15 rounds) | 1.0027 (17 rounds) | 1.0042 (17 rounds) | 0.9996 (15 rounds) | 0.9966 (17 rounds) | 0.9938 (19 rounds) | 0.9962 (17 rounds) | 1.0024 (15 rounds) | **0.9993** | 1.0042 | 1.0003 | 0.62% |
| lua33 | 0.9934 (17 rounds) | 1.0066 (21 rounds) | 0.9983 (15 rounds) | 0.9980 (15 rounds) | 0.9991 (15 rounds) | 0.9977 (15 rounds) | 0.9939 (15 rounds) | 1.0010 (15 rounds) | **0.9985** | 1.0066 | 1.0001 | 0.68% |
| musl1336 | 0.9972 (17 rounds) | 1.0011 (17 rounds) | 0.9974 (17 rounds) | 1.0014 (17 rounds) | 1.0043 (19 rounds) | 1.0024 (21 rounds) | 0.9974 (21 rounds) | 1.0067 (23 rounds) | **1.0010** | 1.0067 | 0.9998 | 0.98% |
| ctest220 | 0.9937 (21 rounds) | 1.0003 (19 rounds) | 0.9928 (19 rounds) | 0.9890 (19 rounds) | 1.0001 (21 rounds) | 0.9948 (19 rounds) | 0.9902 (21 rounds) | 0.9958 (19 rounds) | **0.9946** | 1.0003 | 1.0013 | 0.52% |
| raddbg | 0.9920 (17 rounds) | 0.9995 (19 rounds) | 1.0023 (17 rounds) | 1.0007 (15 rounds) | 1.0022 (15 rounds) | 0.9942 (17 rounds) | 1.0003 (17 rounds) | 0.9976 (15 rounds) | **0.9986** | 1.0023 | 0.9999 | 0.87% |
| radbin | 0.9916 (21 rounds) | 0.9934 (23 rounds) | 1.0091 | 0.9980 (15 rounds) | 1.0013 (17 rounds) | 0.9898 (15 rounds) | 0.9976 (17 rounds) | 0.9951 (21 rounds) | **0.9970** | 1.0091 | 1.0006 | 0.50% |
| lnk | 0.9920 (15 rounds) | 0.9964 (15 rounds) | 1.0042 (15 rounds) | 0.9939 (13 rounds) | 0.9970 (15 rounds) | 0.9901 (15 rounds) | 0.9960 (15 rounds) | 0.9958 (13 rounds) | **0.9957** | 1.0042 | 1.0004 | 0.51% |

Within the 1% gate: the slowest placement reads 1.0091.
evidence result speed buster-opt sqlite3 within 1.0061
evidence input sqlite3 14a3058d7a4e2831
evidence result speed buster-opt shell within 1.0042
evidence input shell 3c93cce10b411fd2
evidence result speed buster-opt lua33 within 1.0066
evidence input lua33 ae759aa057977678
evidence result speed buster-opt musl1336 within 1.0067
evidence input musl1336 704cedacf9b758d1
evidence result speed buster-opt ctest220 within 1.0003
evidence input ctest220 0b1828ccf6750458
evidence result speed buster-opt raddbg within 1.0023
evidence input raddbg d2f96b15e8485a8f
evidence result speed buster-opt radbin within 1.0091
evidence input radbin a214c91250be11b5
evidence result speed buster-opt lnk within 1.0042
evidence input lnk cbbd8ebb0ad9d42b

Compared: base `fa15a94c584caec4a264022eb4e98f70e0b50974` with the tree `13295e867517cdf7e48177bb3e1b9c35e50d1b14`, head `32f9296de66e72d605b7c8c6b9dec8e7632ce8dc` with the tree `99e07f15dfa00560370feee86e04397d2e45cf3b`. The manifest `06dc3624f0f879fe` has the hashes of what was compared.
evidence base fa15a94c584caec4a264022eb4e98f70e0b50974 13295e867517cdf7e48177bb3e1b9c35e50d1b14
evidence head 32f9296de66e72d605b7c8c6b9dec8e7632ce8dc 99e07f15dfa00560370feee86e04397d2e45cf3b
evidence program base buster-opt+0 9ed7d60aac21f712
evidence program base buster-opt+1056 048326e149a8d697
evidence program base buster-opt+1584 e02ee91e7da1fe4c
evidence program base buster-opt+2112 41ca4f4828cb7c0b
evidence program base buster-opt+2640 aa8e8ca434331880
evidence program base buster-opt+3168 4ce0ff32c1d3760e
evidence program base buster-opt+3696 39d434a61c59db53
evidence program base buster-opt+528 367854362d4862b8
evidence program head buster-opt+0 1481deb53bfb106e
evidence program head buster-opt+1056 c18aa4b06b08fdfc
evidence program head buster-opt+1584 8d1326e6bf3f73d4
evidence program head buster-opt+2112 2cdfac3e79fa5df7
evidence program head buster-opt+2640 0a9e6336b37398c1
evidence program head buster-opt+3168 7d570843dbae23cb
evidence program head buster-opt+3696 631935ccdb8148b4
evidence program head buster-opt+528 9045c724a9c78e4d
evidence end
