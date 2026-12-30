`buster-opt -O2`, head `82724c2a9` over its base `5314f69e8` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `320679722ccf2fc7`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds unless marked. Short runs bound the full ratio below 1.0075 and within 0.50 percentage points of the estimate. Controls and spreads use the observed rounds only.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 0.9997 (15 rounds) | 0.9989 (15 rounds) | 0.9962 (15 rounds) | 1.0061 (17 rounds) | 1.0003 (15 rounds) | 1.0009 (17 rounds) | 0.9993 (15 rounds) | 0.9958 (15 rounds) | **0.9996** | 1.0061 | 1.0003 | 0.81% |
| shell | 1.0005 (15 rounds) | 0.9987 (15 rounds) | 0.9975 (15 rounds) | 1.0001 (15 rounds) | 0.9995 (15 rounds) | 1.0007 (21 rounds) | 0.9985 (15 rounds) | 0.9988 (15 rounds) | **0.9993** | 1.0007 | 1.0010 | 1.18% |
| lua33 | 0.9989 (15 rounds) | 0.9987 (15 rounds) | 1.0001 (15 rounds) | 1.0004 (15 rounds) | 1.0018 (15 rounds) | 0.9952 (17 rounds) | 1.0010 (15 rounds) | 1.0005 (15 rounds) | **0.9996** | 1.0018 | 1.0007 | 0.87% |
| musl1336 | 0.9937 (15 rounds) | 0.9972 (17 rounds) | 0.9993 (17 rounds) | 0.9997 (17 rounds) | 0.9981 (17 rounds) | 0.9999 (17 rounds) | 0.9989 (15 rounds) | 0.9987 (17 rounds) | **0.9982** | 0.9999 | 0.9980 | 1.52% |
| ctest220 | 0.9990 (19 rounds) | 1.0015 (19 rounds) | 0.9997 (17 rounds) | 1.0009 (19 rounds) | 0.9997 (17 rounds) | 1.0021 (21 rounds) | 0.9994 (19 rounds) | 0.9986 (19 rounds) | **1.0001** | 1.0021 | 1.0011 | 0.81% |
| raddbg | 1.0008 (17 rounds) | 0.9995 (15 rounds) | 1.0000 (15 rounds) | 0.9993 (15 rounds) | 1.0005 (17 rounds) | 1.0015 (15 rounds) | 0.9977 (15 rounds) | 1.0001 (15 rounds) | **0.9999** | 1.0015 | 1.0014 | 0.83% |
| radbin | 1.0008 (17 rounds) | 1.0012 (17 rounds) | 1.0033 (17 rounds) | 1.0005 (17 rounds) | 1.0012 (21 rounds) | 1.0011 (19 rounds) | 0.9996 (17 rounds) | 0.9993 (15 rounds) | **1.0009** | 1.0033 | 1.0006 | 1.14% |
| lnk | 0.9987 (17 rounds) | 0.9998 (15 rounds) | 1.0016 (17 rounds) | 1.0014 (17 rounds) | 1.0008 (17 rounds) | 1.0014 (17 rounds) | 1.0015 (15 rounds) | 1.0006 (15 rounds) | **1.0007** | 1.0016 | 0.9997 | 0.58% |

Within the 1% gate: the slowest placement reads 1.0061.
evidence result speed buster-opt sqlite3 within 1.0061
evidence input sqlite3 14a3058d7a4e2831
evidence result speed buster-opt shell within 1.0007
evidence input shell 3c93cce10b411fd2
evidence result speed buster-opt lua33 within 1.0018
evidence input lua33 ae759aa057977678
evidence result speed buster-opt musl1336 within 0.9999
evidence input musl1336 704cedacf9b758d1
evidence result speed buster-opt ctest220 within 1.0021
evidence input ctest220 0b1828ccf6750458
evidence result speed buster-opt raddbg within 1.0015
evidence input raddbg d2f96b15e8485a8f
evidence result speed buster-opt radbin within 1.0033
evidence input radbin a214c91250be11b5
evidence result speed buster-opt lnk within 1.0016
evidence input lnk cbbd8ebb0ad9d42b

Compared: base `5314f69e880d337dabe4587f6babb21209ba233b` with the tree `09534e187b9b82911f5ff715c6343cde2e5516bc`, head `82724c2a9959d97ac94555dfcbce5bd6f2abdc39` with the tree `cfc40d00c1196ae712a836a1bbcdee0dd994d439`. The manifest `320679722ccf2fc7` has the hashes of what was compared.
evidence base 5314f69e880d337dabe4587f6babb21209ba233b 09534e187b9b82911f5ff715c6343cde2e5516bc
evidence head 82724c2a9959d97ac94555dfcbce5bd6f2abdc39 cfc40d00c1196ae712a836a1bbcdee0dd994d439
evidence program base buster-opt+0 57e6bd3a2a8f66fd
evidence program base buster-opt+1056 7459cdf51eaed55d
evidence program base buster-opt+1584 a6666e28239c6639
evidence program base buster-opt+2112 9db615b8ebf99715
evidence program base buster-opt+2640 d46bd122785be58e
evidence program base buster-opt+3168 692ca96154551289
evidence program base buster-opt+3696 f7d617271e64a73c
evidence program base buster-opt+528 4349a859079f682e
evidence program head buster-opt+0 0c36e9e1a050d7a0
evidence program head buster-opt+1056 9a5f4a19cd9bda50
evidence program head buster-opt+1584 8210e0da18e0ce08
evidence program head buster-opt+2112 a9fee0928849a98b
evidence program head buster-opt+2640 b03b09764f139b49
evidence program head buster-opt+3168 1ca2dbc1d52daecd
evidence program head buster-opt+3696 0334113ecf043c09
evidence program head buster-opt+528 eb8908083540f5b5
evidence end
