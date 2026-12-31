`buster-cc`, head `6dd584a07` over its base `80efe20b3` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `e539ddb4da3ed59b`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds unless marked. Short runs bound the full ratio below 1.0075 and within 0.50 percentage points of the estimate. Controls and spreads use the observed rounds only.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 1.0016 (17 rounds) | 0.9998 (17 rounds) | 0.9968 (17 rounds) | 0.9960 (17 rounds) | 1.0016 (19 rounds) | 0.9993 (17 rounds) | 1.0018 (17 rounds) | 0.9987 (17 rounds) | **0.9994** | 1.0018 | 1.0007 | 1.33% |
| shell | 1.0041 (17 rounds) | 0.9987 (17 rounds) | 0.9985 (17 rounds) | 0.9971 (17 rounds) | 1.0017 (17 rounds) | 0.9985 (17 rounds) | 0.9994 (17 rounds) | 0.9975 (17 rounds) | **0.9994** | 1.0041 | 1.0021 | 0.91% |
| lua33 | 1.0036 (17 rounds) | 1.0025 (17 rounds) | 0.9975 (15 rounds) | 0.9990 (15 rounds) | 1.0057 (19 rounds) | 0.9980 (15 rounds) | 1.0054 (19 rounds) | 1.0001 (15 rounds) | **1.0015** | 1.0057 | 1.0026 | 1.06% |
| musl1336 | 1.0021 (15 rounds) | 0.9982 (15 rounds) | 0.9999 (15 rounds) | 0.9999 (15 rounds) | 1.0013 (15 rounds) | 1.0003 (15 rounds) | 1.0036 (17 rounds) | 1.0014 (17 rounds) | **1.0008** | 1.0036 | 1.0000 | 0.81% |
| ctest220 | 1.0025 (19 rounds) | 0.9980 (17 rounds) | 0.9999 (17 rounds) | 0.9969 (17 rounds) | 1.0001 (17 rounds) | 1.0008 (17 rounds) | 1.0029 (17 rounds) | 1.0005 (17 rounds) | **1.0002** | 1.0029 | 1.0075 | 1.30% |

Within the 1% gate: the slowest placement reads 1.0057.
evidence result speed buster-cc sqlite3 within 1.0018
evidence input sqlite3 14a3058d7a4e2831
evidence result speed buster-cc shell within 1.0041
evidence input shell 3c93cce10b411fd2
evidence result speed buster-cc lua33 within 1.0057
evidence input lua33 ae759aa057977678
evidence result speed buster-cc musl1336 within 1.0036
evidence input musl1336 704cedacf9b758d1
evidence result speed buster-cc ctest220 within 1.0029
evidence input ctest220 0b1828ccf6750458

Compared: base `80efe20b3aab917333f03b6f495e8d8fa99ead6d` with the tree `756108f95664ba2ec0a35f7e56518b1708e18a9a`, head `6dd584a07328c6736b5c893ef412c331713b8564` with the tree `62a4153d79650ea7b9721f19dc77ef219b692123`. The manifest `e539ddb4da3ed59b` has the hashes of what was compared.
evidence base 80efe20b3aab917333f03b6f495e8d8fa99ead6d 756108f95664ba2ec0a35f7e56518b1708e18a9a
evidence head 6dd584a07328c6736b5c893ef412c331713b8564 62a4153d79650ea7b9721f19dc77ef219b692123
evidence program base buster-cc+0 61eabc61da7b7fe9
evidence program base buster-cc+1056 c65ce40b2c536b5a
evidence program base buster-cc+1584 2e3096f6cd1d12c9
evidence program base buster-cc+2112 16c48700e83dc957
evidence program base buster-cc+2640 1d40631e9607986b
evidence program base buster-cc+3168 15d7a02cc1c65b88
evidence program base buster-cc+3696 0a304922f172f660
evidence program base buster-cc+528 04e2c40fde4d8c3d
evidence program head buster-cc+0 defc2c8b914dd8be
evidence program head buster-cc+1056 943dad4b4a7beb90
evidence program head buster-cc+1584 23a6455dd40d7bac
evidence program head buster-cc+2112 5750d3a740f146c3
evidence program head buster-cc+2640 4150f039cd3e1363
evidence program head buster-cc+3168 d41e4de32c7a845b
evidence program head buster-cc+3696 3369dfc05a56ef3d
evidence program head buster-cc+528 6de6edacb910412e
evidence end
