`buster-cc`, head `b203f8f76` over its base `5752ce0ab` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `3b36b59517a4db8a`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds unless marked. Short runs bound the full ratio below 1.0075 and within 0.50 percentage points of the estimate. Controls and spreads use the observed rounds only.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 1.0009 (19 rounds) | 0.9920 (17 rounds) | 1.0030 (15 rounds) | 1.0002 (19 rounds) | 1.0031 (17 rounds) | 0.9996 (17 rounds) | 1.0045 (19 rounds) | 1.0008 (15 rounds) | **1.0005** | 1.0045 | 0.9999 | 1.29% |
| shell | 1.0114 (first 1.0102) | 0.9989 (19 rounds) | 0.9996 (17 rounds) | 1.0009 (17 rounds) | 1.0041 (19 rounds) | 0.9960 (17 rounds) | 1.0064 (23 rounds) | 0.9995 (17 rounds) | **1.0021** | 1.0114 | 1.0024 | 1.64% |
| lua33 | 1.0015 (19 rounds) | 0.9998 (17 rounds) | 1.0000 (15 rounds) | 0.9992 (17 rounds) | 1.0012 (17 rounds) | 1.0025 (15 rounds) | 1.0060 (21 rounds) | 0.9936 (17 rounds) | **1.0005** | 1.0060 | 1.0009 | 0.62% |
| musl1336 | 1.0043 | 1.0029 (17 rounds) | 1.0013 (17 rounds) | 0.9994 (19 rounds) | 0.9988 (15 rounds) | 1.0019 (19 rounds) | 1.0029 (15 rounds) | 1.0050 (19 rounds) | **1.0021** | 1.0050 | 0.9998 | 0.72% |
| ctest220 | 1.0061 | 0.9981 (19 rounds) | 0.9984 (21 rounds) | 1.0036 (21 rounds) | 1.0033 (21 rounds) | 1.0018 (19 rounds) | 1.0014 (19 rounds) | 1.0043 (19 rounds) | **1.0021** | 1.0061 | 1.0071 | 1.61% |

Timed again with twice the copies:

| cell | ratio | main again | main copies' spread |
| --- | --- | --- | --- |
| shell at p0 | 1.0114 | 1.0012 | 0.37% |

**Over the 1% gate**: the slowest placement reads 1.0114.
evidence result speed buster-cc sqlite3 within 1.0045
evidence input sqlite3 14a3058d7a4e2831
evidence result speed buster-cc shell over 1.0114
evidence input shell 3c93cce10b411fd2
evidence result speed buster-cc lua33 within 1.0060
evidence input lua33 ae759aa057977678
evidence result speed buster-cc musl1336 within 1.0050
evidence input musl1336 704cedacf9b758d1
evidence result speed buster-cc ctest220 within 1.0061
evidence input ctest220 0b1828ccf6750458

Compared: base `5752ce0abef52f8c0fc373474ddd4a66a6db0702` with the tree `d35262e3f1a403a6dc420fe4de44e29430d1e566`, head `b203f8f7643c77e3ad76d6f4e6dc5d38661cd536` with the tree `3823b7fc4452e91a7e4c6d1851787d945f80c982`. The manifest `3b36b59517a4db8a` has the hashes of what was compared.
evidence base 5752ce0abef52f8c0fc373474ddd4a66a6db0702 d35262e3f1a403a6dc420fe4de44e29430d1e566
evidence head b203f8f7643c77e3ad76d6f4e6dc5d38661cd536 3823b7fc4452e91a7e4c6d1851787d945f80c982
evidence program base buster-cc+0 ab0b6b7ea13d1dac
evidence program base buster-cc+1056 9bbdd7f178861b23
evidence program base buster-cc+1584 766fd7895926d02a
evidence program base buster-cc+2112 2ffbc32c4876e189
evidence program base buster-cc+2640 695cf9e6ddbf76b9
evidence program base buster-cc+3168 abc35f401ec9c60d
evidence program base buster-cc+3696 92872cec5caad47d
evidence program base buster-cc+528 0bcf79f25fde2b12
evidence program head buster-cc+0 af5170de9c0b2cb8
evidence program head buster-cc+1056 9f157c538033909f
evidence program head buster-cc+1584 f023d464203da0d5
evidence program head buster-cc+2112 7722ddd6d4003c9b
evidence program head buster-cc+2640 89c724be221da186
evidence program head buster-cc+3168 784f950c1d4fb056
evidence program head buster-cc+3696 3de8afcdab7dff55
evidence program head buster-cc+528 700e27d78785dd6e
evidence end
