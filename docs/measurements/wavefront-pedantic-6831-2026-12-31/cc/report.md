`buster-cc`, head `3ac0a3a22` over its base `656b6944d` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `8d19da3a87e60f8e`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds unless marked. Short runs bound the full ratio below 1.0075 and within 0.50 percentage points of the estimate. Controls and spreads use the observed rounds only.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 0.9998 (15 rounds) | 1.0016 (17 rounds) | 1.0010 (17 rounds) | 1.0042 (19 rounds) | 1.0021 (17 rounds) | 1.0048 (19 rounds) | 0.9992 (17 rounds) | 0.9997 (17 rounds) | **1.0016** | 1.0048 | 1.0013 | 0.99% |
| shell | 1.0005 (17 rounds) | 1.0003 (17 rounds) | 0.9981 (17 rounds) | 1.0002 (17 rounds) | 1.0060 (21 rounds) | 1.0039 (17 rounds) | 0.9999 (15 rounds) | 1.0018 (15 rounds) | **1.0013** | 1.0060 | 1.0041 | 0.91% |
| lua33 | 0.9963 (19 rounds) | 1.0025 (15 rounds) | 0.9982 (17 rounds) | 0.9949 (17 rounds) | 0.9989 (15 rounds) | 1.0076 | 1.0007 (15 rounds) | 0.9948 (15 rounds) | **0.9992** | 1.0076 | 1.0012 | 1.06% |
| musl1336 | 1.0057 | 1.0021 (15 rounds) | 1.0073 | 1.0008 (17 rounds) | 1.0022 (15 rounds) | 0.9985 (17 rounds) | 1.0030 (19 rounds) | 0.9922 (15 rounds) | **1.0015** | 1.0073 | 0.9993 | 1.18% |
| ctest220 | 1.0030 (21 rounds) | 1.0043 (23 rounds) | 1.0058 (23 rounds) | 0.9990 (19 rounds) | 1.0018 (21 rounds) | 1.0062 (23 rounds) | 1.0016 (21 rounds) | 0.9990 (19 rounds) | **1.0026** | 1.0062 | 1.0120 | 1.80% |

Within the 1% gate: the slowest placement reads 1.0076.
evidence result speed buster-cc sqlite3 within 1.0048
evidence input sqlite3 14a3058d7a4e2831
evidence result speed buster-cc shell within 1.0060
evidence input shell 3c93cce10b411fd2
evidence result speed buster-cc lua33 within 1.0076
evidence input lua33 ae759aa057977678
evidence result speed buster-cc musl1336 within 1.0073
evidence input musl1336 704cedacf9b758d1
evidence result speed buster-cc ctest220 within 1.0062
evidence input ctest220 0b1828ccf6750458

Compared: base `656b6944d83a206bc11fa592f68f3c77a927a0eb` with the tree `8a3c6b1951be13371e55a6f385f84924114c869f`, head `3ac0a3a22567da3e601326539ffbd043a49c73f1` with the tree `fe8e54aa81832ffaefe48c7067d21126ac8054e8`. The manifest `8d19da3a87e60f8e` has the hashes of what was compared.
evidence base 656b6944d83a206bc11fa592f68f3c77a927a0eb 8a3c6b1951be13371e55a6f385f84924114c869f
evidence head 3ac0a3a22567da3e601326539ffbd043a49c73f1 fe8e54aa81832ffaefe48c7067d21126ac8054e8
evidence program base buster-cc+0 d3d226e40a63c99f
evidence program base buster-cc+1056 306f038e920241e3
evidence program base buster-cc+1584 de16e1dea763efb1
evidence program base buster-cc+2112 b8dd61e907196a42
evidence program base buster-cc+2640 dfae778988b62544
evidence program base buster-cc+3168 7fce912665d16e1e
evidence program base buster-cc+3696 f94ecc1fd81764d6
evidence program base buster-cc+528 bf41e07a4926240c
evidence program head buster-cc+0 9c0441172badde68
evidence program head buster-cc+1056 72d8f1a194623096
evidence program head buster-cc+1584 2f5f12b88fae6280
evidence program head buster-cc+2112 0606875cd4a251d8
evidence program head buster-cc+2640 d65b30d81b2af4eb
evidence program head buster-cc+3168 93d8c6f3732894cb
evidence program head buster-cc+3696 338839675b40f93a
evidence program head buster-cc+528 d0ff018bda38a0ea
evidence end
