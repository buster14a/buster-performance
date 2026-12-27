`buster-wf-opt -O2`, head `6f836b4da` over its base `9dbbb6926` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `5b5472738fd0a582`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds unless marked. Short runs bound the full ratio below 1.0075 and within 0.50 percentage points of the estimate. Controls and spreads use the observed rounds only.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 1.0059 (19 rounds) | 0.9971 (15 rounds) | 0.9985 (13 rounds) | 0.9947 (15 rounds) | 0.9978 (15 rounds) | 0.9979 (15 rounds) | 0.9952 (15 rounds) | 1.0005 (15 rounds) | **0.9984** | 1.0059 | 0.9996 | 0.71% |
| shell | 0.9992 (15 rounds) | 0.9949 (15 rounds) | 0.9975 (15 rounds) | 0.9971 (15 rounds) | 0.9936 (15 rounds) | 1.0005 (15 rounds) | 0.9972 (15 rounds) | 1.0010 (15 rounds) | **0.9976** | 1.0010 | 1.0013 | 0.57% |
| lua33 | 0.9947 (15 rounds) | 1.0016 (15 rounds) | 0.9941 (15 rounds) | 0.9959 (15 rounds) | 1.0028 (15 rounds) | 1.0026 (15 rounds) | 1.0042 (13 rounds) | 1.0015 (15 rounds) | **0.9997** | 1.0042 | 1.0009 | 1.38% |
| musl1336 | 0.9777 (17 rounds) | 1.0001 (17 rounds) | 0.9979 (17 rounds) | 0.9984 (15 rounds) | 1.0104 (first 1.0165) | 0.9959 (17 rounds) | 1.0058 (19 rounds) | 0.9987 (17 rounds) | **0.9981** | 1.0104 | 0.9995 | 1.86% |
| ctest220 | 0.9985 (17 rounds) | 1.0020 (19 rounds) | 0.9982 (19 rounds) | 1.0010 (17 rounds) | 0.9997 (19 rounds) | 0.9996 (19 rounds) | 1.0033 (19 rounds) | 1.0020 (19 rounds) | **1.0005** | 1.0033 | 1.0017 | 0.60% |
| raddbg | 0.9957 (15 rounds) | 0.9986 (15 rounds) | 1.0021 (15 rounds) | 1.0007 (15 rounds) | 0.9985 (15 rounds) | 1.0015 (15 rounds) | 0.9985 (15 rounds) | 1.0004 (13 rounds) | **0.9995** | 1.0021 | 0.9991 | 2.21% |
| radbin | 1.0000 (15 rounds) | 0.9991 (15 rounds) | 1.0017 (15 rounds) | 1.0015 (15 rounds) | 0.9993 (15 rounds) | 1.0021 (15 rounds) | 1.0013 (17 rounds) | 0.9982 (21 rounds) | **1.0004** | 1.0021 | 1.0009 | 0.63% |
| lnk | 1.0003 (15 rounds) | 1.0012 (17 rounds) | 0.9998 (17 rounds) | 1.0007 (15 rounds) | 0.9951 (19 rounds) | 1.0010 (15 rounds) | 0.9995 (13 rounds) | 0.9999 (13 rounds) | **0.9997** | 1.0012 | 1.0009 | 0.56% |

Timed again with twice the copies:

| cell | ratio | main again | main copies' spread |
| --- | --- | --- | --- |
| musl1336 at p2112 | 1.0104 | 1.0012 | 0.81% |

**Over the 1% gate**: the slowest placement reads 1.0104.
evidence result speed buster-wf-opt sqlite3 within 1.0059
evidence input sqlite3 14a3058d7a4e2831
evidence result speed buster-wf-opt shell within 1.0010
evidence input shell 3c93cce10b411fd2
evidence result speed buster-wf-opt lua33 within 1.0042
evidence input lua33 ae759aa057977678
evidence result speed buster-wf-opt musl1336 over 1.0104
evidence input musl1336 704cedacf9b758d1
evidence result speed buster-wf-opt ctest220 within 1.0033
evidence input ctest220 0b1828ccf6750458
evidence result speed buster-wf-opt raddbg within 1.0021
evidence input raddbg d2f96b15e8485a8f
evidence result speed buster-wf-opt radbin within 1.0021
evidence input radbin a214c91250be11b5
evidence result speed buster-wf-opt lnk within 1.0012
evidence input lnk cbbd8ebb0ad9d42b

Compared: base `9dbbb6926afef8fee1567daf70ce0c28afa4497a` with the tree `a3c46a5d4958ec12dd2383f7b61af37a7e76df11`, head `6f836b4da0ca6937b25426b3c00f904a9bf1b896` with the tree `954002546a475aa4214c1c095fd5246f1ed7d825`. The manifest `5b5472738fd0a582` has the hashes of what was compared.
evidence base 9dbbb6926afef8fee1567daf70ce0c28afa4497a a3c46a5d4958ec12dd2383f7b61af37a7e76df11
evidence head 6f836b4da0ca6937b25426b3c00f904a9bf1b896 954002546a475aa4214c1c095fd5246f1ed7d825
evidence program base buster-wf-opt+0 cacfda2f7a0a11b3
evidence program base buster-wf-opt+1056 b642320888787299
evidence program base buster-wf-opt+1584 42a71452180ccb8e
evidence program base buster-wf-opt+2112 1b2531274575f074
evidence program base buster-wf-opt+2640 3d8a86383c30c74d
evidence program base buster-wf-opt+3168 3d13794689c3abb0
evidence program base buster-wf-opt+3696 6f5220fe1b0019e8
evidence program base buster-wf-opt+528 33467560e561c45a
evidence program head buster-wf-opt+0 86fdbed1719b9531
evidence program head buster-wf-opt+1056 daaeded098e859a8
evidence program head buster-wf-opt+1584 8c4f4c818a6d95ff
evidence program head buster-wf-opt+2112 d7c2807e23db1e6f
evidence program head buster-wf-opt+2640 431cadab85cb5bcc
evidence program head buster-wf-opt+3168 fb589bdfc0e61903
evidence program head buster-wf-opt+3696 376f26a14ead24a2
evidence program head buster-wf-opt+528 ae832f0f939c3a42
evidence end
