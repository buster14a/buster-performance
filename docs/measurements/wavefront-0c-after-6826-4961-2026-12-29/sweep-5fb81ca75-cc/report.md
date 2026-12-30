`buster-cc`, head `5fb81ca75` over its base `fd767edc3` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `dbceaa88244ea85f`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds unless marked. Short runs bound the full ratio below 1.0075 and within 0.50 percentage points of the estimate. Controls and spreads use the observed rounds only.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 0.8919 (17 rounds) | 0.8946 (17 rounds) | 0.8954 (17 rounds) | 0.8930 (17 rounds) | 0.8962 (17 rounds) | 0.8963 (17 rounds) | 0.8943 (17 rounds) | 0.8887 (17 rounds) | **0.8938** | 0.8963 | 1.0022 | 0.99% |
| shell | 0.8731 (17 rounds) | 0.8742 (17 rounds) | 0.8747 (17 rounds) | 0.8756 (17 rounds) | 0.8728 (17 rounds) | 0.8758 (15 rounds) | 0.8791 (15 rounds) | 0.8749 (19 rounds) | **0.8750** | 0.8791 | 1.0020 | 0.94% |
| lua33 | 0.7692 (15 rounds) | 0.7668 (15 rounds) | 0.7755 (15 rounds) | 0.7748 (15 rounds) | 0.7725 (15 rounds) | 0.7734 (17 rounds) | 0.7715 (17 rounds) | 0.7729 (15 rounds) | **0.7721** | 0.7755 | 1.0009 | 0.63% |
| musl1336 | 0.8625 (15 rounds) | 0.8599 (15 rounds) | 0.8681 (17 rounds) | 0.8652 (17 rounds) | 0.8613 (17 rounds) | 0.8633 (15 rounds) | 0.8668 (15 rounds) | 0.8658 (15 rounds) | **0.8641** | 0.8681 | 1.0007 | 0.79% |
| ctest220 | 0.8089 (17 rounds) | 0.8114 (19 rounds) | 0.8104 (17 rounds) | 0.8085 (19 rounds) | 0.8094 (19 rounds) | 0.8104 (17 rounds) | 0.8109 (17 rounds) | 0.8099 (17 rounds) | **0.8100** | 0.8114 | 1.0085 | 1.82% |
| raddbg | 0.9089 (15 rounds) | 0.9102 (15 rounds) | 0.9088 (15 rounds) | 0.9082 (15 rounds) | 0.9114 (15 rounds) | 0.9105 (15 rounds) | 0.9078 (15 rounds) | 0.9106 (15 rounds) | **0.9095** | 0.9114 | 1.0004 | 0.57% |
| radbin | 0.8656 (15 rounds) | 0.8626 (15 rounds) | 0.8657 (17 rounds) | 0.8627 (15 rounds) | 0.8649 (15 rounds) | 0.8647 (15 rounds) | 0.8663 (15 rounds) | 0.8597 (15 rounds) | **0.8640** | 0.8663 | 0.9998 | 1.05% |
| lnk | 0.8544 (19 rounds) | 0.8510 (15 rounds) | 0.8550 (17 rounds) | 0.8512 (15 rounds) | 0.8567 (17 rounds) | 0.8547 (15 rounds) | 0.8526 (17 rounds) | 0.8534 (17 rounds) | **0.8536** | 0.8567 | 1.0021 | 0.69% |

Within the 1% gate: the slowest placement reads 0.9114.
evidence result speed buster-cc sqlite3 within 0.8963
evidence input sqlite3 14a3058d7a4e2831
evidence result speed buster-cc shell within 0.8791
evidence input shell 3c93cce10b411fd2
evidence result speed buster-cc lua33 within 0.7755
evidence input lua33 ae759aa057977678
evidence result speed buster-cc musl1336 within 0.8681
evidence input musl1336 704cedacf9b758d1
evidence result speed buster-cc ctest220 within 0.8114
evidence input ctest220 0b1828ccf6750458
evidence result speed buster-cc raddbg within 0.9114
evidence input raddbg d2f96b15e8485a8f
evidence result speed buster-cc radbin within 0.8663
evidence input radbin a214c91250be11b5
evidence result speed buster-cc lnk within 0.8567
evidence input lnk cbbd8ebb0ad9d42b

Compared: base `fd767edc33889a274174eb001ee32b033e6c7d0d` with the tree `c3edbb36b19fb4ba233445883369e78a1d5c0a80`, head `5fb81ca7572d781fce5361e4b9059445256344bb` with the tree `3ff921ca072af788522ca4ba1e9d286a4255ad9c`. The manifest `dbceaa88244ea85f` has the hashes of what was compared.
evidence base fd767edc33889a274174eb001ee32b033e6c7d0d c3edbb36b19fb4ba233445883369e78a1d5c0a80
evidence head 5fb81ca7572d781fce5361e4b9059445256344bb 3ff921ca072af788522ca4ba1e9d286a4255ad9c
evidence program base buster-cc+0 0fb5a26d85a747f0
evidence program base buster-cc+1056 1d7a82a3c03266dd
evidence program base buster-cc+1584 b42df9a6e539420a
evidence program base buster-cc+2112 721f1a2b72f12b5f
evidence program base buster-cc+2640 f1852c1af7942e89
evidence program base buster-cc+3168 398fa8734cd96844
evidence program base buster-cc+3696 026c8fb1dba90440
evidence program base buster-cc+528 5bc5218bf98d1dc3
evidence program head buster-cc+0 bf82ab77767f290b
evidence program head buster-cc+1056 710a388fc52d5d2d
evidence program head buster-cc+1584 7ac8d281abbcc8d0
evidence program head buster-cc+2112 135c2f6be2b8c0cb
evidence program head buster-cc+2640 1878478c3f4ed91f
evidence program head buster-cc+3168 5d4321df4511ed08
evidence program head buster-cc+3696 50c670b23a5a2c51
evidence program head buster-cc+528 f61be153e8330762
evidence end
