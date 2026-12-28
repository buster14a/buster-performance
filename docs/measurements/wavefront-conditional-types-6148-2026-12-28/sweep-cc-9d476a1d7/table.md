`buster-cc`, head `9d476a1d7` over its base `100934651` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `7eb809913268b4e9`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds unless marked. Short runs bound the full ratio below 1.0075 and within 0.50 percentage points of the estimate. Controls and spreads use the observed rounds only.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 1.0010 (17 rounds) | 1.0019 (17 rounds) | 1.0021 (15 rounds) | 1.0004 (17 rounds) | 1.0000 (15 rounds) | 1.0009 (15 rounds) | 1.0019 (15 rounds) | 1.0003 (17 rounds) | **1.0011** | 1.0021 | 1.0003 | 0.35% |
| shell | 1.0005 (17 rounds) | 1.0001 (17 rounds) | 1.0007 (15 rounds) | 0.9995 (19 rounds) | 1.0001 (17 rounds) | 1.0007 (17 rounds) | 0.9993 (17 rounds) | 0.9993 (17 rounds) | **1.0000** | 1.0007 | 1.0032 | 1.10% |

Within the 1% gate: the slowest placement reads 1.0021.
evidence result speed buster-cc sqlite3 within 1.0021
evidence input sqlite3 14a3058d7a4e2831
evidence result speed buster-cc shell within 1.0007
evidence input shell 3c93cce10b411fd2

Compared: base `100934651f685136b7fdc3593431f3b2d56f5768` with the tree `49e5c815f09e908d57915309e8b2e89ae9691946`, head `9d476a1d7fd4461c390b615fe1d9bd872fea309c` with the tree `d075e67894cb78bdc6e7d92c2f6d3f76040ba9e0`. The manifest `7eb809913268b4e9` has the hashes of what was compared.
evidence base 100934651f685136b7fdc3593431f3b2d56f5768 49e5c815f09e908d57915309e8b2e89ae9691946
evidence head 9d476a1d7fd4461c390b615fe1d9bd872fea309c d075e67894cb78bdc6e7d92c2f6d3f76040ba9e0
evidence program base buster-cc+0 13818d80d7f18af9
evidence program base buster-cc+1056 aa20231d60d8d72e
evidence program base buster-cc+1584 edcaa442b9cc8d3e
evidence program base buster-cc+2112 0895c5c240e92112
evidence program base buster-cc+2640 2087275ca9f3ccd9
evidence program base buster-cc+3168 8ca7d9659d1909b5
evidence program base buster-cc+3696 5fb3d5df241c3573
evidence program base buster-cc+528 56ff93e4c8ac08d1
evidence program head buster-cc+0 cff222d53529f514
evidence program head buster-cc+1056 388ae673b929da62
evidence program head buster-cc+1584 50446b198bad6da9
evidence program head buster-cc+2112 9cfdbef3a59eecec
evidence program head buster-cc+2640 20da9ba7aca1e05a
evidence program head buster-cc+3168 db84ba388d48b2d6
evidence program head buster-cc+3696 44cde40ad178a3f2
evidence program head buster-cc+528 7feeb61d3329f8e7
evidence end
