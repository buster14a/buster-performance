`buster-opt -O2`, head `c7f076bea` over its base `a161d7511` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `86164884378c4a07`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds unless marked. Short runs bound the full ratio below 1.0075 and within 0.50 percentage points of the estimate. Controls and spreads use the observed rounds only.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 0.9669 (15 rounds) | 0.9663 (15 rounds) | 0.9692 (15 rounds) | 0.9668 (15 rounds) | 0.9739 (15 rounds) | 0.9743 (15 rounds) | 0.9758 (15 rounds) | 0.9739 (15 rounds) | **0.9709** | 0.9758 | 0.9998 | 0.73% |
| shell | 0.9504 (15 rounds) | 0.9483 (15 rounds) | 0.9507 (15 rounds) | 0.9540 (15 rounds) | 0.9527 (15 rounds) | 0.9564 (15 rounds) | 0.9555 (15 rounds) | 0.9507 (17 rounds) | **0.9523** | 0.9564 | 1.0048 | 1.35% |
| lua33 | 0.9208 (15 rounds) | 0.9230 (15 rounds) | 0.9222 (15 rounds) | 0.9217 (15 rounds) | 0.9233 (15 rounds) | 0.9231 (15 rounds) | 0.9261 (15 rounds) | 0.9190 (15 rounds) | **0.9224** | 0.9261 | 1.0012 | 0.79% |
| musl1336 | 0.9665 (17 rounds) | 0.9604 (17 rounds) | 0.9586 (17 rounds) | 0.9575 (15 rounds) | 0.9646 (17 rounds) | 0.9624 (15 rounds) | 0.9631 (17 rounds) | 0.9531 (17 rounds) | **0.9608** | 0.9665 | 1.0007 | 1.57% |
| ctest220 | 0.9091 (17 rounds) | 0.9083 (21 rounds) | 0.9029 (19 rounds) | 0.9091 (17 rounds) | 0.9099 (19 rounds) | 0.9072 (19 rounds) | 0.9106 (19 rounds) | 0.9058 (17 rounds) | **0.9079** | 0.9106 | 1.0069 | 1.30% |
| raddbg | 0.9757 (15 rounds) | 0.9766 (19 rounds) | 0.9788 (15 rounds) | 0.9780 (17 rounds) | 0.9792 (15 rounds) | 0.9770 (15 rounds) | 0.9782 (19 rounds) | 0.9773 (17 rounds) | **0.9776** | 0.9792 | 1.0004 | 0.56% |
| radbin | 0.9699 (15 rounds) | 0.9736 (19 rounds) | 0.9738 (21 rounds) | 0.9684 (15 rounds) | 0.9721 (21 rounds) | 0.9705 (15 rounds) | 0.9736 (15 rounds) | 0.9741 (23 rounds) | **0.9720** | 0.9741 | 0.9983 | 1.13% |
| lnk | 0.9792 (15 rounds) | 0.9740 (17 rounds) | 0.9770 (15 rounds) | 0.9799 (15 rounds) | 0.9784 (13 rounds) | 0.9785 (15 rounds) | 0.9802 (15 rounds) | 0.9795 (15 rounds) | **0.9783** | 0.9802 | 0.9999 | 0.58% |

Within the 1% gate: the slowest placement reads 0.9802.
evidence result speed buster-opt sqlite3 within 0.9758
evidence input sqlite3 14a3058d7a4e2831
evidence result speed buster-opt shell within 0.9564
evidence input shell 3c93cce10b411fd2
evidence result speed buster-opt lua33 within 0.9261
evidence input lua33 ae759aa057977678
evidence result speed buster-opt musl1336 within 0.9665
evidence input musl1336 704cedacf9b758d1
evidence result speed buster-opt ctest220 within 0.9106
evidence input ctest220 0b1828ccf6750458
evidence result speed buster-opt raddbg within 0.9792
evidence input raddbg d2f96b15e8485a8f
evidence result speed buster-opt radbin within 0.9741
evidence input radbin a214c91250be11b5
evidence result speed buster-opt lnk within 0.9802
evidence input lnk cbbd8ebb0ad9d42b

Compared: base `a161d75114e9728083fbfb8be58c250b3bc9914e` with the tree `4b26a91ce4295334961c4906b60c5a7ea8cc192e`, head `c7f076bea001f7d347531ef58133a3b9c8e3126b` with the tree `91081c7cb19bf3b8bf49d6a688f36a5157205446`. The manifest `86164884378c4a07` has the hashes of what was compared.
evidence base a161d75114e9728083fbfb8be58c250b3bc9914e 4b26a91ce4295334961c4906b60c5a7ea8cc192e
evidence head c7f076bea001f7d347531ef58133a3b9c8e3126b 91081c7cb19bf3b8bf49d6a688f36a5157205446
evidence program base buster-opt+0 874bb9aa75373059
evidence program base buster-opt+1056 18e60963a0388c39
evidence program base buster-opt+1584 633f599092e01fc9
evidence program base buster-opt+2112 8212d81b03a649bc
evidence program base buster-opt+2640 8a23beb5ed76f9c1
evidence program base buster-opt+3168 d7af4d5d2e793623
evidence program base buster-opt+3696 bf33f386a09fb1cf
evidence program base buster-opt+528 c2f9f60f37afb744
evidence program head buster-opt+0 aac6fe1bd4bc9089
evidence program head buster-opt+1056 75229fb94b2654ac
evidence program head buster-opt+1584 6fc8fe601a76373a
evidence program head buster-opt+2112 ce8873c8117bfa19
evidence program head buster-opt+2640 649cb7f1f1a54347
evidence program head buster-opt+3168 35198c553eb6e481
evidence program head buster-opt+3696 836238478954b808
evidence program head buster-opt+528 e473c9411a0579e1
evidence end
