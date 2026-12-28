`buster-opt -O2`, head `9d476a1d7` over its base `100934651` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `803f693195cb46ca`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds unless marked. Short runs bound the full ratio below 1.0075 and within 0.50 percentage points of the estimate. Controls and spreads use the observed rounds only.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 1.0049 (17 rounds) | 1.0014 (17 rounds) | 0.9931 (17 rounds) | 0.9971 (17 rounds) | 0.9985 (15 rounds) | 1.0010 (15 rounds) | 0.9970 (17 rounds) | 1.0021 (19 rounds) | **0.9994** | 1.0049 | 1.0006 | 1.21% |
| shell | 1.0032 (15 rounds) | 1.0011 (17 rounds) | 0.9932 (17 rounds) | 0.9969 (19 rounds) | 0.9999 (17 rounds) | 1.0012 (15 rounds) | 0.9986 (17 rounds) | 1.0040 (19 rounds) | **0.9998** | 1.0040 | 1.0003 | 0.83% |

Within the 1% gate: the slowest placement reads 1.0049.
evidence result speed buster-opt sqlite3 within 1.0049
evidence input sqlite3 14a3058d7a4e2831
evidence result speed buster-opt shell within 1.0040
evidence input shell 3c93cce10b411fd2

Compared: base `100934651f685136b7fdc3593431f3b2d56f5768` with the tree `49e5c815f09e908d57915309e8b2e89ae9691946`, head `9d476a1d7fd4461c390b615fe1d9bd872fea309c` with the tree `d075e67894cb78bdc6e7d92c2f6d3f76040ba9e0`. The manifest `803f693195cb46ca` has the hashes of what was compared.
evidence base 100934651f685136b7fdc3593431f3b2d56f5768 49e5c815f09e908d57915309e8b2e89ae9691946
evidence head 9d476a1d7fd4461c390b615fe1d9bd872fea309c d075e67894cb78bdc6e7d92c2f6d3f76040ba9e0
evidence program base buster-opt+0 03d047b6d3900661
evidence program base buster-opt+1056 6c5ed25873a0505e
evidence program base buster-opt+1584 4a90300b0ebabab5
evidence program base buster-opt+2112 30d80a8de803c291
evidence program base buster-opt+2640 07f3f62c22f8333e
evidence program base buster-opt+3168 738fa0686a6c0e0b
evidence program base buster-opt+3696 f9310c8f1fb3427c
evidence program base buster-opt+528 593b4b2f8d9171c3
evidence program head buster-opt+0 83382464cb1a6521
evidence program head buster-opt+1056 6711467d16c99d3a
evidence program head buster-opt+1584 29bd2d80af0d9eab
evidence program head buster-opt+2112 a5feefb64b80bb0e
evidence program head buster-opt+2640 379ce3d64353517e
evidence program head buster-opt+3168 ed61dfe07a533939
evidence program head buster-opt+3696 4ae943a3c5c7974e
evidence program head buster-opt+528 5342f6e59f86c016
evidence end
