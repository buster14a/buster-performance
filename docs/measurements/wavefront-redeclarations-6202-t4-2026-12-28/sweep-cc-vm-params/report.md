`buster-cc`, head `69dafa57c` over its base `fa15a94c5` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `84b137d125f74f8d`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds unless marked. Short runs bound the full ratio below 1.0075 and within 0.50 percentage points of the estimate. Controls and spreads use the observed rounds only.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 0.9991 (19 rounds) | 0.9992 (19 rounds) | 0.9988 (19 rounds) | 1.0008 (19 rounds) | 0.9995 (21 rounds) | 1.0033 (19 rounds) | 1.0016 (19 rounds) | 0.9993 (21 rounds) | **1.0002** | 1.0033 | 1.0013 | 1.02% |
| shell | 0.9979 (17 rounds) | 0.9987 (17 rounds) | 1.0020 (17 rounds) | 1.0003 (19 rounds) | 0.9969 (19 rounds) | 0.9992 (17 rounds) | 1.0007 (19 rounds) | 1.0020 (17 rounds) | **0.9997** | 1.0020 | 1.0013 | 1.55% |
| lua33 | 0.9981 (15 rounds) | 1.0049 (19 rounds) | 0.9991 (17 rounds) | 1.0001 (17 rounds) | 1.0013 (19 rounds) | 1.0032 (17 rounds) | 0.9996 (17 rounds) | 0.9978 (19 rounds) | **1.0005** | 1.0049 | 0.9999 | 1.31% |
| musl1336 | 1.0044 (21 rounds) | 1.0026 (21 rounds) | 1.0052 (23 rounds) | 0.9976 (21 rounds) | 1.0010 (21 rounds) | 0.9995 (21 rounds) | 1.0012 (21 rounds) | 1.0023 (17 rounds) | **1.0017** | 1.0052 | 0.9999 | 0.61% |

Within the 1% gate: the slowest placement reads 1.0052.
evidence result speed buster-cc sqlite3 within 1.0033
evidence input sqlite3 14a3058d7a4e2831
evidence result speed buster-cc shell within 1.0020
evidence input shell 3c93cce10b411fd2
evidence result speed buster-cc lua33 within 1.0049
evidence input lua33 ae759aa057977678
evidence result speed buster-cc musl1336 within 1.0052
evidence input musl1336 704cedacf9b758d1

Compared: base `fa15a94c584caec4a264022eb4e98f70e0b50974` with the tree `13295e867517cdf7e48177bb3e1b9c35e50d1b14`, head `69dafa57cd1b2de33d75ac5429248ee02f397271` with the tree `fdef9a98ca34a676d330f3a6df0df9fbf65ecbde`. The manifest `84b137d125f74f8d` has the hashes of what was compared.
evidence base fa15a94c584caec4a264022eb4e98f70e0b50974 13295e867517cdf7e48177bb3e1b9c35e50d1b14
evidence head 69dafa57cd1b2de33d75ac5429248ee02f397271 fdef9a98ca34a676d330f3a6df0df9fbf65ecbde
evidence program base buster-cc+0 9df8b0f65d554dc0
evidence program base buster-cc+1056 880bbe89a9317c92
evidence program base buster-cc+1584 74819164266cc49c
evidence program base buster-cc+2112 d7e1e4eefaef35b7
evidence program base buster-cc+2640 389ea8c55cb5f86e
evidence program base buster-cc+3168 c97952eb3e11af8f
evidence program base buster-cc+3696 547fc624a9e74b08
evidence program base buster-cc+528 b24fa44106835742
evidence program head buster-cc+0 c8a8eea46d3deaef
evidence program head buster-cc+1056 7b0d6b00b61536f5
evidence program head buster-cc+1584 2e36c53ab8741734
evidence program head buster-cc+2112 6ceb0551a2337e4f
evidence program head buster-cc+2640 d03c935388dc444e
evidence program head buster-cc+3168 3eedc20722bb2ff4
evidence program head buster-cc+3696 239c53817bd4d71d
evidence program head buster-cc+528 fc637b7c1b92f8b6
evidence end
