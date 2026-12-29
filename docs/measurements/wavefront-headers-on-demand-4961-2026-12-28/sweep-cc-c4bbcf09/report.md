`buster-cc`, head `c4bbcf09a` over its base `43a150287` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `6cb73100925edadf`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds unless marked. Short runs bound the full ratio below 1.0075 and within 0.50 percentage points of the estimate. Controls and spreads use the observed rounds only.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 0.9840 (17 rounds) | 0.9909 (17 rounds) | 0.9884 (17 rounds) | 0.9920 (17 rounds) | 0.9860 (19 rounds) | 0.9857 (17 rounds) | 0.9845 (17 rounds) | 0.9943 (15 rounds) | **0.9882** | 0.9943 | 0.9989 | 0.95% |
| shell | 0.9707 (17 rounds) | 0.9750 (19 rounds) | 0.9719 (17 rounds) | 0.9715 (19 rounds) | 0.9709 (17 rounds) | 0.9716 (19 rounds) | 0.9686 (17 rounds) | 0.9725 (17 rounds) | **0.9716** | 0.9750 | 1.0015 | 0.50% |
| lua33 | 0.8591 (17 rounds) | 0.8618 (17 rounds) | 0.8613 (17 rounds) | 0.8612 (17 rounds) | 0.8564 (17 rounds) | 0.8595 (17 rounds) | 0.8553 (19 rounds) | 0.8590 (15 rounds) | **0.8592** | 0.8618 | 1.0000 | 0.58% |
| musl1336 | 0.7214 (17 rounds) | 0.7328 (17 rounds) | 0.7258 (17 rounds) | 0.7289 (17 rounds) | 0.7256 (17 rounds) | 0.7322 (15 rounds) | 0.7282 (19 rounds) | 0.7299 (15 rounds) | **0.7281** | 0.7328 | 1.0001 | 0.88% |
| ctest220 | 0.9907 (19 rounds) | 0.9883 (21 rounds) | 0.9912 (23 rounds) | 0.9888 (21 rounds) | 0.9918 (21 rounds) | 0.9916 (21 rounds) | 0.9877 (21 rounds) | 0.9903 (23 rounds) | **0.9900** | 0.9918 | 1.0067 | 1.26% |

Within the 1% gate: the slowest placement reads 0.9943.
evidence result speed buster-cc sqlite3 within 0.9943
evidence input sqlite3 14a3058d7a4e2831
evidence result speed buster-cc shell within 0.9750
evidence input shell 3c93cce10b411fd2
evidence result speed buster-cc lua33 within 0.8618
evidence input lua33 ae759aa057977678
evidence result speed buster-cc musl1336 within 0.7328
evidence input musl1336 704cedacf9b758d1
evidence result speed buster-cc ctest220 within 0.9918
evidence input ctest220 0b1828ccf6750458

Compared: base `43a1502876d5bf4914bf608f6b85a3b68e56313f` with the tree `9da8bee4da45aa2833ae09559e3c34402aeff8c2`, head `c4bbcf09ab37d9ec8d451d36ee152ec0bd58361a` with the tree `4c619e0037e5f960d77c5f5fef92e7170e0ddd58`. The manifest `6cb73100925edadf` has the hashes of what was compared.
evidence base 43a1502876d5bf4914bf608f6b85a3b68e56313f 9da8bee4da45aa2833ae09559e3c34402aeff8c2
evidence head c4bbcf09ab37d9ec8d451d36ee152ec0bd58361a 4c619e0037e5f960d77c5f5fef92e7170e0ddd58
evidence program base buster-cc+0 23cfcacb9bf74241
evidence program base buster-cc+1056 ed55532ef2ecc951
evidence program base buster-cc+1584 fc0f2b65ace7f7f9
evidence program base buster-cc+2112 fedae355de432814
evidence program base buster-cc+2640 4d02e554e220bd10
evidence program base buster-cc+3168 1bb6bb5b8500c6e5
evidence program base buster-cc+3696 f5e0b6740bfed2a0
evidence program base buster-cc+528 129df1362b95d9e8
evidence program head buster-cc+0 0890134b22ec73ab
evidence program head buster-cc+1056 d2f6c84b171b9d50
evidence program head buster-cc+1584 5fb0a71d60de28b2
evidence program head buster-cc+2112 e0042f517ee43294
evidence program head buster-cc+2640 8a4ab41f6afd53cc
evidence program head buster-cc+3168 af46af5f911437f9
evidence program head buster-cc+3696 63a3f5cbe8aa806a
evidence program head buster-cc+528 bcc57a211bf28cf6
evidence end
