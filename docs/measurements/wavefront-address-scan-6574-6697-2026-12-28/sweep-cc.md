`buster-cc`, head `8de1b57ec` over its base `3865fa028` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `3905c442177f78f1`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds unless marked. Short runs bound the full ratio below 1.0075 and within 0.50 percentage points of the estimate. Controls and spreads use the observed rounds only.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 1.0003 (15 rounds) | 1.0017 (15 rounds) | 1.0004 (21 rounds) | 1.0012 (15 rounds) | 1.0000 (17 rounds) | 1.0066 (21 rounds) | 0.9974 (15 rounds) | 1.0031 (17 rounds) | **1.0013** | 1.0066 | 0.9998 | 0.49% |
| shell | 1.0000 (17 rounds) | 0.9969 (17 rounds) | 1.0006 (17 rounds) | 0.9975 (17 rounds) | 0.9989 (17 rounds) | 1.0004 (17 rounds) | 0.9997 (17 rounds) | 1.0032 (17 rounds) | **0.9997** | 1.0032 | 1.0002 | 1.77% |
| lua33 | 1.0005 (17 rounds) | 0.9984 (17 rounds) | 1.0004 (15 rounds) | 1.0029 (15 rounds) | 0.9983 (17 rounds) | 0.9979 (15 rounds) | 0.9967 (17 rounds) | 0.9966 (15 rounds) | **0.9990** | 1.0029 | 1.0006 | 0.84% |
| musl1336 | 0.9981 (15 rounds) | 1.0018 (17 rounds) | 1.0047 (19 rounds) | 1.0005 (15 rounds) | 0.9963 (15 rounds) | 1.0046 (19 rounds) | 0.9963 (15 rounds) | 0.9910 (15 rounds) | **0.9992** | 1.0047 | 0.9998 | 0.87% |
| ctest220 | 1.0035 (21 rounds) | 1.0004 (19 rounds) | 1.0002 (19 rounds) | 0.9962 (19 rounds) | 0.9987 (19 rounds) | 1.0004 (19 rounds) | 0.9968 (19 rounds) | 0.9983 (19 rounds) | **0.9993** | 1.0035 | 1.0061 | 1.20% |

Within the 1% gate: the slowest placement reads 1.0066.
evidence result speed buster-cc sqlite3 within 1.0066
evidence input sqlite3 14a3058d7a4e2831
evidence result speed buster-cc shell within 1.0032
evidence input shell 3c93cce10b411fd2
evidence result speed buster-cc lua33 within 1.0029
evidence input lua33 ae759aa057977678
evidence result speed buster-cc musl1336 within 1.0047
evidence input musl1336 704cedacf9b758d1
evidence result speed buster-cc ctest220 within 1.0035
evidence input ctest220 0b1828ccf6750458

Compared: base `3865fa0287eab816319ff75e690504184e3a9c2e` with the tree `88760dd9f23c3244c9390db207201ebbe7f3183b`, head `8de1b57ece88d223dce1c0f6b4e069349ec2266b` with the tree `9f00c678180b43fe5870e05f8c26b8797c913b97`. The manifest `3905c442177f78f1` has the hashes of what was compared.
evidence base 3865fa0287eab816319ff75e690504184e3a9c2e 88760dd9f23c3244c9390db207201ebbe7f3183b
evidence head 8de1b57ece88d223dce1c0f6b4e069349ec2266b 9f00c678180b43fe5870e05f8c26b8797c913b97
evidence program base buster-cc+0 1926294d837ecd09
evidence program base buster-cc+1056 9d4e1b8fb060166f
evidence program base buster-cc+1584 bbec413364e42cab
evidence program base buster-cc+2112 30887e6867303690
evidence program base buster-cc+2640 2429cd16c75983f8
evidence program base buster-cc+3168 fb9cdcfa2da53bc5
evidence program base buster-cc+3696 2602927ce92c690c
evidence program base buster-cc+528 07f8d61b1f622545
evidence program head buster-cc+0 31bb80d1ed5dcc22
evidence program head buster-cc+1056 aa065a869698ba9b
evidence program head buster-cc+1584 ec624f0292bf2e45
evidence program head buster-cc+2112 c86e1cc5517da248
evidence program head buster-cc+2640 651e1acef1705f1c
evidence program head buster-cc+3168 7d00630c914f0662
evidence program head buster-cc+3696 7b286248da384aaa
evidence program head buster-cc+528 55dfa29f5d80b246
evidence end
