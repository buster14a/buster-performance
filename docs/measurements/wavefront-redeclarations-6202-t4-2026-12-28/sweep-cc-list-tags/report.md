`buster-cc`, head `325114b5c` over its base `4b9722fe1` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `d7f6b47299e94589`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds unless marked. Short runs bound the full ratio below 1.0075 and within 0.50 percentage points of the estimate. Controls and spreads use the observed rounds only.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 0.9978 (21 rounds) | 0.9982 (17 rounds) | 0.9996 (19 rounds) | 1.0008 (17 rounds) | 1.0000 (19 rounds) | 0.9983 (17 rounds) | 0.9932 (17 rounds) | 1.0012 (17 rounds) | **0.9986** | 1.0012 | 1.0024 | 1.84% |
| shell | 1.0010 (17 rounds) | 0.9997 (17 rounds) | 1.0009 (17 rounds) | 0.9989 (17 rounds) | 1.0002 (17 rounds) | 1.0045 (19 rounds) | 0.9993 (17 rounds) | 0.9993 (17 rounds) | **1.0005** | 1.0045 | 1.0004 | 0.64% |
| lua33 | 1.0015 (15 rounds) | 1.0006 (15 rounds) | 1.0009 (17 rounds) | 0.9976 (15 rounds) | 1.0010 (15 rounds) | 0.9995 (17 rounds) | 0.9994 (15 rounds) | 0.9997 (15 rounds) | **1.0000** | 1.0015 | 1.0011 | 1.21% |
| musl1336 | 1.0029 (17 rounds) | 0.9956 (19 rounds) | 0.9974 (15 rounds) | 0.9995 (17 rounds) | 1.0067 (23 rounds) | 1.0010 (15 rounds) | 0.9966 (17 rounds) | 0.9942 (15 rounds) | **0.9992** | 1.0067 | 0.9999 | 0.90% |

Within the 1% gate: the slowest placement reads 1.0067.
evidence result speed buster-cc sqlite3 within 1.0012
evidence input sqlite3 14a3058d7a4e2831
evidence result speed buster-cc shell within 1.0045
evidence input shell 3c93cce10b411fd2
evidence result speed buster-cc lua33 within 1.0015
evidence input lua33 ae759aa057977678
evidence result speed buster-cc musl1336 within 1.0067
evidence input musl1336 704cedacf9b758d1

Compared: base `4b9722fe119e8b5cf8279b5f459bfe1091ba54b3` with the tree `fdef9a98ca34a676d330f3a6df0df9fbf65ecbde`, head `325114b5c511d275e87a4e6e60ec1e1eb14b2f8c` with the tree `f0ac28cf56a6ec2c05bd62d5f60c9b952d9f31ce`. The manifest `d7f6b47299e94589` has the hashes of what was compared.
evidence base 4b9722fe119e8b5cf8279b5f459bfe1091ba54b3 fdef9a98ca34a676d330f3a6df0df9fbf65ecbde
evidence head 325114b5c511d275e87a4e6e60ec1e1eb14b2f8c f0ac28cf56a6ec2c05bd62d5f60c9b952d9f31ce
evidence program base buster-cc+0 c8a8eea46d3deaef
evidence program base buster-cc+1056 7b0d6b00b61536f5
evidence program base buster-cc+1584 2e36c53ab8741734
evidence program base buster-cc+2112 6ceb0551a2337e4f
evidence program base buster-cc+2640 d03c935388dc444e
evidence program base buster-cc+3168 3eedc20722bb2ff4
evidence program base buster-cc+3696 239c53817bd4d71d
evidence program base buster-cc+528 fc637b7c1b92f8b6
evidence program head buster-cc+0 bc71649e6540c611
evidence program head buster-cc+1056 3b969b664c2872b1
evidence program head buster-cc+1584 16a7732081265c48
evidence program head buster-cc+2112 93f0050127903ab9
evidence program head buster-cc+2640 e653212ff31b1351
evidence program head buster-cc+3168 85e7a1019134c3cb
evidence program head buster-cc+3696 644a1f72bbd12706
evidence program head buster-cc+528 8b02687760054742
evidence end
