`buster-opt -O2`, head `9abcd404c` over its base `4f3f37c27` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `8d50b450355d9906`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds unless marked. Short runs bound the full ratio below 1.0075 and within 0.50 percentage points of the estimate. Controls and spreads use the observed rounds only.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 1.0010 (17 rounds) | 0.9994 (17 rounds) | 1.0002 (15 rounds) | 1.0024 (15 rounds) | 0.9982 (15 rounds) | 0.9996 (15 rounds) | 0.9967 (15 rounds) | 0.9990 (15 rounds) | **0.9996** | 1.0024 | 0.9996 | 1.20% |
| shell | 0.9998 (17 rounds) | 1.0013 (15 rounds) | 1.0001 (21 rounds) | 0.9988 (15 rounds) | 0.9999 (15 rounds) | 0.9993 (15 rounds) | 0.9986 (15 rounds) | 0.9987 (17 rounds) | **0.9996** | 1.0013 | 1.0003 | 0.75% |
| lua33 | 1.0001 (15 rounds) | 1.0001 (15 rounds) | 1.0020 (15 rounds) | 0.9984 (15 rounds) | 0.9907 (15 rounds) | 1.0031 (15 rounds) | 0.9972 (15 rounds) | 1.0024 (15 rounds) | **0.9992** | 1.0031 | 1.0024 | 1.94% |
| musl1336 | 1.0003 (17 rounds) | 1.0006 (17 rounds) | 0.9899 (17 rounds) | 1.0018 (15 rounds) | 0.9999 (17 rounds) | 1.0013 (19 rounds) | 0.9972 (17 rounds) | 1.0010 (first 1.0154) | **0.9990** | 1.0018 | 1.0024 | 4.03% |
| ctest220 | 1.0026 (19 rounds) | 0.9982 (19 rounds) | 0.9973 (19 rounds) | 0.9998 (19 rounds) | 1.0020 (17 rounds) | 0.9999 (19 rounds) | 0.9992 (19 rounds) | 1.0019 (19 rounds) | **1.0001** | 1.0026 | 1.0004 | 1.36% |
| raddbg | 0.9973 (15 rounds) | 1.0006 (17 rounds) | 1.0002 (15 rounds) | 1.0003 (17 rounds) | 0.9993 (17 rounds) | 1.0008 (15 rounds) | 1.0001 (15 rounds) | 0.9998 (17 rounds) | **0.9998** | 1.0008 | 1.0014 | 0.69% |
| radbin | 1.0013 (15 rounds) | 1.0002 (17 rounds) | 0.9993 (15 rounds) | 0.9992 (15 rounds) | 0.9991 (21 rounds) | 0.9994 (17 rounds) | 0.9995 (17 rounds) | 1.0012 (17 rounds) | **0.9999** | 1.0013 | 1.0020 | 0.91% |
| lnk | 1.0004 (17 rounds) | 0.9998 (15 rounds) | 1.0008 (15 rounds) | 0.9989 (19 rounds) | 0.9998 (15 rounds) | 1.0007 (15 rounds) | 0.9985 (15 rounds) | 0.9995 (15 rounds) | **0.9998** | 1.0008 | 1.0005 | 0.65% |

Timed again with twice the copies:

| cell | ratio | main again | main copies' spread |
| --- | --- | --- | --- |
| musl1336 at p3696 | 1.0010 | 0.9982 | 0.92% |

Within the 1% gate: the slowest placement reads 1.0031.
evidence result speed buster-opt sqlite3 within 1.0024
evidence input sqlite3 14a3058d7a4e2831
evidence result speed buster-opt shell within 1.0013
evidence input shell 3c93cce10b411fd2
evidence result speed buster-opt lua33 within 1.0031
evidence input lua33 ae759aa057977678
evidence result speed buster-opt musl1336 within 1.0018
evidence input musl1336 704cedacf9b758d1
evidence result speed buster-opt ctest220 within 1.0026
evidence input ctest220 0b1828ccf6750458
evidence result speed buster-opt raddbg within 1.0008
evidence input raddbg d2f96b15e8485a8f
evidence result speed buster-opt radbin within 1.0013
evidence input radbin a214c91250be11b5
evidence result speed buster-opt lnk within 1.0008
evidence input lnk cbbd8ebb0ad9d42b

Compared: base `4f3f37c276507f7566ebd900566d800da129f75e` with the tree `6ec032bc753567fc5e8c2638a4b49b6fa60a6801`, head `9abcd404c16b635becf2bee9d4152e303abc7bf5` with the tree `9d2ab305f0fd83c7dd811aba5c3bbd72e7e94af5`. The manifest `8d50b450355d9906` has the hashes of what was compared.
evidence base 4f3f37c276507f7566ebd900566d800da129f75e 6ec032bc753567fc5e8c2638a4b49b6fa60a6801
evidence head 9abcd404c16b635becf2bee9d4152e303abc7bf5 9d2ab305f0fd83c7dd811aba5c3bbd72e7e94af5
evidence program base buster-opt+0 451fb02632e91d45
evidence program base buster-opt+1056 db3460cc16867d74
evidence program base buster-opt+1584 bf1ae5ff14cc0e9f
evidence program base buster-opt+2112 04972bd29af3162d
evidence program base buster-opt+2640 c9ad399e62ce9768
evidence program base buster-opt+3168 3976cfeb1bc122ac
evidence program base buster-opt+3696 fc1abd41bcccb688
evidence program base buster-opt+528 34803daf571da6e0
evidence program head buster-opt+0 451fb02632e91d45
evidence program head buster-opt+1056 db3460cc16867d74
evidence program head buster-opt+1584 bf1ae5ff14cc0e9f
evidence program head buster-opt+2112 04972bd29af3162d
evidence program head buster-opt+2640 c9ad399e62ce9768
evidence program head buster-opt+3168 3976cfeb1bc122ac
evidence program head buster-opt+3696 fc1abd41bcccb688
evidence program head buster-opt+528 34803daf571da6e0
evidence end
