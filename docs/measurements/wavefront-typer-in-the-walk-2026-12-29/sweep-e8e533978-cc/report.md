`buster-cc`, head `e8e533978` over its base `7bb719935` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `02a17506f425e0a8`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds unless marked. Short runs bound the full ratio below 1.0075 and within 0.50 percentage points of the estimate. Controls and spreads use the observed rounds only.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 0.9954 (19 rounds) | 0.9952 (21 rounds) | 1.0031 (21 rounds) | 0.9977 (19 rounds) | 1.0002 (19 rounds) | 0.9976 (19 rounds) | 0.9991 (19 rounds) | 1.0051 (21 rounds) | **0.9992** | 1.0051 | 1.0011 | 1.24% |
| shell | 1.0000 (17 rounds) | 1.0011 (17 rounds) | 0.9990 (19 rounds) | 0.9974 (17 rounds) | 1.0043 (19 rounds) | 1.0039 (19 rounds) | 1.0024 (17 rounds) | 0.9972 (17 rounds) | **1.0007** | 1.0043 | 1.0023 | 0.65% |
| lua33 | 1.0000 (17 rounds) | 1.0028 (17 rounds) | 0.9989 (19 rounds) | 0.9916 (17 rounds) | 0.9955 (17 rounds) | 1.0088 | 1.0008 (15 rounds) | 1.0040 (17 rounds) | **1.0003** | 1.0088 | 1.0009 | 1.44% |
| musl1336 | 1.0046 (17 rounds) | 1.0065 | 1.0000 (19 rounds) | 0.9954 (17 rounds) | 1.0002 (15 rounds) | 1.0066 (21 rounds) | 1.0003 (15 rounds) | 1.0041 (17 rounds) | **1.0022** | 1.0066 | 1.0006 | 1.01% |
| ctest220 | 0.9876 (17 rounds) | 0.9852 (17 rounds) | 0.9827 (17 rounds) | 0.9830 (19 rounds) | 0.9845 (19 rounds) | 0.9879 (19 rounds) | 0.9867 (17 rounds) | 0.9830 (17 rounds) | **0.9851** | 0.9879 | 1.0059 | 1.14% |
| raddbg | 1.0017 (15 rounds) | 1.0008 (15 rounds) | 0.9981 (15 rounds) | 1.0000 (17 rounds) | 0.9964 (15 rounds) | 1.0071 | 0.9989 (15 rounds) | 1.0047 (15 rounds) | **1.0009** | 1.0071 | 1.0007 | 0.32% |
| radbin | 1.0005 (15 rounds) | 1.0012 (17 rounds) | 0.9940 (17 rounds) | 0.9952 (19 rounds) | 0.9941 (15 rounds) | 1.0009 (17 rounds) | 0.9971 (15 rounds) | 0.9986 (17 rounds) | **0.9977** | 1.0012 | 1.0002 | 0.65% |
| lnk | 0.9939 (19 rounds) | 0.9940 (19 rounds) | 0.9885 (19 rounds) | 0.9925 (19 rounds) | 0.9909 (15 rounds) | 1.0023 (19 rounds) | 0.9890 (17 rounds) | 0.9936 (15 rounds) | **0.9931** | 1.0023 | 0.9993 | 1.43% |

Within the 1% gate: the slowest placement reads 1.0088.
evidence result speed buster-cc sqlite3 within 1.0051
evidence input sqlite3 14a3058d7a4e2831
evidence result speed buster-cc shell within 1.0043
evidence input shell 3c93cce10b411fd2
evidence result speed buster-cc lua33 within 1.0088
evidence input lua33 ae759aa057977678
evidence result speed buster-cc musl1336 within 1.0066
evidence input musl1336 704cedacf9b758d1
evidence result speed buster-cc ctest220 within 0.9879
evidence input ctest220 0b1828ccf6750458
evidence result speed buster-cc raddbg within 1.0071
evidence input raddbg d2f96b15e8485a8f
evidence result speed buster-cc radbin within 1.0012
evidence input radbin a214c91250be11b5
evidence result speed buster-cc lnk within 1.0023
evidence input lnk cbbd8ebb0ad9d42b

Compared: base `7bb7199358502bc655999dbf0d04bf0cb28eee98` with the tree `3b3fb6500160f9501fb3c15bb7285d16be287305`, head `e8e53397877397220ec60dcb6da41d234dadeab7` with the tree `8934e3a1e773231624dd7cff2ad62c1b4c18bff5`. The manifest `02a17506f425e0a8` has the hashes of what was compared.
evidence base 7bb7199358502bc655999dbf0d04bf0cb28eee98 3b3fb6500160f9501fb3c15bb7285d16be287305
evidence head e8e53397877397220ec60dcb6da41d234dadeab7 8934e3a1e773231624dd7cff2ad62c1b4c18bff5
evidence program base buster-cc+0 22323ec807b5b82e
evidence program base buster-cc+1056 2fecee15ad601df2
evidence program base buster-cc+1584 2321808b2d11a490
evidence program base buster-cc+2112 8a61da75d165dd4b
evidence program base buster-cc+2640 01d63773a5158e7b
evidence program base buster-cc+3168 2f6c2a3a5e0c0ebd
evidence program base buster-cc+3696 e885551e2844d16c
evidence program base buster-cc+528 404eb80e8937cd31
evidence program head buster-cc+0 927d32099d1da470
evidence program head buster-cc+1056 7b9319eb9a0815b5
evidence program head buster-cc+1584 3e72e24dace54eac
evidence program head buster-cc+2112 b8b24a795289e17a
evidence program head buster-cc+2640 785aa2dcbc0660e9
evidence program head buster-cc+3168 c3ecb82097be3cf8
evidence program head buster-cc+3696 3ca94e5607edaeba
evidence program head buster-cc+528 e262ec1e10959f6e
evidence end
