`buster-cc`, head `041f205d7` over its base `ba2f255bd` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `0bcde3d5027cb5f8`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds unless marked. Short runs bound the full ratio below 1.0075 and within 0.50 percentage points of the estimate. Controls and spreads use the observed rounds only.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 1.0036 (19 rounds) | 0.9962 (19 rounds) | 0.9993 (17 rounds) | 0.9953 (21 rounds) | 1.0010 (19 rounds) | 1.0018 (19 rounds) | 0.9987 (19 rounds) | 1.0013 (17 rounds) | **0.9997** | 1.0036 | 1.0000 | 1.45% |
| shell | 1.0040 (21 rounds) | 0.9986 (17 rounds) | 0.9989 (17 rounds) | 0.9980 (21 rounds) | 1.0010 (17 rounds) | 0.9983 (19 rounds) | 0.9992 (19 rounds) | 0.9949 (17 rounds) | **0.9991** | 1.0040 | 0.9992 | 1.32% |
| lua33 | 0.9959 (17 rounds) | 0.9992 (17 rounds) | 1.0009 (17 rounds) | 0.9944 (21 rounds) | 0.9963 (15 rounds) | 0.9951 (15 rounds) | 0.9973 (17 rounds) | 0.9970 (15 rounds) | **0.9970** | 1.0009 | 1.0008 | 0.49% |
| musl1336 | 0.9964 (21 rounds) | 0.9980 (19 rounds) | 0.9960 (17 rounds) | 1.0046 (19 rounds) | 0.9966 (17 rounds) | 0.9933 (15 rounds) | 0.9954 (19 rounds) | 1.0007 (17 rounds) | **0.9976** | 1.0046 | 1.0014 | 1.44% |
| ctest220 | 0.9869 (21 rounds) | 0.9861 (17 rounds) | 0.9898 (17 rounds) | 0.9853 (19 rounds) | 0.9835 (19 rounds) | 0.9877 (17 rounds) | 0.9872 (19 rounds) | 0.9848 (17 rounds) | **0.9864** | 0.9898 | 1.0060 | 1.23% |
| raddbg | 0.9994 (17 rounds) | 1.0000 (15 rounds) | 0.9999 (15 rounds) | 0.9973 (15 rounds) | 1.0027 (15 rounds) | 0.9981 (15 rounds) | 0.9966 (15 rounds) | 0.9995 (15 rounds) | **0.9992** | 1.0027 | 1.0001 | 0.71% |
| radbin | 0.9948 (21 rounds) | 0.9998 (23 rounds) | 0.9987 (17 rounds) | 0.9968 (19 rounds) | 0.9984 (17 rounds) | 0.9983 (15 rounds) | 0.9982 (15 rounds) | 0.9967 (15 rounds) | **0.9977** | 0.9998 | 1.0004 | 0.59% |
| lnk | 0.9873 (19 rounds) | 0.9943 (17 rounds) | 0.9927 (17 rounds) | 0.9916 (17 rounds) | 0.9965 (15 rounds) | 0.9935 (15 rounds) | 0.9947 (15 rounds) | 0.9946 (15 rounds) | **0.9932** | 0.9965 | 1.0011 | 1.05% |

Within the 1% gate: the slowest placement reads 1.0046.
evidence result speed buster-cc sqlite3 within 1.0036
evidence input sqlite3 14a3058d7a4e2831
evidence result speed buster-cc shell within 1.0040
evidence input shell 3c93cce10b411fd2
evidence result speed buster-cc lua33 within 1.0009
evidence input lua33 ae759aa057977678
evidence result speed buster-cc musl1336 within 1.0046
evidence input musl1336 704cedacf9b758d1
evidence result speed buster-cc ctest220 within 0.9898
evidence input ctest220 0b1828ccf6750458
evidence result speed buster-cc raddbg within 1.0027
evidence input raddbg d2f96b15e8485a8f
evidence result speed buster-cc radbin within 0.9998
evidence input radbin a214c91250be11b5
evidence result speed buster-cc lnk within 0.9965
evidence input lnk cbbd8ebb0ad9d42b

Compared: base `ba2f255bda68bdbb861573f66a2c4362c4cd3e50` with the tree `9f97f392f2f493ebde93990efcda4a7fe96567db`, head `041f205d73889cb189cb009c11c4de1f5402ec5f` with the tree `f06ce4e5fc926baaff0ae8fc27c2f73008a1578c`. The manifest `0bcde3d5027cb5f8` has the hashes of what was compared.
evidence base ba2f255bda68bdbb861573f66a2c4362c4cd3e50 9f97f392f2f493ebde93990efcda4a7fe96567db
evidence head 041f205d73889cb189cb009c11c4de1f5402ec5f f06ce4e5fc926baaff0ae8fc27c2f73008a1578c
evidence program base buster-cc+0 72a21bf9e90ac184
evidence program base buster-cc+1056 fd335200c1d3ba60
evidence program base buster-cc+1584 6a972065514c221d
evidence program base buster-cc+2112 468cf1d01bb6a2a1
evidence program base buster-cc+2640 372e2a6276f2832a
evidence program base buster-cc+3168 96e9127e8e28cdb1
evidence program base buster-cc+3696 f464b0f8ae659337
evidence program base buster-cc+528 7f6588bd62ebed73
evidence program head buster-cc+0 b63008c3e74f0b26
evidence program head buster-cc+1056 b1ebf8946ebcbc18
evidence program head buster-cc+1584 f641edb3e5571638
evidence program head buster-cc+2112 fe92c06761e92b1c
evidence program head buster-cc+2640 aa1b71df2f7a385f
evidence program head buster-cc+3168 6b8e6f84a9b720ac
evidence program head buster-cc+3696 57a091349e1d11bb
evidence program head buster-cc+528 6d77a88d7d1aaf20
evidence end
