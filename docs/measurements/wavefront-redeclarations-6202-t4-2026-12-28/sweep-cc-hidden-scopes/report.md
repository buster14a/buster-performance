`buster-cc`, head `e40b33c73` over its base `5752ce0ab` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `14a74b8cccdf3e43`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds unless marked. Short runs bound the full ratio below 1.0075 and within 0.50 percentage points of the estimate. Controls and spreads use the observed rounds only.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 1.0007 (15 rounds) | 1.0050 (19 rounds) | 1.0001 (17 rounds) | 1.0005 (15 rounds) | 1.0012 (15 rounds) | 1.0034 (17 rounds) | 1.0018 (first 1.0123) | 1.0035 (17 rounds) | **1.0020** | 1.0050 | 1.0015 | 1.11% |
| shell | 1.0024 (17 rounds) | 0.9991 (17 rounds) | 1.0033 (19 rounds) | 0.9989 (17 rounds) | 1.0022 (19 rounds) | 1.0003 (19 rounds) | 1.0029 (19 rounds) | 0.9989 (17 rounds) | **1.0010** | 1.0033 | 1.0013 | 0.71% |
| lua33 | 1.0027 (17 rounds) | 1.0039 (17 rounds) | 1.0028 (15 rounds) | 0.9996 (15 rounds) | 1.0024 (17 rounds) | 1.0060 (23 rounds) | 0.9973 (15 rounds) | 1.0048 (17 rounds) | **1.0024** | 1.0060 | 1.0018 | 1.04% |
| musl1336 | 1.0051 (19 rounds) | 1.0036 (17 rounds) | 1.0063 (23 rounds) | 1.0030 (15 rounds) | 1.0007 (15 rounds) | 1.0059 (21 rounds) | 1.0042 (15 rounds) | 0.9973 (15 rounds) | **1.0033** | 1.0063 | 0.9999 | 0.78% |

Timed again with twice the copies:

| cell | ratio | main again | main copies' spread |
| --- | --- | --- | --- |
| sqlite3 at p3168 | 1.0018 | 0.9992 | 0.37% |

Within the 1% gate: the slowest placement reads 1.0063.
evidence result speed buster-cc sqlite3 within 1.0050
evidence input sqlite3 14a3058d7a4e2831
evidence result speed buster-cc shell within 1.0033
evidence input shell 3c93cce10b411fd2
evidence result speed buster-cc lua33 within 1.0060
evidence input lua33 ae759aa057977678
evidence result speed buster-cc musl1336 within 1.0063
evidence input musl1336 704cedacf9b758d1

Compared: base `5752ce0abef52f8c0fc373474ddd4a66a6db0702` with the tree `d35262e3f1a403a6dc420fe4de44e29430d1e566`, head `e40b33c737f18afdcf9ced19c4713d70948323f6` with the tree `ebcb76932f523e683e8fc396292ae3b9f826e4cd`. The manifest `14a74b8cccdf3e43` has the hashes of what was compared.
evidence base 5752ce0abef52f8c0fc373474ddd4a66a6db0702 d35262e3f1a403a6dc420fe4de44e29430d1e566
evidence head e40b33c737f18afdcf9ced19c4713d70948323f6 ebcb76932f523e683e8fc396292ae3b9f826e4cd
evidence program base buster-cc+0 ab0b6b7ea13d1dac
evidence program base buster-cc+1056 9bbdd7f178861b23
evidence program base buster-cc+1584 766fd7895926d02a
evidence program base buster-cc+2112 2ffbc32c4876e189
evidence program base buster-cc+2640 695cf9e6ddbf76b9
evidence program base buster-cc+3168 abc35f401ec9c60d
evidence program base buster-cc+3696 92872cec5caad47d
evidence program base buster-cc+528 0bcf79f25fde2b12
evidence program head buster-cc+0 96babcb3949f859e
evidence program head buster-cc+1056 3ba830a4866d7597
evidence program head buster-cc+1584 1e65a2d364e391b6
evidence program head buster-cc+2112 c7805e1a6c250e27
evidence program head buster-cc+2640 51028052165b1838
evidence program head buster-cc+3168 caf8aaca29d08c19
evidence program head buster-cc+3696 424a5db9bde902a0
evidence program head buster-cc+528 9af6e0cb8495098b
evidence end
