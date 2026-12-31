`buster-cc`, head `6119989fc` over its base `852594069` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `2ab130967838f713`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds unless marked. Short runs bound the full ratio below 1.0075 and within 0.50 percentage points of the estimate. Controls and spreads use the observed rounds only.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 1.0006 (17 rounds) | 0.9994 (17 rounds) | 1.0074 | 0.9986 (17 rounds) | 0.9977 (17 rounds) | 0.9993 (15 rounds) | 1.0024 (15 rounds) | 1.0002 (17 rounds) | **1.0007** | 1.0074 | 0.9996 | 0.54% |
| shell | 1.0018 (15 rounds) | 0.9990 (15 rounds) | 1.0021 (15 rounds) | 1.0018 (15 rounds) | 0.9965 (15 rounds) | 1.0005 (15 rounds) | 1.0020 (15 rounds) | 0.9983 (15 rounds) | **1.0003** | 1.0021 | 1.0042 | 1.05% |

Within the 1% gate: the slowest placement reads 1.0074.
evidence result speed buster-cc sqlite3 within 1.0074
evidence input sqlite3 14a3058d7a4e2831
evidence result speed buster-cc shell within 1.0021
evidence input shell 3c93cce10b411fd2

Compared: base `8525940699526326696df5d6b7d620a9ca5e2d2c` with the tree `ad07b1dd2593846c94f51604fbe8ab9c9b94e23b`, head `6119989fc454129e33d9782ee12c39d664826943` with the tree `fb78cf97c14e051d5ef49984bb1d7d131d5d1544`. The manifest `2ab130967838f713` has the hashes of what was compared.
evidence base 8525940699526326696df5d6b7d620a9ca5e2d2c ad07b1dd2593846c94f51604fbe8ab9c9b94e23b
evidence head 6119989fc454129e33d9782ee12c39d664826943 fb78cf97c14e051d5ef49984bb1d7d131d5d1544
evidence program base buster-cc+0 367d0d1bde069d10
evidence program base buster-cc+1056 bfcd6161afec8337
evidence program base buster-cc+1584 21b0fd6f752bf1dc
evidence program base buster-cc+2112 59f9f91548c4a30e
evidence program base buster-cc+2640 5b419efaaef9dd0d
evidence program base buster-cc+3168 821f732743bca15a
evidence program base buster-cc+3696 86b9972cd06fd0a3
evidence program base buster-cc+528 c9b089d9255f8b42
evidence program head buster-cc+0 50043fdfa12a8efe
evidence program head buster-cc+1056 56fdbaa2af1a9173
evidence program head buster-cc+1584 5877068fef3bf140
evidence program head buster-cc+2112 7ed62573e844a085
evidence program head buster-cc+2640 53bab06ff96fab22
evidence program head buster-cc+3168 5f9233fd4f3ee0b4
evidence program head buster-cc+3696 9ae328be24a0b650
evidence program head buster-cc+528 8cc8631b4f11b314
evidence end
