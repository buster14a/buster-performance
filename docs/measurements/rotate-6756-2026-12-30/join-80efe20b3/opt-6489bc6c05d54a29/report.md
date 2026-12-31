`buster-opt -O2`, head `6dd584a07` over its base `80efe20b3` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `6489bc6c05d54a29`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds unless marked. Short runs bound the full ratio below 1.0075 and within 0.50 percentage points of the estimate. Controls and spreads use the observed rounds only.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 0.9970 (19 rounds) | 1.0019 (15 rounds) | 1.0044 (17 rounds) | 1.0045 (21 rounds) | 0.9983 (15 rounds) | 1.0029 (15 rounds) | 1.0010 (21 rounds) | 1.0014 (15 rounds) | **1.0014** | 1.0045 | 1.0008 | 0.68% |
| shell | 0.9992 (17 rounds) | 1.0052 (19 rounds) | 1.0037 (17 rounds) | 1.0002 (17 rounds) | 1.0017 (15 rounds) | 1.0031 (17 rounds) | 0.9997 (15 rounds) | 1.0015 (15 rounds) | **1.0018** | 1.0052 | 1.0007 | 0.49% |
| lua33 | 0.9955 (15 rounds) | 0.9978 (15 rounds) | 0.9982 (15 rounds) | 0.9992 (15 rounds) | 1.0014 (15 rounds) | 0.9999 (15 rounds) | 0.9979 (15 rounds) | 1.0021 (15 rounds) | **0.9990** | 1.0021 | 0.9996 | 0.83% |
| musl1336 | 0.9951 (17 rounds) | 1.0037 (17 rounds) | 0.9995 (17 rounds) | 1.0004 (17 rounds) | 1.0026 (15 rounds) | 0.9999 (17 rounds) | 0.9987 (17 rounds) | 0.9946 (15 rounds) | **0.9993** | 1.0037 | 1.0025 | 1.36% |
| ctest220 | 0.9986 (19 rounds) | 1.0017 (19 rounds) | 1.0009 (19 rounds) | 0.9975 (19 rounds) | 1.0016 (19 rounds) | 1.0051 (21 rounds) | 0.9996 (19 rounds) | 0.9974 (19 rounds) | **1.0003** | 1.0051 | 1.0017 | 0.67% |

Within the 1% gate: the slowest placement reads 1.0052.
evidence result speed buster-opt sqlite3 within 1.0045
evidence input sqlite3 14a3058d7a4e2831
evidence result speed buster-opt shell within 1.0052
evidence input shell 3c93cce10b411fd2
evidence result speed buster-opt lua33 within 1.0021
evidence input lua33 ae759aa057977678
evidence result speed buster-opt musl1336 within 1.0037
evidence input musl1336 704cedacf9b758d1
evidence result speed buster-opt ctest220 within 1.0051
evidence input ctest220 0b1828ccf6750458

Compared: base `80efe20b3aab917333f03b6f495e8d8fa99ead6d` with the tree `756108f95664ba2ec0a35f7e56518b1708e18a9a`, head `6dd584a07328c6736b5c893ef412c331713b8564` with the tree `62a4153d79650ea7b9721f19dc77ef219b692123`. The manifest `6489bc6c05d54a29` has the hashes of what was compared.
evidence base 80efe20b3aab917333f03b6f495e8d8fa99ead6d 756108f95664ba2ec0a35f7e56518b1708e18a9a
evidence head 6dd584a07328c6736b5c893ef412c331713b8564 62a4153d79650ea7b9721f19dc77ef219b692123
evidence program base buster-opt+0 9d0031316c5cbfad
evidence program base buster-opt+1056 aab5b0e36c216f72
evidence program base buster-opt+1584 0922ae3bf830e3ec
evidence program base buster-opt+2112 e8a06dc122a99fb4
evidence program base buster-opt+2640 a0e5e238958c5415
evidence program base buster-opt+3168 5f34a579765b5453
evidence program base buster-opt+3696 059ca2569be798b2
evidence program base buster-opt+528 bcc238a0bd06500f
evidence program head buster-opt+0 1c230b6b9f5b3243
evidence program head buster-opt+1056 2084b42e5f0b0ddc
evidence program head buster-opt+1584 edbf885285491372
evidence program head buster-opt+2112 560685d3e8201e07
evidence program head buster-opt+2640 4af79432861c569d
evidence program head buster-opt+3168 9c868b48c8c1f3a6
evidence program head buster-opt+3696 3ab6b9a135446118
evidence program head buster-opt+528 3750d0afb6c9065d
evidence end
