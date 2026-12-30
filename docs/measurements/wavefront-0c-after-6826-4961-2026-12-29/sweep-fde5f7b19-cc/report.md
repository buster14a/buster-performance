`buster-cc`, head `fde5f7b19` over its base `ef7f31cd4` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `925667044ebc15a5`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds unless marked. Short runs bound the full ratio below 1.0075 and within 0.50 percentage points of the estimate. Controls and spreads use the observed rounds only.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 0.8892 (17 rounds) | 0.8943 (17 rounds) | 0.8950 (17 rounds) | 0.8941 (17 rounds) | 0.8937 (17 rounds) | 0.8985 (17 rounds) | 0.8978 (17 rounds) | 0.8945 (17 rounds) | **0.8946** | 0.8985 | 1.0007 | 0.68% |
| shell | 0.8722 (15 rounds) | 0.8741 (15 rounds) | 0.8740 (15 rounds) | 0.8761 (17 rounds) | 0.8699 (17 rounds) | 0.8748 (17 rounds) | 0.8770 (17 rounds) | 0.8739 (15 rounds) | **0.8740** | 0.8770 | 1.0025 | 0.95% |
| lua33 | 0.7711 (15 rounds) | 0.7703 (15 rounds) | 0.7757 (15 rounds) | 0.7753 (15 rounds) | 0.7718 (15 rounds) | 0.7696 (15 rounds) | 0.7756 (15 rounds) | 0.7737 (15 rounds) | **0.7729** | 0.7757 | 1.0026 | 0.98% |
| musl1336 | 0.8621 (15 rounds) | 0.8667 (15 rounds) | 0.8647 (17 rounds) | 0.8638 (15 rounds) | 0.8628 (15 rounds) | 0.8582 (15 rounds) | 0.8673 (15 rounds) | 0.8638 (15 rounds) | **0.8637** | 0.8673 | 0.9998 | 0.58% |
| ctest220 | 0.8109 (17 rounds) | 0.8094 (17 rounds) | 0.8111 (17 rounds) | 0.8103 (17 rounds) | 0.8085 (17 rounds) | 0.8090 (17 rounds) | 0.8116 (17 rounds) | 0.8093 (17 rounds) | **0.8100** | 0.8116 | 1.0090 | 1.40% |
| raddbg | 0.9098 (15 rounds) | 0.9117 (13 rounds) | 0.9087 (15 rounds) | 0.9086 (15 rounds) | 0.9106 (15 rounds) | 0.9117 (15 rounds) | 0.9072 (15 rounds) | 0.9084 (13 rounds) | **0.9096** | 0.9117 | 1.0008 | 0.62% |
| radbin | 0.8634 (19 rounds) | 0.8627 (15 rounds) | 0.8639 (17 rounds) | 0.8645 (15 rounds) | 0.8656 (15 rounds) | 0.8662 (15 rounds) | 0.8657 (15 rounds) | 0.8621 (15 rounds) | **0.8643** | 0.8662 | 1.0011 | 0.85% |
| lnk | 0.8552 (17 rounds) | 0.8480 (17 rounds) | 0.8541 (17 rounds) | 0.8533 (21 rounds) | 0.8541 (19 rounds) | 0.8583 (15 rounds) | 0.8512 (19 rounds) | 0.8506 (21 rounds) | **0.8531** | 0.8583 | 1.0027 | 2.06% |

Within the 1% gate: the slowest placement reads 0.9117.
evidence result speed buster-cc sqlite3 within 0.8985
evidence input sqlite3 14a3058d7a4e2831
evidence result speed buster-cc shell within 0.8770
evidence input shell 3c93cce10b411fd2
evidence result speed buster-cc lua33 within 0.7757
evidence input lua33 ae759aa057977678
evidence result speed buster-cc musl1336 within 0.8673
evidence input musl1336 704cedacf9b758d1
evidence result speed buster-cc ctest220 within 0.8116
evidence input ctest220 0b1828ccf6750458
evidence result speed buster-cc raddbg within 0.9117
evidence input raddbg d2f96b15e8485a8f
evidence result speed buster-cc radbin within 0.8662
evidence input radbin a214c91250be11b5
evidence result speed buster-cc lnk within 0.8583
evidence input lnk cbbd8ebb0ad9d42b

Compared: base `ef7f31cd4abc5ad3e8ae19958656be59cc1cea79` with the tree `937d3ee0c56e1b19f3991d6299384ed618b77fa5`, head `fde5f7b195629ce271c37b1840c7ed0aa09700be` with the tree `5657c4b6fa5cb2f9f1a95303caef7250f1de59de`. The manifest `925667044ebc15a5` has the hashes of what was compared.
evidence base ef7f31cd4abc5ad3e8ae19958656be59cc1cea79 937d3ee0c56e1b19f3991d6299384ed618b77fa5
evidence head fde5f7b195629ce271c37b1840c7ed0aa09700be 5657c4b6fa5cb2f9f1a95303caef7250f1de59de
evidence program base buster-cc+0 0fb5a26d85a747f0
evidence program base buster-cc+1056 1d7a82a3c03266dd
evidence program base buster-cc+1584 b42df9a6e539420a
evidence program base buster-cc+2112 721f1a2b72f12b5f
evidence program base buster-cc+2640 f1852c1af7942e89
evidence program base buster-cc+3168 398fa8734cd96844
evidence program base buster-cc+3696 026c8fb1dba90440
evidence program base buster-cc+528 5bc5218bf98d1dc3
evidence program head buster-cc+0 3ecab0b6bc6ce41c
evidence program head buster-cc+1056 74fe4009928f05d1
evidence program head buster-cc+1584 4a8bb45fedcedd19
evidence program head buster-cc+2112 009145fefef5f113
evidence program head buster-cc+2640 bc6ef3eff6c1bc45
evidence program head buster-cc+3168 80e3c00e282b511f
evidence program head buster-cc+3696 a491fb4942c29716
evidence program head buster-cc+528 54e0371b16efa13d
evidence end
