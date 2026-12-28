`buster-cc`, head `abd26646f` over its base `9c1d795e1` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `e6a2b4a11d164339`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds unless marked. Short runs bound the full ratio below 1.0075 and within 0.50 percentage points of the estimate. Controls and spreads use the observed rounds only.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 1.0020 (17 rounds) | 1.0004 (17 rounds) | 1.0005 (17 rounds) | 0.9996 (17 rounds) | 0.9998 (17 rounds) | 1.0030 (15 rounds) | 1.0003 (15 rounds) | 0.9972 (17 rounds) | **1.0003** | 1.0030 | 0.9996 | 0.55% |
| shell | 1.0008 (19 rounds) | 1.0042 (19 rounds) | 0.9975 (17 rounds) | 0.9977 (19 rounds) | 0.9992 (21 rounds) | 1.0025 (first 1.0114) | 0.9983 (19 rounds) | 0.9962 (23 rounds) | **0.9996** | 1.0042 | 1.0002 | 1.45% |
| lua33 | 1.0048 (19 rounds) | 1.0076 | 1.0011 (17 rounds) | 0.9985 (17 rounds) | 0.9970 (17 rounds) | 1.0027 (17 rounds) | 1.0037 (17 rounds) | 0.9928 (15 rounds) | **1.0010** | 1.0076 | 1.0015 | 0.49% |
| musl1336 | 1.0115 (first 1.0128) | 1.0090 | 1.0064 (first 1.0101) | 1.0029 (19 rounds) | 1.0027 (15 rounds) | 1.0067 (23 rounds) | 1.0117 (first 1.0102) | 1.0010 (15 rounds) | **1.0065** | 1.0117 | 0.9993 | 0.90% |
| ctest220 | 1.0048 (21 rounds) | 1.0098 | 0.9963 (23 rounds) | 1.0045 (21 rounds) | 1.0056 (21 rounds) | 1.0073 | 1.0039 (21 rounds) | 0.9923 (21 rounds) | **1.0031** | 1.0098 | 1.0091 | 2.57% |

Timed again with twice the copies:

| cell | ratio | main again | main copies' spread |
| --- | --- | --- | --- |
| shell at p2640 | 1.0025 | 1.0036 | 0.62% |
| musl1336 at p0 | 1.0115 | 0.9996 | 0.38% |
| musl1336 at p1056 | 1.0064 | 0.9996 | 0.39% |
| musl1336 at p3168 | 1.0117 | 1.0002 | 0.81% |

**Over the 1% gate**: the slowest placement reads 1.0117.
evidence result speed buster-cc sqlite3 within 1.0030
evidence input sqlite3 14a3058d7a4e2831
evidence result speed buster-cc shell within 1.0042
evidence input shell 3c93cce10b411fd2
evidence result speed buster-cc lua33 within 1.0076
evidence input lua33 ae759aa057977678
evidence result speed buster-cc musl1336 over 1.0117
evidence input musl1336 704cedacf9b758d1
evidence result speed buster-cc ctest220 within 1.0098
evidence input ctest220 0b1828ccf6750458

Compared: base `9c1d795e17b4ed044c18bc1cb3cfe74e268b2f9a` with the tree `5b7da3a0aa2e3efb65423e78cdb0af3ec867b93d`, head `abd26646f56df86e69c892fa89331046e236f060` with the tree `fdaf64fd41a09702025c46605cf035af44a98210`. The manifest `e6a2b4a11d164339` has the hashes of what was compared.
evidence base 9c1d795e17b4ed044c18bc1cb3cfe74e268b2f9a 5b7da3a0aa2e3efb65423e78cdb0af3ec867b93d
evidence head abd26646f56df86e69c892fa89331046e236f060 fdaf64fd41a09702025c46605cf035af44a98210
evidence program base buster-cc+0 c50e73f72edb89c1
evidence program base buster-cc+1056 6e02c69a61784400
evidence program base buster-cc+1584 86c5f0f38810dee8
evidence program base buster-cc+2112 e61f98d199795771
evidence program base buster-cc+2640 45aba4889603477e
evidence program base buster-cc+3168 2e1f93837427b7f0
evidence program base buster-cc+3696 f4ca611ba194e455
evidence program base buster-cc+528 16fdd7665933303d
evidence program head buster-cc+0 08322d65c55b7255
evidence program head buster-cc+1056 42d5568d634439b8
evidence program head buster-cc+1584 bb24d9fff5279b26
evidence program head buster-cc+2112 673260700f0bcb07
evidence program head buster-cc+2640 5d10385606420c5b
evidence program head buster-cc+3168 c9d5810804c49d98
evidence program head buster-cc+3696 674ac8cf494b0c6c
evidence program head buster-cc+528 04c7a9fe94385b1d
evidence end
