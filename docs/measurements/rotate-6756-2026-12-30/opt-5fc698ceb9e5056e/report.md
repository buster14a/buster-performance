`buster-opt -O2`, head `a975291aa` over its base `c7289836d` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `5fc698ceb9e5056e`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds unless marked. Short runs bound the full ratio below 1.0075 and within 0.50 percentage points of the estimate. Controls and spreads use the observed rounds only.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 1.0022 (15 rounds) | 0.9958 (15 rounds) | 0.9988 (15 rounds) | 1.0014 (15 rounds) | 1.0021 (15 rounds) | 1.0012 (13 rounds) | 0.9986 (15 rounds) | 1.0037 (15 rounds) | **1.0005** | 1.0037 | 1.0007 | 0.79% |
| shell | 0.9999 (15 rounds) | 1.0011 (15 rounds) | 0.9965 (17 rounds) | 1.0056 (19 rounds) | 1.0015 (15 rounds) | 1.0005 (15 rounds) | 1.0005 (15 rounds) | 1.0056 (19 rounds) | **1.0014** | 1.0056 | 0.9999 | 0.67% |
| lua33 | 0.9984 (15 rounds) | 0.9998 (15 rounds) | 1.0005 (15 rounds) | 0.9989 (15 rounds) | 0.9990 (15 rounds) | 1.0014 (15 rounds) | 1.0043 (17 rounds) | 1.0020 (15 rounds) | **1.0005** | 1.0043 | 0.9988 | 0.75% |
| musl1336 | 1.0046 (19 rounds) | 0.9992 (17 rounds) | 1.0032 (17 rounds) | 0.9998 (15 rounds) | 1.0011 (17 rounds) | 0.9971 (15 rounds) | 1.0062 (21 rounds) | 1.0040 (17 rounds) | **1.0019** | 1.0062 | 1.0002 | 1.30% |
| ctest220 | 0.9987 (17 rounds) | 0.9988 (19 rounds) | 1.0007 (17 rounds) | 1.0017 (19 rounds) | 1.0023 (19 rounds) | 1.0015 (17 rounds) | 0.9989 (17 rounds) | 1.0047 (21 rounds) | **1.0009** | 1.0047 | 0.9997 | 1.02% |

Within the 1% gate: the slowest placement reads 1.0062.
evidence result speed buster-opt sqlite3 within 1.0037
evidence input sqlite3 14a3058d7a4e2831
evidence result speed buster-opt shell within 1.0056
evidence input shell 3c93cce10b411fd2
evidence result speed buster-opt lua33 within 1.0043
evidence input lua33 ae759aa057977678
evidence result speed buster-opt musl1336 within 1.0062
evidence input musl1336 704cedacf9b758d1
evidence result speed buster-opt ctest220 within 1.0047
evidence input ctest220 0b1828ccf6750458

Compared: base `c7289836d48750e1e4cf15cc974d41a0ed3988ac` with the tree `d3284aebd7cee70745b35614482f2fdf86a88138`, head `a975291aa148234577fe2793a3c6efcc61d3974a` with the tree `23a67060f7799929ef346d8e8e5fa173f9083ec3`. The manifest `5fc698ceb9e5056e` has the hashes of what was compared.
evidence base c7289836d48750e1e4cf15cc974d41a0ed3988ac d3284aebd7cee70745b35614482f2fdf86a88138
evidence head a975291aa148234577fe2793a3c6efcc61d3974a 23a67060f7799929ef346d8e8e5fa173f9083ec3
evidence program base buster-opt+0 b22650c0bf329236
evidence program base buster-opt+1056 75b8d2c1a3bef01f
evidence program base buster-opt+1584 3229d3e84ccca32a
evidence program base buster-opt+2112 07f210bc1ba246d8
evidence program base buster-opt+2640 a550bf8780f128a6
evidence program base buster-opt+3168 bbeabf0727e4ba9f
evidence program base buster-opt+3696 fcb8f92f8e535c40
evidence program base buster-opt+528 e6ade862893f230e
evidence program head buster-opt+0 5ff759a98c9f47f9
evidence program head buster-opt+1056 07628c2df844a918
evidence program head buster-opt+1584 c3bf7d104dbe83d4
evidence program head buster-opt+2112 042b167b646df613
evidence program head buster-opt+2640 85b7bfad886d7ee3
evidence program head buster-opt+3168 b4aaaa27976ebef7
evidence program head buster-opt+3696 17ef461e817d7e57
evidence program head buster-opt+528 46319aee8c1cd8cf
evidence end
