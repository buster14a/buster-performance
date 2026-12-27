`buster-cc`, head `9abcd404c` over its base `4f3f37c27` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `64037b9b36656297`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds unless marked. Short runs bound the full ratio below 1.0075 and within 0.50 percentage points of the estimate. Controls and spreads use the observed rounds only.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 1.0061 (23 rounds) | 1.0024 (15 rounds) | 1.0006 (15 rounds) | 0.9989 (15 rounds) | 1.0018 (15 rounds) | 1.0067 (23 rounds) | 1.0017 (15 rounds) | 0.9999 (17 rounds) | **1.0023** | 1.0067 | 0.9982 | 1.67% |
| shell | 0.9975 (17 rounds) | 1.0012 (17 rounds) | 0.9978 (17 rounds) | 0.9999 (17 rounds) | 1.0006 (17 rounds) | 1.0012 (17 rounds) | 0.9992 (17 rounds) | 1.0015 (17 rounds) | **0.9999** | 1.0015 | 1.0001 | 0.92% |
| lua33 | 0.9995 (15 rounds) | 1.0008 (15 rounds) | 0.9984 (15 rounds) | 1.0021 (15 rounds) | 1.0021 (15 rounds) | 1.0006 (15 rounds) | 0.9980 (17 rounds) | 1.0014 (15 rounds) | **1.0004** | 1.0021 | 0.9990 | 0.91% |
| musl1336 | 0.9988 (15 rounds) | 0.9967 (15 rounds) | 1.0015 (15 rounds) | 1.0023 (15 rounds) | 1.0008 (15 rounds) | 1.0007 (15 rounds) | 0.9991 (17 rounds) | 1.0013 (15 rounds) | **1.0001** | 1.0023 | 1.0007 | 0.85% |
| ctest220 | 0.9996 (17 rounds) | 0.9995 (19 rounds) | 1.0024 (17 rounds) | 1.0020 (19 rounds) | 1.0021 (19 rounds) | 0.9992 (19 rounds) | 1.0002 (19 rounds) | 1.0002 (17 rounds) | **1.0006** | 1.0024 | 0.9988 | 0.73% |
| raddbg | 1.0012 (15 rounds) | 0.9998 (15 rounds) | 0.9964 (17 rounds) | 0.9995 (17 rounds) | 1.0001 (15 rounds) | 1.0008 (15 rounds) | 1.0007 (19 rounds) | 1.0000 (15 rounds) | **0.9998** | 1.0012 | 1.0011 | 1.77% |
| radbin | 0.9936 (21 rounds) | 0.9982 (21 rounds) | 0.9999 (23 rounds) | 0.9991 (21 rounds) | 0.9990 (21 rounds) | 1.0011 (21 rounds) | 0.9981 (21 rounds) | 1.0012 (21 rounds) | **0.9988** | 1.0012 | 1.0025 | 2.08% |
| lnk | 1.0016 (19 rounds) | 0.9981 (19 rounds) | 1.0005 (19 rounds) | 0.9996 (21 rounds) | 0.9988 (21 rounds) | 0.9993 (19 rounds) | 1.0003 (21 rounds) | 1.0017 (19 rounds) | **1.0000** | 1.0017 | 1.0001 | 1.10% |

Within the 1% gate: the slowest placement reads 1.0067.
evidence result speed buster-cc sqlite3 within 1.0067
evidence input sqlite3 14a3058d7a4e2831
evidence result speed buster-cc shell within 1.0015
evidence input shell 3c93cce10b411fd2
evidence result speed buster-cc lua33 within 1.0021
evidence input lua33 ae759aa057977678
evidence result speed buster-cc musl1336 within 1.0023
evidence input musl1336 704cedacf9b758d1
evidence result speed buster-cc ctest220 within 1.0024
evidence input ctest220 0b1828ccf6750458
evidence result speed buster-cc raddbg within 1.0012
evidence input raddbg d2f96b15e8485a8f
evidence result speed buster-cc radbin within 1.0012
evidence input radbin a214c91250be11b5
evidence result speed buster-cc lnk within 1.0017
evidence input lnk cbbd8ebb0ad9d42b

Compared: base `4f3f37c276507f7566ebd900566d800da129f75e` with the tree `6ec032bc753567fc5e8c2638a4b49b6fa60a6801`, head `9abcd404c16b635becf2bee9d4152e303abc7bf5` with the tree `9d2ab305f0fd83c7dd811aba5c3bbd72e7e94af5`. The manifest `64037b9b36656297` has the hashes of what was compared.
evidence base 4f3f37c276507f7566ebd900566d800da129f75e 6ec032bc753567fc5e8c2638a4b49b6fa60a6801
evidence head 9abcd404c16b635becf2bee9d4152e303abc7bf5 9d2ab305f0fd83c7dd811aba5c3bbd72e7e94af5
evidence program base buster-cc+0 4397781b2373d9da
evidence program base buster-cc+1056 5821dae2a164a10a
evidence program base buster-cc+1584 210723bb28a164c6
evidence program base buster-cc+2112 155db55233cdc143
evidence program base buster-cc+2640 ade6a2dd7f36fd5d
evidence program base buster-cc+3168 4e9f8d5c384dce97
evidence program base buster-cc+3696 bffe054780154a84
evidence program base buster-cc+528 5e18d05f7cb16223
evidence program head buster-cc+0 4397781b2373d9da
evidence program head buster-cc+1056 5821dae2a164a10a
evidence program head buster-cc+1584 210723bb28a164c6
evidence program head buster-cc+2112 155db55233cdc143
evidence program head buster-cc+2640 ade6a2dd7f36fd5d
evidence program head buster-cc+3168 4e9f8d5c384dce97
evidence program head buster-cc+3696 bffe054780154a84
evidence program head buster-cc+528 5e18d05f7cb16223
evidence end
