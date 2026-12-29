`buster-cc`, head `26917b5f8` over its base `380f326ce` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `b37b014c3797330b`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds unless marked. Short runs bound the full ratio below 1.0075 and within 0.50 percentage points of the estimate. Controls and spreads use the observed rounds only.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 0.9860 (15 rounds) | 0.9858 (15 rounds) | 0.9826 (17 rounds) | 0.9849 (15 rounds) | 0.9856 (15 rounds) | 0.9849 (15 rounds) | 0.9851 (15 rounds) | 0.9970 (15 rounds) | **0.9865** | 0.9970 | 0.9994 | 1.80% |
| shell | 0.9700 (17 rounds) | 0.9728 (17 rounds) | 0.9719 (17 rounds) | 0.9742 (17 rounds) | 0.9736 (17 rounds) | 0.9701 (17 rounds) | 0.9693 (15 rounds) | 0.9708 (17 rounds) | **0.9716** | 0.9742 | 1.0017 | 0.65% |
| lua33 | 0.8609 (15 rounds) | 0.8571 (15 rounds) | 0.8602 (15 rounds) | 0.8582 (15 rounds) | 0.8639 (15 rounds) | 0.8611 (15 rounds) | 0.8592 (15 rounds) | 0.8545 (15 rounds) | **0.8594** | 0.8639 | 1.0009 | 0.54% |
| musl1336 | 0.7257 (15 rounds) | 0.7250 (15 rounds) | 0.7241 (15 rounds) | 0.7249 (17 rounds) | 0.7224 (15 rounds) | 0.7265 (15 rounds) | 0.7238 (15 rounds) | 0.7241 (15 rounds) | **0.7245** | 0.7265 | 0.9976 | 0.83% |
| ctest220 | 0.9847 (23 rounds) | 0.9868 (23 rounds) | 0.9932 (19 rounds) | 0.9897 (23 rounds) | 0.9974 (23 rounds) | 0.9944 (19 rounds) | 0.9986 (19 rounds) | 0.9915 (19 rounds) | **0.9920** | 0.9986 | 1.0075 | 1.72% |
| raddbg | 0.9820 (15 rounds) | 0.9843 (15 rounds) | 0.9806 (15 rounds) | 0.9838 (17 rounds) | 0.9846 (15 rounds) | 0.9820 (15 rounds) | 0.9793 (17 rounds) | 0.9824 (15 rounds) | **0.9824** | 0.9846 | 1.0002 | 0.81% |
| radbin | 0.9918 (17 rounds) | 0.9924 (17 rounds) | 0.9938 (15 rounds) | 0.9881 (17 rounds) | 0.9903 (15 rounds) | 0.9879 (17 rounds) | 0.9883 (21 rounds) | 0.9929 (17 rounds) | **0.9907** | 0.9938 | 1.0007 | 0.59% |
| lnk | 0.9889 (21 rounds) | 0.9901 (15 rounds) | 0.9897 (15 rounds) | 0.9884 (17 rounds) | 0.9885 (17 rounds) | 0.9884 (17 rounds) | 0.9887 (23 rounds) | 0.9899 (17 rounds) | **0.9891** | 0.9901 | 1.0012 | 0.66% |

Within the 1% gate: the slowest placement reads 0.9986.
evidence result speed buster-cc sqlite3 within 0.9970
evidence input sqlite3 14a3058d7a4e2831
evidence result speed buster-cc shell within 0.9742
evidence input shell 3c93cce10b411fd2
evidence result speed buster-cc lua33 within 0.8639
evidence input lua33 ae759aa057977678
evidence result speed buster-cc musl1336 within 0.7265
evidence input musl1336 704cedacf9b758d1
evidence result speed buster-cc ctest220 within 0.9986
evidence input ctest220 0b1828ccf6750458
evidence result speed buster-cc raddbg within 0.9846
evidence input raddbg d2f96b15e8485a8f
evidence result speed buster-cc radbin within 0.9938
evidence input radbin a214c91250be11b5
evidence result speed buster-cc lnk within 0.9901
evidence input lnk cbbd8ebb0ad9d42b

Compared: base `380f326ce88d7ff4b50f8bd26d39c307cf87c79f` with the tree `43000b465faff1c145a7ab4595c9525e234cea23`, head `26917b5f8d1691296de927f8d7976c94417bcb29` with the tree `47807d90ac23a89bdbf43def9a5d85a1462250a6`. The manifest `b37b014c3797330b` has the hashes of what was compared.
evidence base 380f326ce88d7ff4b50f8bd26d39c307cf87c79f 43000b465faff1c145a7ab4595c9525e234cea23
evidence head 26917b5f8d1691296de927f8d7976c94417bcb29 47807d90ac23a89bdbf43def9a5d85a1462250a6
evidence program base buster-cc+0 ddc58e1f50cb7bb1
evidence program base buster-cc+1056 7b9e4a32a3dbeed0
evidence program base buster-cc+1584 5bd36006614fb470
evidence program base buster-cc+2112 886777c31ad83b8a
evidence program base buster-cc+2640 e06d1180053e8806
evidence program base buster-cc+3168 4138363dc00b3493
evidence program base buster-cc+3696 a7bc5cac732d2cfd
evidence program base buster-cc+528 da58f71bb9ee60af
evidence program head buster-cc+0 be2ca646b3f1a144
evidence program head buster-cc+1056 7af3bdec07c7208e
evidence program head buster-cc+1584 b17c7d4725b744c7
evidence program head buster-cc+2112 123a8e173f9914e9
evidence program head buster-cc+2640 c984155d089582cd
evidence program head buster-cc+3168 b66f694b159e1fd8
evidence program head buster-cc+3696 494036effbb0da16
evidence program head buster-cc+528 5a321597d0ac00ee
evidence end
