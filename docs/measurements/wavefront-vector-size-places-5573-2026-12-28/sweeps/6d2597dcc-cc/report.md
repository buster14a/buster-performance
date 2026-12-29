`buster-cc`, head `6d2597dcc` over its base `9f68e5fcd` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `641712162795eda0`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds unless marked. Short runs bound the full ratio below 1.0075 and within 0.50 percentage points of the estimate. Controls and spreads use the observed rounds only.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 0.9990 (15 rounds) | 1.0024 (15 rounds) | 1.0015 (17 rounds) | 0.9920 (15 rounds) | 1.0004 (15 rounds) | 1.0031 (19 rounds) | 1.0038 (15 rounds) | 0.9977 (17 rounds) | **1.0000** | 1.0038 | 0.9975 | 4.06% |
| shell | 0.9998 (17 rounds) | 1.0032 (17 rounds) | 1.0001 (17 rounds) | 1.0024 (17 rounds) | 0.9964 (17 rounds) | 1.0019 (21 rounds) | 1.0052 (21 rounds) | 1.0026 (17 rounds) | **1.0014** | 1.0052 | 1.0023 | 1.77% |
| lua33 | 0.9961 (15 rounds) | 1.0024 (15 rounds) | 0.9993 (17 rounds) | 1.0008 (15 rounds) | 0.9963 (17 rounds) | 0.9986 (19 rounds) | 1.0022 (17 rounds) | 0.9977 (17 rounds) | **0.9992** | 1.0024 | 1.0017 | 0.99% |
| musl1336 | 0.9966 (15 rounds) | 1.0010 (17 rounds) | 1.0001 (17 rounds) | 0.9996 (15 rounds) | 0.9969 (21 rounds) | 0.9993 (17 rounds) | 1.0036 (17 rounds) | 1.0027 (17 rounds) | **1.0000** | 1.0036 | 0.9991 | 1.05% |
| ctest220 | 1.0024 (19 rounds) | 1.0022 (19 rounds) | 1.0009 (19 rounds) | 1.0002 (17 rounds) | 0.9988 (21 rounds) | 1.0015 (17 rounds) | 1.0015 (19 rounds) | 0.9975 (17 rounds) | **1.0006** | 1.0024 | 1.0037 | 0.83% |

Within the 1% gate: the slowest placement reads 1.0052.
evidence result speed buster-cc sqlite3 within 1.0038
evidence input sqlite3 14a3058d7a4e2831
evidence result speed buster-cc shell within 1.0052
evidence input shell 3c93cce10b411fd2
evidence result speed buster-cc lua33 within 1.0024
evidence input lua33 ae759aa057977678
evidence result speed buster-cc musl1336 within 1.0036
evidence input musl1336 704cedacf9b758d1
evidence result speed buster-cc ctest220 within 1.0024
evidence input ctest220 0b1828ccf6750458

Compared: base `9f68e5fcdeff7c15c27aca71ddc12e37cec4c854` with the tree `a2e0a19ba6a9e8dff733d88b8827107545072b05`, head `6d2597dccc5d838c6cdd54530bb62d67009a932f` with the tree `1905032beb22aecfe479af5d22e5933cdaee6281`. The manifest `641712162795eda0` has the hashes of what was compared.
evidence base 9f68e5fcdeff7c15c27aca71ddc12e37cec4c854 a2e0a19ba6a9e8dff733d88b8827107545072b05
evidence head 6d2597dccc5d838c6cdd54530bb62d67009a932f 1905032beb22aecfe479af5d22e5933cdaee6281
evidence program base buster-cc+0 9e86b38ad2759298
evidence program base buster-cc+1056 912042fb38e33016
evidence program base buster-cc+1584 06709392793bf5ba
evidence program base buster-cc+2112 a2048b73cfdb4e05
evidence program base buster-cc+2640 042429f813cac859
evidence program base buster-cc+3168 2b2d33056bd8d555
evidence program base buster-cc+3696 14f2de9892fa9fea
evidence program base buster-cc+528 783f7849374d433f
evidence program head buster-cc+0 7cb76bc81159320b
evidence program head buster-cc+1056 2b07f4d758775aab
evidence program head buster-cc+1584 42ddb9429059ccf5
evidence program head buster-cc+2112 7ba8b90d214523cf
evidence program head buster-cc+2640 606b168f08c3564b
evidence program head buster-cc+3168 5f8124a91996b249
evidence program head buster-cc+3696 145946962a1413f5
evidence program head buster-cc+528 e8160e3a35281412
evidence end
