`buster-cc`, head `32f9296de` over its base `fa15a94c5` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `dcb82a04d51d75d5`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds unless marked. Short runs bound the full ratio below 1.0075 and within 0.50 percentage points of the estimate. Controls and spreads use the observed rounds only.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 1.0006 (19 rounds) | 0.9988 (21 rounds) | 0.9992 (23 rounds) | 0.9998 (19 rounds) | 0.9992 (17 rounds) | 0.9996 (17 rounds) | 1.0048 (21 rounds) | 1.0019 (19 rounds) | **1.0005** | 1.0048 | 0.9990 | 0.89% |
| shell | 1.0000 (17 rounds) | 1.0017 (17 rounds) | 1.0013 (19 rounds) | 0.9991 (17 rounds) | 1.0014 (17 rounds) | 0.9986 (17 rounds) | 1.0005 (17 rounds) | 1.0040 (17 rounds) | **1.0008** | 1.0040 | 1.0031 | 0.92% |
| lua33 | 0.9993 (15 rounds) | 0.9987 (15 rounds) | 0.9993 (15 rounds) | 0.9951 (17 rounds) | 1.0004 (15 rounds) | 0.9980 (17 rounds) | 0.9938 (17 rounds) | 0.9985 (17 rounds) | **0.9979** | 1.0004 | 1.0006 | 0.82% |
| musl1336 | 1.0045 (19 rounds) | 0.9984 (19 rounds) | 0.9987 (15 rounds) | 0.9995 (15 rounds) | 1.0027 (15 rounds) | 0.9973 (15 rounds) | 0.9980 (23 rounds) | 1.0009 (17 rounds) | **1.0000** | 1.0045 | 0.9991 | 0.77% |
| ctest220 | 0.9868 (19 rounds) | 0.9874 (17 rounds) | 0.9837 (19 rounds) | 0.9796 (17 rounds) | 0.9839 (17 rounds) | 0.9810 (19 rounds) | 0.9832 (19 rounds) | 0.9836 (19 rounds) | **0.9837** | 0.9874 | 1.0046 | 0.98% |
| raddbg | 0.9938 (15 rounds) | 0.9951 (21 rounds) | 0.9934 (15 rounds) | 0.9952 (15 rounds) | 0.9992 (15 rounds) | 0.9959 (15 rounds) | 0.9970 (15 rounds) | 0.9977 (15 rounds) | **0.9959** | 0.9992 | 0.9996 | 0.86% |
| radbin | 0.9951 (21 rounds) | 0.9961 (17 rounds) | 0.9974 (17 rounds) | 0.9959 (17 rounds) | 0.9946 (15 rounds) | 0.9929 (19 rounds) | 0.9973 (17 rounds) | 0.9962 (17 rounds) | **0.9957** | 0.9974 | 0.9997 | 0.51% |
| lnk | 0.9933 (17 rounds) | 0.9916 (17 rounds) | 0.9930 (19 rounds) | 0.9946 (15 rounds) | 0.9945 (15 rounds) | 0.9884 (15 rounds) | 0.9940 (15 rounds) | 0.9972 (15 rounds) | **0.9933** | 0.9972 | 1.0001 | 0.51% |

Within the 1% gate: the slowest placement reads 1.0048.
evidence result speed buster-cc sqlite3 within 1.0048
evidence input sqlite3 14a3058d7a4e2831
evidence result speed buster-cc shell within 1.0040
evidence input shell 3c93cce10b411fd2
evidence result speed buster-cc lua33 within 1.0004
evidence input lua33 ae759aa057977678
evidence result speed buster-cc musl1336 within 1.0045
evidence input musl1336 704cedacf9b758d1
evidence result speed buster-cc ctest220 within 0.9874
evidence input ctest220 0b1828ccf6750458
evidence result speed buster-cc raddbg within 0.9992
evidence input raddbg d2f96b15e8485a8f
evidence result speed buster-cc radbin within 0.9974
evidence input radbin a214c91250be11b5
evidence result speed buster-cc lnk within 0.9972
evidence input lnk cbbd8ebb0ad9d42b

Compared: base `fa15a94c584caec4a264022eb4e98f70e0b50974` with the tree `13295e867517cdf7e48177bb3e1b9c35e50d1b14`, head `32f9296de66e72d605b7c8c6b9dec8e7632ce8dc` with the tree `99e07f15dfa00560370feee86e04397d2e45cf3b`. The manifest `dcb82a04d51d75d5` has the hashes of what was compared.
evidence base fa15a94c584caec4a264022eb4e98f70e0b50974 13295e867517cdf7e48177bb3e1b9c35e50d1b14
evidence head 32f9296de66e72d605b7c8c6b9dec8e7632ce8dc 99e07f15dfa00560370feee86e04397d2e45cf3b
evidence program base buster-cc+0 9df8b0f65d554dc0
evidence program base buster-cc+1056 880bbe89a9317c92
evidence program base buster-cc+1584 74819164266cc49c
evidence program base buster-cc+2112 d7e1e4eefaef35b7
evidence program base buster-cc+2640 389ea8c55cb5f86e
evidence program base buster-cc+3168 c97952eb3e11af8f
evidence program base buster-cc+3696 547fc624a9e74b08
evidence program base buster-cc+528 b24fa44106835742
evidence program head buster-cc+0 60f34e90320f84e6
evidence program head buster-cc+1056 907839f101d388c6
evidence program head buster-cc+1584 fe18d5513087099b
evidence program head buster-cc+2112 9f74345cefe5e7de
evidence program head buster-cc+2640 2f25bc34c396c512
evidence program head buster-cc+3168 bdc80aa96da62385
evidence program head buster-cc+3696 b35f67c19ddcddae
evidence program head buster-cc+528 f590edd8090f7c18
evidence end
