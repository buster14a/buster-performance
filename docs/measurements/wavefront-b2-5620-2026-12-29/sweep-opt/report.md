`buster-opt -O2`, head `f0e8cca90` over its base `5f20a9ca3` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `6f8cabe0b475f9a9`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds unless marked. Short runs bound the full ratio below 1.0075 and within 0.50 percentage points of the estimate. Controls and spreads use the observed rounds only.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 0.9932 (17 rounds) | 0.9866 (15 rounds) | 0.9930 (15 rounds) | 0.9910 (15 rounds) | 0.9919 (15 rounds) | 0.9863 (17 rounds) | 0.9861 (17 rounds) | 0.9863 (15 rounds) | **0.9893** | 0.9932 | 0.9997 | 0.67% |
| shell | 0.9898 (15 rounds) | 0.9887 (17 rounds) | 0.9939 (15 rounds) | 0.9915 (15 rounds) | 0.9921 (15 rounds) | 0.9866 (15 rounds) | 0.9927 (19 rounds) | 0.9945 (15 rounds) | **0.9912** | 0.9945 | 0.9995 | 0.43% |
| lua33 | 0.9908 (15 rounds) | 0.9923 (17 rounds) | 0.9987 (15 rounds) | 0.9930 (15 rounds) | 0.9946 (17 rounds) | 0.9961 (15 rounds) | 0.9963 (17 rounds) | 0.9927 (15 rounds) | **0.9943** | 0.9987 | 1.0001 | 0.48% |
| musl1336 | 0.9934 (17 rounds) | 0.9961 (17 rounds) | 0.9980 (17 rounds) | 1.0004 (17 rounds) | 1.0001 (17 rounds) | 0.9975 (17 rounds) | 1.0006 (17 rounds) | 1.0085 | **0.9993** | 1.0085 | 0.9988 | 1.25% |
| ctest220 | 0.9950 (21 rounds) | 0.9946 (21 rounds) | 0.9947 (19 rounds) | 0.9892 (19 rounds) | 0.9957 (19 rounds) | 0.9926 (19 rounds) | 0.9965 (21 rounds) | 0.9955 (19 rounds) | **0.9942** | 0.9965 | 1.0023 | 1.00% |
| raddbg | 0.9794 (15 rounds) | 0.9782 (17 rounds) | 0.9800 (13 rounds) | 0.9783 (15 rounds) | 0.9767 (15 rounds) | 0.9758 (15 rounds) | 0.9799 (17 rounds) | 0.9759 (17 rounds) | **0.9780** | 0.9800 | 1.0004 | 1.03% |
| radbin | 0.9838 (19 rounds) | 0.9944 (21 rounds) | 0.9902 (15 rounds) | 0.9937 (15 rounds) | 0.9927 (15 rounds) | 0.9901 (15 rounds) | 0.9907 (15 rounds) | 0.9902 (17 rounds) | **0.9907** | 0.9944 | 1.0004 | 0.51% |
| lnk | 0.9845 (15 rounds) | 0.9869 (15 rounds) | 0.9923 (15 rounds) | 0.9883 (15 rounds) | 0.9889 (13 rounds) | 0.9837 (17 rounds) | 0.9909 (15 rounds) | 0.9867 (13 rounds) | **0.9878** | 0.9923 | 1.0007 | 0.54% |

Within the 1% gate: the slowest placement reads 1.0085.
evidence result speed buster-opt sqlite3 within 0.9932
evidence input sqlite3 14a3058d7a4e2831
evidence result speed buster-opt shell within 0.9945
evidence input shell 3c93cce10b411fd2
evidence result speed buster-opt lua33 within 0.9987
evidence input lua33 ae759aa057977678
evidence result speed buster-opt musl1336 within 1.0085
evidence input musl1336 704cedacf9b758d1
evidence result speed buster-opt ctest220 within 0.9965
evidence input ctest220 0b1828ccf6750458
evidence result speed buster-opt raddbg within 0.9800
evidence input raddbg d2f96b15e8485a8f
evidence result speed buster-opt radbin within 0.9944
evidence input radbin a214c91250be11b5
evidence result speed buster-opt lnk within 0.9923
evidence input lnk cbbd8ebb0ad9d42b

Compared: base `5f20a9ca3cab589e975789365f0025d2b348b990` with the tree `ed3b2865741dfb98eee9dc79e20a92f699c65b6c`, head `f0e8cca905381e3d7f98c14076926ee4d6da72a9` with the tree `057fc9c39156cda66d9cd29a0e615d5ee095618c`. The manifest `6f8cabe0b475f9a9` has the hashes of what was compared.
evidence base 5f20a9ca3cab589e975789365f0025d2b348b990 ed3b2865741dfb98eee9dc79e20a92f699c65b6c
evidence head f0e8cca905381e3d7f98c14076926ee4d6da72a9 057fc9c39156cda66d9cd29a0e615d5ee095618c
evidence program base buster-opt+0 0066b0e6db4240c8
evidence program base buster-opt+1056 a7eb3af08d02fcc8
evidence program base buster-opt+1584 c2ac3c1d72b7d948
evidence program base buster-opt+2112 5a545a471ec7b5d0
evidence program base buster-opt+2640 ee9c58f022a4e1d0
evidence program base buster-opt+3168 90b7bc09541d5b03
evidence program base buster-opt+3696 0f42e1d941882325
evidence program base buster-opt+528 d9cf305c62828aa0
evidence program head buster-opt+0 17a56b5614cedfe1
evidence program head buster-opt+1056 855420842e150d11
evidence program head buster-opt+1584 0dfefa02b21550d2
evidence program head buster-opt+2112 ae9dedf92980d18d
evidence program head buster-opt+2640 113481923b10f04b
evidence program head buster-opt+3168 5c47b1ae06518972
evidence program head buster-opt+3696 7127a9a8a6484329
evidence program head buster-opt+528 6f0dd9e35c654636
evidence end
