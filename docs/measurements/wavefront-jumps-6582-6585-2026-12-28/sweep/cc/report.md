`buster-cc`, head `2702e2b9a` over its base `100934651` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `83963ddd3ffdedab`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds unless marked. Short runs bound the full ratio below 1.0075 and within 0.50 percentage points of the estimate. Controls and spreads use the observed rounds only.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 1.0053 (21 rounds) | 1.0062 (19 rounds) | 1.0032 (19 rounds) | 1.0042 (17 rounds) | 1.0085 | 1.0047 (17 rounds) | 1.0081 | 1.0034 (17 rounds) | **1.0055** | 1.0085 | 0.9993 | 0.53% |
| shell | 1.0040 (21 rounds) | 1.0041 (17 rounds) | 1.0018 (17 rounds) | 1.0059 (19 rounds) | 1.0029 (17 rounds) | 1.0031 (17 rounds) | 0.9996 (17 rounds) | 0.9997 (15 rounds) | **1.0026** | 1.0059 | 1.0028 | 1.27% |
| lua33 | 1.0045 (19 rounds) | 1.0011 (15 rounds) | 1.0003 (15 rounds) | 1.0031 (15 rounds) | 1.0021 (15 rounds) | 1.0063 (21 rounds) | 0.9998 (17 rounds) | 0.9999 (15 rounds) | **1.0021** | 1.0063 | 1.0017 | 0.74% |
| musl1336 | 0.9996 (17 rounds) | 1.0020 (17 rounds) | 1.0025 (17 rounds) | 1.0005 (15 rounds) | 1.0017 (17 rounds) | 1.0023 (15 rounds) | 1.0031 (19 rounds) | 0.9984 (17 rounds) | **1.0013** | 1.0031 | 0.9995 | 0.82% |
| ctest220 | 1.0067 (23 rounds) | 1.0019 (19 rounds) | 1.0012 (17 rounds) | 1.0049 (21 rounds) | 1.0038 (19 rounds) | 1.0039 (23 rounds) | 1.0039 (21 rounds) | 1.0018 (19 rounds) | **1.0035** | 1.0067 | 1.0053 | 0.97% |
| raddbg | 1.0008 (15 rounds) | 1.0011 (15 rounds) | 1.0010 (15 rounds) | 1.0055 (21 rounds) | 1.0017 (15 rounds) | 1.0002 (15 rounds) | 1.0016 (15 rounds) | 1.0035 (15 rounds) | **1.0019** | 1.0055 | 1.0014 | 1.76% |
| radbin | 1.0040 (19 rounds) | 1.0031 (17 rounds) | 1.0039 (17 rounds) | 1.0054 (23 rounds) | 1.0022 (15 rounds) | 1.0053 (19 rounds) | 1.0026 (17 rounds) | 1.0028 (17 rounds) | **1.0037** | 1.0054 | 0.9995 | 0.80% |
| lnk | 1.0052 (19 rounds) | 1.0056 (21 rounds) | 1.0032 (15 rounds) | 1.0045 (17 rounds) | 1.0032 (19 rounds) | 1.0045 (17 rounds) | 1.0072 (23 rounds) | 1.0033 (17 rounds) | **1.0046** | 1.0072 | 1.0004 | 0.51% |

Within the 1% gate: the slowest placement reads 1.0085.
evidence result speed buster-cc sqlite3 within 1.0085
evidence input sqlite3 14a3058d7a4e2831
evidence result speed buster-cc shell within 1.0059
evidence input shell 3c93cce10b411fd2
evidence result speed buster-cc lua33 within 1.0063
evidence input lua33 ae759aa057977678
evidence result speed buster-cc musl1336 within 1.0031
evidence input musl1336 704cedacf9b758d1
evidence result speed buster-cc ctest220 within 1.0067
evidence input ctest220 0b1828ccf6750458
evidence result speed buster-cc raddbg within 1.0055
evidence input raddbg d2f96b15e8485a8f
evidence result speed buster-cc radbin within 1.0054
evidence input radbin a214c91250be11b5
evidence result speed buster-cc lnk within 1.0072
evidence input lnk cbbd8ebb0ad9d42b

Compared: base `100934651f685136b7fdc3593431f3b2d56f5768` with the tree `49e5c815f09e908d57915309e8b2e89ae9691946`, head `2702e2b9a6bc69fe68cee5521e3070c0fcb6c6a0` with the tree `a87fcec1193be05fef8b0074ba11ce994b17516f`. The manifest `83963ddd3ffdedab` has the hashes of what was compared.
evidence base 100934651f685136b7fdc3593431f3b2d56f5768 49e5c815f09e908d57915309e8b2e89ae9691946
evidence head 2702e2b9a6bc69fe68cee5521e3070c0fcb6c6a0 a87fcec1193be05fef8b0074ba11ce994b17516f
evidence program base buster-cc+0 cd94cc9d1ad98e0d
evidence program base buster-cc+1056 00b4d685d6154118
evidence program base buster-cc+1584 959b52776cc9f757
evidence program base buster-cc+2112 4e1d48514a2370ce
evidence program base buster-cc+2640 4c8bd2f2afe4cffd
evidence program base buster-cc+3168 a8f73a71a208513a
evidence program base buster-cc+3696 c57414fd87eeed64
evidence program base buster-cc+528 081834564b4fb8dd
evidence program head buster-cc+0 27402e21fbfa503c
evidence program head buster-cc+1056 c7516bdf26f9ee0a
evidence program head buster-cc+1584 b0c48c2f79b0a5f0
evidence program head buster-cc+2112 eaeebdfb3b3c96c4
evidence program head buster-cc+2640 ad16e2453b067639
evidence program head buster-cc+3168 82ecf0c42c73e3c3
evidence program head buster-cc+3696 b480f9786cd18a1b
evidence program head buster-cc+528 6e7b64a9382838ad
evidence end
