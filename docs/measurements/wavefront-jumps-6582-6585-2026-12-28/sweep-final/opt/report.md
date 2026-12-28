`buster-opt -O2`, head `214e4f725` over its base `0800396d6` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `f22143f8aafc6fbd`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds unless marked. Short runs bound the full ratio below 1.0075 and within 0.50 percentage points of the estimate. Controls and spreads use the observed rounds only.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 0.9949 (19 rounds) | 0.9947 (13 rounds) | 1.0014 (21 rounds) | 0.9969 (15 rounds) | 1.0033 (17 rounds) | 0.9981 (15 rounds) | 0.9947 (15 rounds) | 0.9926 (17 rounds) | **0.9971** | 1.0033 | 0.9997 | 0.90% |
| shell | 1.0012 (19 rounds) | 0.9928 (15 rounds) | 1.0012 (17 rounds) | 0.9977 (15 rounds) | 1.0012 (17 rounds) | 0.9984 (17 rounds) | 0.9972 (15 rounds) | 0.9957 (17 rounds) | **0.9982** | 1.0012 | 0.9996 | 0.61% |
| lua33 | 0.9997 (15 rounds) | 0.9914 (17 rounds) | 0.9994 (17 rounds) | 0.9937 (15 rounds) | 0.9924 (15 rounds) | 0.9900 (15 rounds) | 1.0010 (15 rounds) | 0.9889 (15 rounds) | **0.9946** | 1.0010 | 0.9996 | 0.84% |
| musl1336 | 0.9973 (17 rounds) | 0.9849 (15 rounds) | 0.9980 (17 rounds) | 0.9898 (17 rounds) | 0.9893 (17 rounds) | 0.9956 (17 rounds) | 0.9996 (17 rounds) | 0.9941 (17 rounds) | **0.9936** | 0.9996 | 1.0008 | 1.17% |
| ctest220 | 1.0026 (19 rounds) | 0.9912 (17 rounds) | 1.0045 (21 rounds) | 0.9944 (17 rounds) | 0.9985 (19 rounds) | 1.0020 (19 rounds) | 1.0022 (19 rounds) | 0.9953 (19 rounds) | **0.9988** | 1.0045 | 1.0032 | 1.12% |
| raddbg | 0.9954 (15 rounds) | 0.9926 (15 rounds) | 0.9958 (13 rounds) | 0.9936 (15 rounds) | 0.9944 (15 rounds) | 0.9929 (13 rounds) | 0.9923 (15 rounds) | 0.9905 (15 rounds) | **0.9934** | 0.9958 | 1.0004 | 0.97% |
| radbin | 0.9953 (21 rounds) | 0.9947 (17 rounds) | 0.9974 (17 rounds) | 0.9967 (19 rounds) | 0.9959 (15 rounds) | 0.9929 (15 rounds) | 0.9946 (15 rounds) | 0.9905 (17 rounds) | **0.9947** | 0.9974 | 1.0003 | 0.63% |
| lnk | 0.9988 (13 rounds) | 0.9947 (17 rounds) | 0.9982 (15 rounds) | 0.9927 (15 rounds) | 0.9943 (15 rounds) | 0.9939 (15 rounds) | 0.9933 (15 rounds) | 0.9926 (15 rounds) | **0.9948** | 0.9988 | 0.9990 | 0.48% |

Within the 1% gate: the slowest placement reads 1.0045.
evidence result speed buster-opt sqlite3 within 1.0033
evidence input sqlite3 14a3058d7a4e2831
evidence result speed buster-opt shell within 1.0012
evidence input shell 3c93cce10b411fd2
evidence result speed buster-opt lua33 within 1.0010
evidence input lua33 ae759aa057977678
evidence result speed buster-opt musl1336 within 0.9996
evidence input musl1336 704cedacf9b758d1
evidence result speed buster-opt ctest220 within 1.0045
evidence input ctest220 0b1828ccf6750458
evidence result speed buster-opt raddbg within 0.9958
evidence input raddbg d2f96b15e8485a8f
evidence result speed buster-opt radbin within 0.9974
evidence input radbin a214c91250be11b5
evidence result speed buster-opt lnk within 0.9988
evidence input lnk cbbd8ebb0ad9d42b

Compared: base `0800396d67240272638ae0c0e5b7d95c96e309ba` with the tree `1690addbc3cdfdb2425fc83a9c40d19c5f002141`, head `214e4f725e7b9532b7b05caefb4d1026b072fa18` with the tree `77b60d2ad0a4ebdde958faeaea4124be5e0c0c55`. The manifest `f22143f8aafc6fbd` has the hashes of what was compared.
evidence base 0800396d67240272638ae0c0e5b7d95c96e309ba 1690addbc3cdfdb2425fc83a9c40d19c5f002141
evidence head 214e4f725e7b9532b7b05caefb4d1026b072fa18 77b60d2ad0a4ebdde958faeaea4124be5e0c0c55
evidence program base buster-opt+0 3f36e2d9ff660dc7
evidence program base buster-opt+1056 c870fbb1b14157c7
evidence program base buster-opt+1584 d313c73c6bc00eeb
evidence program base buster-opt+2112 c88fa079c95c1c3a
evidence program base buster-opt+2640 431ac5c0a8f729b4
evidence program base buster-opt+3168 32e479c62a6f7789
evidence program base buster-opt+3696 d3374439d87c7aff
evidence program base buster-opt+528 05d9bde2f0ee89b8
evidence program head buster-opt+0 566e08f0a4b4b425
evidence program head buster-opt+1056 985412d2ca1b3010
evidence program head buster-opt+1584 12fa9397c88d44d2
evidence program head buster-opt+2112 acf5719d0e3ae197
evidence program head buster-opt+2640 33799e861c38bb37
evidence program head buster-opt+3168 63691353987a2b81
evidence program head buster-opt+3696 e0f3a3d863aeb971
evidence program head buster-opt+528 d33dbafbd5119ad2
evidence end
