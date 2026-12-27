`buster-wf-opt -O2`, head `04e3a3acf` over its base `d4857bbeb` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `51ec4f224d99be88`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds unless marked. Short runs bound the full ratio below 1.0075 and within 0.50 percentage points of the estimate. Controls and spreads use the observed rounds only.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 0.9810 | 0.9835 | 0.9806 | 0.9788 | 0.9754 | 0.9808 | 0.9805 | 0.9762 | **0.9796** | 0.9835 | 0.9999 | 0.66% |
| shell | 0.9849 | 0.9885 | 0.9846 | 0.9835 | 0.9818 | 0.9859 | 0.9829 | 0.9795 | **0.9839** | 0.9885 | 0.9994 | 1.04% |
| lua33 | 0.9911 | 0.9918 | 0.9924 | 0.9898 | 0.9915 | 0.9963 | 0.9891 | 0.9935 | **0.9919** | 0.9963 | 1.0000 | 0.55% |
| musl1336 | 0.9967 | 0.9940 | 0.9991 | 0.9883 | 0.9856 | 0.9961 | 0.9906 | 0.9932 | **0.9929** | 0.9991 | 1.0006 | 1.36% |
| ctest220 | 1.0023 | 0.9881 | 0.9868 | 1.0001 | 1.0038 | 0.9960 | 0.9939 | 1.0018 | **0.9966** | 1.0038 | 1.0007 | 1.51% |
| raddbg | 0.9944 | 0.9964 | 1.0027 | 0.9973 | 0.9930 | 0.9984 | 0.9983 | 0.9923 | **0.9966** | 1.0027 | 1.0000 | 0.47% |
| radbin | 0.9940 | 0.9986 | 1.0014 | 0.9961 | 0.9908 | 1.0007 | 1.0035 | 0.9928 | **0.9972** | 1.0035 | 1.0006 | 1.01% |
| lnk | 0.9932 | 0.9994 | 1.0014 | 0.9977 | 0.9924 | 0.9989 | 0.9999 | 0.9930 | **0.9970** | 1.0014 | 0.9994 | 0.49% |

Within the 1% gate: the slowest placement reads 1.0038.
evidence result speed buster-wf-opt sqlite3 within 0.9835
evidence input sqlite3 14a3058d7a4e2831
evidence result speed buster-wf-opt shell within 0.9885
evidence input shell 3c93cce10b411fd2
evidence result speed buster-wf-opt lua33 within 0.9963
evidence input lua33 ae759aa057977678
evidence result speed buster-wf-opt musl1336 within 0.9991
evidence input musl1336 704cedacf9b758d1
evidence result speed buster-wf-opt ctest220 within 1.0038
evidence input ctest220 0b1828ccf6750458
evidence result speed buster-wf-opt raddbg within 1.0027
evidence input raddbg d2f96b15e8485a8f
evidence result speed buster-wf-opt radbin within 1.0035
evidence input radbin a214c91250be11b5
evidence result speed buster-wf-opt lnk within 1.0014
evidence input lnk cbbd8ebb0ad9d42b
