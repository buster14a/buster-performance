`buster-opt -O2`, head `c33ce4333` over its base `44984253b` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `5d2cec78acd09d7b`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds unless marked. Short runs bound the full ratio below 1.0075 and within 0.50 percentage points of the estimate. Controls and spreads use the observed rounds only.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 0.9750 (23 rounds) | 0.9740 (15 rounds) | 0.9758 (17 rounds) | 0.9787 (17 rounds) | 0.9771 (13 rounds) | 0.9754 (15 rounds) | 0.9749 (13 rounds) | 0.9750 (15 rounds) | **0.9757** | 0.9787 | 1.0003 | 0.57% |
| shell | 0.9804 (15 rounds) | 0.9783 (17 rounds) | 0.9775 (17 rounds) | 0.9799 (15 rounds) | 0.9802 (15 rounds) | 0.9767 (15 rounds) | 0.9773 (15 rounds) | 0.9781 (13 rounds) | **0.9786** | 0.9804 | 0.9992 | 0.87% |
| lua33 | 0.9875 (15 rounds) | 0.9879 (15 rounds) | 0.9864 (15 rounds) | 0.9867 (15 rounds) | 0.9902 (13 rounds) | 0.9905 (15 rounds) | 0.9866 (15 rounds) | 0.9881 (13 rounds) | **0.9880** | 0.9905 | 0.9999 | 0.72% |
| musl1336 | 0.9939 (17 rounds) | 0.9894 (19 rounds) | 0.9891 (17 rounds) | 0.9944 (17 rounds) | 0.9972 (17 rounds) | 0.9983 (17 rounds) | 0.9951 (19 rounds) | 0.9990 (17 rounds) | **0.9946** | 0.9990 | 0.9995 | 1.11% |
| ctest220 | 0.9942 (17 rounds) | 0.9948 (19 rounds) | 0.9887 (17 rounds) | 0.9952 (17 rounds) | 0.9961 (19 rounds) | 0.9920 (19 rounds) | 0.9935 (19 rounds) | 0.9885 (19 rounds) | **0.9929** | 0.9961 | 1.0000 | 0.61% |
| raddbg | 0.9834 (15 rounds) | 0.9831 (15 rounds) | 0.9826 (15 rounds) | 0.9812 (15 rounds) | 0.9833 (15 rounds) | 0.9796 (17 rounds) | 0.9819 (15 rounds) | 0.9802 (17 rounds) | **0.9819** | 0.9834 | 0.9998 | 0.49% |
| radbin | 0.9802 (15 rounds) | 0.9778 (15 rounds) | 0.9836 (23 rounds) | 0.9823 (15 rounds) | 0.9794 (23 rounds) | 0.9783 (19 rounds) | 0.9788 (15 rounds) | 0.9807 (15 rounds) | **0.9802** | 0.9836 | 1.0005 | 0.58% |
| lnk | 0.9796 (15 rounds) | 0.9760 (17 rounds) | 0.9803 (23 rounds) | 0.9813 (15 rounds) | 0.9818 (15 rounds) | 0.9785 (17 rounds) | 0.9795 (13 rounds) | 0.9771 (15 rounds) | **0.9793** | 0.9818 | 0.9994 | 0.74% |

Within the 1% gate: the slowest placement reads 0.9990.
evidence result speed buster-opt sqlite3 within 0.9787
evidence input sqlite3 14a3058d7a4e2831
evidence result speed buster-opt shell within 0.9804
evidence input shell 3c93cce10b411fd2
evidence result speed buster-opt lua33 within 0.9905
evidence input lua33 ae759aa057977678
evidence result speed buster-opt musl1336 within 0.9990
evidence input musl1336 704cedacf9b758d1
evidence result speed buster-opt ctest220 within 0.9961
evidence input ctest220 0b1828ccf6750458
evidence result speed buster-opt raddbg within 0.9834
evidence input raddbg d2f96b15e8485a8f
evidence result speed buster-opt radbin within 0.9836
evidence input radbin a214c91250be11b5
evidence result speed buster-opt lnk within 0.9818
evidence input lnk cbbd8ebb0ad9d42b

Compared: base `44984253b78fc8c52df1d770e010955903999858` with the tree `0413da480d46049b1fbdde23e3a4531d470b95b9`, head `c33ce43333341ccb471ef68c267d802968b35ec0` with the tree `c688206ea9bb4611fffd052781365911fb56bc14`. The manifest `5d2cec78acd09d7b` has the hashes of what was compared.
evidence base 44984253b78fc8c52df1d770e010955903999858 0413da480d46049b1fbdde23e3a4531d470b95b9
evidence head c33ce43333341ccb471ef68c267d802968b35ec0 c688206ea9bb4611fffd052781365911fb56bc14
evidence program base buster-opt+0 546ace1f3d9193e4
evidence program base buster-opt+1056 102c9d8fe4a8ebe7
evidence program base buster-opt+1584 25255e9260f3e46e
evidence program base buster-opt+2112 d7362fb1fac6ff0a
evidence program base buster-opt+2640 1bfafd55c080478d
evidence program base buster-opt+3168 9704200e80f8ff42
evidence program base buster-opt+3696 c5cb899debbe2bfb
evidence program base buster-opt+528 7d9d4129865dc1af
evidence program head buster-opt+0 394876bb9f854da7
evidence program head buster-opt+1056 a9cbdc3e28609c9f
evidence program head buster-opt+1584 30cb45b07aff4da9
evidence program head buster-opt+2112 2332a147d41a9cb2
evidence program head buster-opt+2640 a49069eb7177d68a
evidence program head buster-opt+3168 be5bffe4e50a6bb1
evidence program head buster-opt+3696 63959e8c4f32d360
evidence program head buster-opt+528 852b176206cfb38a
evidence end
