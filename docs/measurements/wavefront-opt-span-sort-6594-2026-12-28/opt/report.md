`buster-opt -O2`, head `44133057f` over its base `dddb3cbab` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `5ed8f67c12404121`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds unless marked. Short runs bound the full ratio below 1.0075 and within 0.50 percentage points of the estimate. Controls and spreads use the observed rounds only.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 1.0047 (15 rounds) | 1.0005 (17 rounds) | 0.9984 (15 rounds) | 1.0014 (15 rounds) | 0.9960 (15 rounds) | 1.0022 (15 rounds) | 1.0020 (17 rounds) | 0.9983 (17 rounds) | **1.0005** | 1.0047 | 0.9990 | 0.68% |
| shell | 1.0049 (19 rounds) | 1.0016 (21 rounds) | 1.0025 (15 rounds) | 1.0016 (17 rounds) | 0.9984 (17 rounds) | 1.0058 (19 rounds) | 1.0039 (17 rounds) | 0.9974 (19 rounds) | **1.0020** | 1.0058 | 1.0009 | 0.91% |
| raddbg | 1.0003 (19 rounds) | 0.9990 (15 rounds) | 1.0018 (15 rounds) | 1.0026 (15 rounds) | 0.9986 (15 rounds) | 1.0006 (17 rounds) | 1.0009 (15 rounds) | 1.0017 (15 rounds) | **1.0007** | 1.0026 | 1.0006 | 0.47% |
| radbin | 1.0017 (21 rounds) | 1.0001 (15 rounds) | 1.0037 (17 rounds) | 1.0045 (17 rounds) | 1.0020 (21 rounds) | 1.0005 (19 rounds) | 0.9987 (21 rounds) | 1.0045 (15 rounds) | **1.0020** | 1.0045 | 1.0006 | 0.84% |

Within the 1% gate: the slowest placement reads 1.0058.
evidence result speed buster-opt sqlite3 within 1.0047
evidence input sqlite3 14a3058d7a4e2831
evidence result speed buster-opt shell within 1.0058
evidence input shell 3c93cce10b411fd2
evidence result speed buster-opt raddbg within 1.0026
evidence input raddbg d2f96b15e8485a8f
evidence result speed buster-opt radbin within 1.0045
evidence input radbin a214c91250be11b5

Compared: base `dddb3cbabedcad090e66188fa8e07739887c0b3a` with the tree `f0b001cafa298b86bd1a966a11fa99ac1cd6af24`, head `44133057f302f72396c3c6f44ad18060932e5eb6` with the tree `40c02a4b013a9c83678b70c1b968d3f593475c1b`. The manifest `5ed8f67c12404121` has the hashes of what was compared.
evidence base dddb3cbabedcad090e66188fa8e07739887c0b3a f0b001cafa298b86bd1a966a11fa99ac1cd6af24
evidence head 44133057f302f72396c3c6f44ad18060932e5eb6 40c02a4b013a9c83678b70c1b968d3f593475c1b
evidence program base buster-opt+0 42809189f8d39ad0
evidence program base buster-opt+1056 ced9b8bd403fb07a
evidence program base buster-opt+1584 e92af4cb77759f6a
evidence program base buster-opt+2112 1f12b495082235c2
evidence program base buster-opt+2640 44bd1170cd1157a8
evidence program base buster-opt+3168 9be769d493b2af09
evidence program base buster-opt+3696 9f89910f4573ca42
evidence program base buster-opt+528 9469609812f007a2
evidence program head buster-opt+0 dc9a63d53d7d1375
evidence program head buster-opt+1056 e0b326d6d249294a
evidence program head buster-opt+1584 9f48ca53ddf5db5c
evidence program head buster-opt+2112 b2c199591bcb85bc
evidence program head buster-opt+2640 f9956ba8ef441a5d
evidence program head buster-opt+3168 3eecaa431fe6da3a
evidence program head buster-opt+3696 2f595aba3af1bb02
evidence program head buster-opt+528 6c5c5f34a5621c0f
evidence end
