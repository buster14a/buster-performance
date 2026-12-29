`buster-cc`, head `dad48e043` over its base `0b0fe7045` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `00a6d00f61e89d57`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds unless marked. Short runs bound the full ratio below 1.0075 and within 0.50 percentage points of the estimate. Controls and spreads use the observed rounds only.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 1.0080 | 1.0013 (17 rounds) | 0.9968 (17 rounds) | 1.0018 (17 rounds) | 1.0033 (17 rounds) | 1.0021 (15 rounds) | 0.9993 (17 rounds) | 0.9997 (19 rounds) | **1.0016** | 1.0080 | 1.0012 | 0.74% |
| shell | 0.9977 (17 rounds) | 0.9969 (17 rounds) | 1.0014 (17 rounds) | 1.0032 (17 rounds) | 0.9995 (17 rounds) | 1.0040 (17 rounds) | 1.0019 (17 rounds) | 1.0002 (17 rounds) | **1.0006** | 1.0040 | 1.0019 | 0.69% |
| lua33 | 0.9996 (17 rounds) | 0.9913 (17 rounds) | 0.9940 (17 rounds) | 1.0025 (15 rounds) | 0.9996 (15 rounds) | 1.0052 (19 rounds) | 1.0002 (15 rounds) | 1.0013 (15 rounds) | **0.9992** | 1.0052 | 0.9991 | 0.60% |
| musl1336 | 1.0018 (17 rounds) | 0.9946 (17 rounds) | 0.9939 (17 rounds) | 0.9973 (19 rounds) | 0.9957 (15 rounds) | 1.0030 (17 rounds) | 0.9992 (19 rounds) | 0.9948 (17 rounds) | **0.9975** | 1.0030 | 0.9991 | 0.97% |
| ctest220 | 1.0023 (21 rounds) | 1.0007 (21 rounds) | 1.0009 (21 rounds) | 1.0021 (23 rounds) | 1.0018 (19 rounds) | 0.9995 (19 rounds) | 1.0039 (23 rounds) | 1.0026 (17 rounds) | **1.0017** | 1.0039 | 1.0073 | 1.49% |

Within the 1% gate: the slowest placement reads 1.0080.
evidence result speed buster-cc sqlite3 within 1.0080
evidence input sqlite3 14a3058d7a4e2831
evidence result speed buster-cc shell within 1.0040
evidence input shell 3c93cce10b411fd2
evidence result speed buster-cc lua33 within 1.0052
evidence input lua33 ae759aa057977678
evidence result speed buster-cc musl1336 within 1.0030
evidence input musl1336 704cedacf9b758d1
evidence result speed buster-cc ctest220 within 1.0039
evidence input ctest220 0b1828ccf6750458

Compared: base `0b0fe70450a5e6274dd147b754aef9f1b2b3e9bb` with the tree `20fbd22736ba315f8b6ca4520d38121609abfc32`, head `dad48e04379e692ad07908332b7ce128bf1180f7` with the tree `2fe62983f4787b3304c95b7ca433ed23b27fd5fb`. The manifest `00a6d00f61e89d57` has the hashes of what was compared.
evidence base 0b0fe70450a5e6274dd147b754aef9f1b2b3e9bb 20fbd22736ba315f8b6ca4520d38121609abfc32
evidence head dad48e04379e692ad07908332b7ce128bf1180f7 2fe62983f4787b3304c95b7ca433ed23b27fd5fb
evidence program base buster-cc+0 598fa9f430408ade
evidence program base buster-cc+1056 420f7916ffcb37ab
evidence program base buster-cc+1584 fced25ae426b5f39
evidence program base buster-cc+2112 68568bf8481bc70e
evidence program base buster-cc+2640 4bac8ca46988fdfc
evidence program base buster-cc+3168 ef73784a1f2871e7
evidence program base buster-cc+3696 b89eece3fe0f1723
evidence program base buster-cc+528 3192bb9e28a723c7
evidence program head buster-cc+0 e3a4b44c1701028a
evidence program head buster-cc+1056 0308c6596c162c85
evidence program head buster-cc+1584 d5b611833628b720
evidence program head buster-cc+2112 91d06e07f7ebaab0
evidence program head buster-cc+2640 11766654b0fa211e
evidence program head buster-cc+3168 61882410fffdf32a
evidence program head buster-cc+3696 952fc461e10c44d2
evidence program head buster-cc+528 9c878b1dfdc250f5
evidence end
