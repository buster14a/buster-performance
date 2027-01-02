`buster-cc`, head `6104557cc` over its base `dd00620d5` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `fe4ea9c0b59e3447`): after-itself medians in the order main, head, head-again, main-again (even sets) and head-again, main-again, main, head (odd sets), 4 fresh copies a build, 25 rounds unless marked. Short runs bound the full ratio below 1.0075 and within 0.50 percentage points of the estimate. Controls and spreads use the observed rounds only.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 0.9987 (15 rounds) | 1.0010 (17 rounds) | 0.9971 (15 rounds) | 1.0014 | 1.0002 (15 rounds) | 1.0062 (19 rounds) | 0.9991 (15 rounds) | 1.0015 (15 rounds) | **1.0006** | 1.0062 | 0.9996 | 1.48% |
| shell | 0.9956 (19 rounds) | 1.0028 (17 rounds) | 1.0024 (17 rounds) | 0.9994 (17 rounds) | 1.0016 (17 rounds) | 1.0017 (15 rounds) | 0.9955 (17 rounds) | 1.0005 (17 rounds) | **0.9999** | 1.0028 | 1.0023 | 1.00% |

Within the 1% gate: the slowest placement reads 1.0062.
evidence result speed buster-cc sqlite3 within 1.0062
evidence input sqlite3 14a3058d7a4e2831
evidence result speed buster-cc shell within 1.0028
evidence input shell 3c93cce10b411fd2

Compared: base `dd00620d580967f34ced5bf5c3ddeaaf40872208` with the tree `341629891bfd5f5ba3e208e7232367e39cbc1aa0`, head `6104557cce80fc6e99d8946db728f07ad552cf2f` with the tree `24a6f8b2f0c78160d5a23706d2824e78ed16a039`. The manifest `fe4ea9c0b59e3447` has the hashes of what was compared.
evidence base dd00620d580967f34ced5bf5c3ddeaaf40872208 341629891bfd5f5ba3e208e7232367e39cbc1aa0
evidence head 6104557cce80fc6e99d8946db728f07ad552cf2f 24a6f8b2f0c78160d5a23706d2824e78ed16a039
evidence program base buster-cc+0 480678f208cbc6e4
evidence program base buster-cc+1056 b28c72775ed5655b
evidence program base buster-cc+1584 4d5157329770db19
evidence program base buster-cc+2112 5bf3ccf141c534c5
evidence program base buster-cc+2640 e7d7d6058bc7a049
evidence program base buster-cc+3168 ec370eae280f097d
evidence program base buster-cc+3696 7afc4c2df4a5d667
evidence program base buster-cc+528 428822d26e127ef0
evidence program head buster-cc+0 ff710f679956e629
evidence program head buster-cc+1056 563d7f2d6c767b43
evidence program head buster-cc+1584 9135dd4993dcad14
evidence program head buster-cc+2112 03a80b30f7ffb784
evidence program head buster-cc+2640 35847cc6e0fa1872
evidence program head buster-cc+3168 74478ec901605d95
evidence program head buster-cc+3696 c5b334c6245e2b1d
evidence program head buster-cc+528 4cae7988dd11b5a5
evidence end
