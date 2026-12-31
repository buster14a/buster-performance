`buster-cc`, head `a55ed8053` over its base `852594069` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `854c8f603e9dd162`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds unless marked. Short runs bound the full ratio below 1.0075 and within 0.50 percentage points of the estimate. Controls and spreads use the observed rounds only.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 0.9984 (17 rounds) | 0.9961 (17 rounds) | 0.9993 (17 rounds) | 0.9973 (17 rounds) | 0.9971 (17 rounds) | 1.0013 (17 rounds) | 0.9964 (17 rounds) | 0.9963 (17 rounds) | **0.9978** | 1.0013 | 1.0008 | 0.84% |
| shell | 1.0003 (15 rounds) | 1.0014 (15 rounds) | 0.9989 (17 rounds) | 0.9973 (15 rounds) | 0.9985 (15 rounds) | 1.0040 (17 rounds) | 0.9996 (15 rounds) | 0.9986 (15 rounds) | **0.9998** | 1.0040 | 1.0033 | 0.94% |

Within the 1% gate: the slowest placement reads 1.0040.
evidence result speed buster-cc sqlite3 within 1.0013
evidence input sqlite3 14a3058d7a4e2831
evidence result speed buster-cc shell within 1.0040
evidence input shell 3c93cce10b411fd2

Compared: base `8525940699526326696df5d6b7d620a9ca5e2d2c` with the tree `ad07b1dd2593846c94f51604fbe8ab9c9b94e23b`, head `a55ed8053bc5a5961b445a7ad58060e18ef7bea2` with the tree `6f5848f3c43517b5691291076562b56bbacdbfef`. The manifest `854c8f603e9dd162` has the hashes of what was compared.
evidence base 8525940699526326696df5d6b7d620a9ca5e2d2c ad07b1dd2593846c94f51604fbe8ab9c9b94e23b
evidence head a55ed8053bc5a5961b445a7ad58060e18ef7bea2 6f5848f3c43517b5691291076562b56bbacdbfef
evidence program base buster-cc+0 367d0d1bde069d10
evidence program base buster-cc+1056 bfcd6161afec8337
evidence program base buster-cc+1584 21b0fd6f752bf1dc
evidence program base buster-cc+2112 59f9f91548c4a30e
evidence program base buster-cc+2640 5b419efaaef9dd0d
evidence program base buster-cc+3168 821f732743bca15a
evidence program base buster-cc+3696 86b9972cd06fd0a3
evidence program base buster-cc+528 c9b089d9255f8b42
evidence program head buster-cc+0 732c452bf798359f
evidence program head buster-cc+1056 b2eeeb45a6beae16
evidence program head buster-cc+1584 3aa1739cf2b10fc7
evidence program head buster-cc+2112 82ac594d0c504737
evidence program head buster-cc+2640 f1c8c02727e04c08
evidence program head buster-cc+3168 5b6dc0d03cdd3457
evidence program head buster-cc+3696 69010e4ffc74e466
evidence program head buster-cc+528 add75c4b3ef67091
evidence end
