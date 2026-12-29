`buster-cc`, head `ce88905ab` over its base `ad71cd414` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `bbdec86a5e963db9`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds unless marked. Short runs bound the full ratio below 1.0075 and within 0.50 percentage points of the estimate. Controls and spreads use the observed rounds only.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 0.9932 (19 rounds) | 1.0072 (23 rounds) | 1.0000 (17 rounds) | 1.0005 (19 rounds) | 0.9969 (15 rounds) | 0.9988 (17 rounds) | 1.0080 | 1.0031 (15 rounds) | **1.0010** | 1.0080 | 0.9999 | 1.69% |
| shell | 1.0034 (19 rounds) | 1.0013 (19 rounds) | 1.0026 (17 rounds) | 1.0040 (19 rounds) | 0.9975 (19 rounds) | 1.0013 (17 rounds) | 1.0061 (21 rounds) | 1.0037 (17 rounds) | **1.0025** | 1.0061 | 1.0013 | 0.42% |
| lua33 | 0.9978 (17 rounds) | 1.0100 | 0.9971 (17 rounds) | 1.0066 (23 rounds) | 1.0000 (15 rounds) | 0.9999 (15 rounds) | 1.0091 | 1.0061 (21 rounds) | **1.0033** | 1.0100 | 1.0000 | 1.25% |
| musl1336 | 0.9998 (17 rounds) | 1.0028 (17 rounds) | 0.9999 (17 rounds) | 1.0010 (19 rounds) | 0.9995 (17 rounds) | 1.0047 (19 rounds) | 1.0026 (15 rounds) | 0.9987 (17 rounds) | **1.0011** | 1.0047 | 0.9991 | 1.22% |
| ctest220 | 0.9997 (19 rounds) | 1.0016 (21 rounds) | 0.9972 (19 rounds) | 0.9999 (19 rounds) | 0.9990 (19 rounds) | 1.0062 (23 rounds) | 1.0041 (23 rounds) | 1.0038 (19 rounds) | **1.0014** | 1.0062 | 1.0064 | 1.28% |

Within the 1% gate: the slowest placement reads 1.0100.
evidence result speed buster-cc sqlite3 within 1.0080
evidence input sqlite3 14a3058d7a4e2831
evidence result speed buster-cc shell within 1.0061
evidence input shell 3c93cce10b411fd2
evidence result speed buster-cc lua33 within 1.0100
evidence input lua33 ae759aa057977678
evidence result speed buster-cc musl1336 within 1.0047
evidence input musl1336 704cedacf9b758d1
evidence result speed buster-cc ctest220 within 1.0062
evidence input ctest220 0b1828ccf6750458

Compared: base `ad71cd4142184a2b1a27ba138ea4a3925b9185a5` with the tree `46a3b6e34abc5c2dd616ffe1bf0365f4cb663f82`, head `ce88905ab76524c933838389ece234d4b3f9f83c` with the tree `a08c75f8c5b8a7be7727bd46b8c6c9a3d6be03ef`. The manifest `bbdec86a5e963db9` has the hashes of what was compared.
evidence base ad71cd4142184a2b1a27ba138ea4a3925b9185a5 46a3b6e34abc5c2dd616ffe1bf0365f4cb663f82
evidence head ce88905ab76524c933838389ece234d4b3f9f83c a08c75f8c5b8a7be7727bd46b8c6c9a3d6be03ef
evidence program base buster-cc+0 983f46a020bfd444
evidence program base buster-cc+1056 f5bbfb77a80fbd69
evidence program base buster-cc+1584 8141cb3f27b3cb63
evidence program base buster-cc+2112 9d303924fdaa5b5b
evidence program base buster-cc+2640 7737d91def49fd0d
evidence program base buster-cc+3168 de0c18c1cfcff441
evidence program base buster-cc+3696 e9b0030dd469669e
evidence program base buster-cc+528 7a4d0d482b7c027d
evidence program head buster-cc+0 58526705b67773bb
evidence program head buster-cc+1056 e3ca433251f13afa
evidence program head buster-cc+1584 d51fc45150a7ddf6
evidence program head buster-cc+2112 e4145701376b37ef
evidence program head buster-cc+2640 0c06af9bde1eab87
evidence program head buster-cc+3168 76d1591b7d0497e8
evidence program head buster-cc+3696 c76a4f6d91d73866
evidence program head buster-cc+528 c0efd585814ac397
evidence end
