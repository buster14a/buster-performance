`buster-opt -O2`, head `2d3e50e9c` over its base `5f20a9ca3` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `0be05900a05b801a`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds unless marked. Short runs bound the full ratio below 1.0075 and within 0.50 percentage points of the estimate. Controls and spreads use the observed rounds only.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 1.0039 (15 rounds) | 1.0058 (23 rounds) | 0.9996 (15 rounds) | 0.9962 (15 rounds) | 1.0033 (15 rounds) | 1.0045 (19 rounds) | 1.0014 (15 rounds) | 1.0020 (17 rounds) | **1.0021** | 1.0058 | 1.0014 | 1.30% |
| shell | 1.0083 | 0.9993 (21 rounds) | 1.0001 (17 rounds) | 0.9945 (15 rounds) | 1.0007 (15 rounds) | 1.0050 (21 rounds) | 1.0005 (15 rounds) | 1.0076 | **1.0020** | 1.0083 | 0.9995 | 1.35% |
| lua33 | 1.0031 (15 rounds) | 1.0003 (17 rounds) | 1.0033 (15 rounds) | 1.0010 (15 rounds) | 1.0038 (15 rounds) | 1.0034 (15 rounds) | 1.0018 (17 rounds) | 1.0081 | **1.0031** | 1.0081 | 0.9998 | 0.60% |
| musl1336 | 1.0020 (17 rounds) | 1.0099 | 1.0046 (21 rounds) | 1.0038 (21 rounds) | 0.9986 (17 rounds) | 1.0023 (17 rounds) | 1.0022 (17 rounds) | 1.0078 | **1.0039** | 1.0099 | 0.9997 | 1.01% |
| ctest220 | 1.0065 (23 rounds) | 1.0025 (21 rounds) | 0.9990 (21 rounds) | 1.0015 (19 rounds) | 1.0061 (23 rounds) | 0.9989 (19 rounds) | 1.0013 (21 rounds) | 1.0032 (19 rounds) | **1.0024** | 1.0065 | 0.9995 | 0.87% |
| raddbg | 1.0015 (15 rounds) | 1.0026 (17 rounds) | 1.0012 (15 rounds) | 1.0047 (15 rounds) | 1.0071 (21 rounds) | 1.0013 (15 rounds) | 1.0010 (15 rounds) | 0.9974 (15 rounds) | **1.0021** | 1.0071 | 1.0000 | 0.61% |
| radbin | 1.0035 (15 rounds) | 1.0061 (23 rounds) | 1.0030 (15 rounds) | 1.0007 (15 rounds) | 1.0034 (17 rounds) | 0.9961 (15 rounds) | 1.0009 (15 rounds) | 1.0009 (17 rounds) | **1.0018** | 1.0061 | 1.0000 | 0.68% |
| lnk | 1.0009 (15 rounds) | 1.0034 (17 rounds) | 0.9996 (15 rounds) | 1.0019 (15 rounds) | 1.0020 (17 rounds) | 0.9980 (15 rounds) | 0.9990 (13 rounds) | 1.0022 (15 rounds) | **1.0009** | 1.0034 | 0.9998 | 0.67% |

Within the 1% gate: the slowest placement reads 1.0099.
evidence result speed buster-opt sqlite3 within 1.0058
evidence input sqlite3 14a3058d7a4e2831
evidence result speed buster-opt shell within 1.0083
evidence input shell 3c93cce10b411fd2
evidence result speed buster-opt lua33 within 1.0081
evidence input lua33 ae759aa057977678
evidence result speed buster-opt musl1336 within 1.0099
evidence input musl1336 704cedacf9b758d1
evidence result speed buster-opt ctest220 within 1.0065
evidence input ctest220 0b1828ccf6750458
evidence result speed buster-opt raddbg within 1.0071
evidence input raddbg d2f96b15e8485a8f
evidence result speed buster-opt radbin within 1.0061
evidence input radbin a214c91250be11b5
evidence result speed buster-opt lnk within 1.0034
evidence input lnk cbbd8ebb0ad9d42b

Compared: base `5f20a9ca3cab589e975789365f0025d2b348b990` with the tree `ed3b2865741dfb98eee9dc79e20a92f699c65b6c`, head `2d3e50e9c2ccea1a5b527c7f9a2532afe943c6b3` with the tree `c1407f3a72cd83fc80bdb622c6e930b797559d5f`. The manifest `0be05900a05b801a` has the hashes of what was compared.
evidence base 5f20a9ca3cab589e975789365f0025d2b348b990 ed3b2865741dfb98eee9dc79e20a92f699c65b6c
evidence head 2d3e50e9c2ccea1a5b527c7f9a2532afe943c6b3 c1407f3a72cd83fc80bdb622c6e930b797559d5f
evidence program base buster-opt+0 fb9d0411a65bee9b
evidence program base buster-opt+1056 a0ef0a61e2a2747e
evidence program base buster-opt+1584 5a15262bf39acc31
evidence program base buster-opt+2112 b31427791380b06e
evidence program base buster-opt+2640 aa0ca72c0128abe1
evidence program base buster-opt+3168 04d45cc04a7275fd
evidence program base buster-opt+3696 105ea0d86a7b2ebb
evidence program base buster-opt+528 3236a50a82470695
evidence program head buster-opt+0 f6e97a415b26efa7
evidence program head buster-opt+1056 f50140352b4f44a4
evidence program head buster-opt+1584 7823d013eba4abe7
evidence program head buster-opt+2112 5d272733fa899132
evidence program head buster-opt+2640 4baea7dfefb140d1
evidence program head buster-opt+3168 445174bb7071edee
evidence program head buster-opt+3696 740c543bcf6acb56
evidence program head buster-opt+528 284c1d480d26f7c0
evidence end
