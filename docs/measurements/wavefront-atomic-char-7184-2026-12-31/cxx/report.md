`buster-cxx`, head `7e25be32e` over its base `f52284f64` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `32c13fb46a937bde`): after-itself medians in the order main, head, head-again, main-again (even sets) and head-again, main-again, main, head (odd sets), 4 fresh copies a build, 25 rounds unless marked. Short runs bound the full ratio below 1.0075 and within 0.50 percentage points of the estimate. Controls and spreads use the observed rounds only.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| headers | 0.9978 (17 rounds) | 1.0011 (17 rounds) | 1.0039 (17 rounds) | 0.9989 (17 rounds) | 0.9995 (17 rounds) | 0.9992 (17 rounds) | 1.0036 (19 rounds) | 0.9968 (17 rounds) | **1.0001** | 1.0039 | 0.9994 | 0.84% |

Within the 1% gate: the slowest placement reads 1.0039.
evidence result speed buster-cxx headers within 1.0039

Compared: base `f52284f6477a5f5e152c898d10e7bf29f80410f1` with the tree `ee0e46f44f4734fb1315e51768bea11fe3b11a1f`, head `7e25be32eb917d3e3e140e0ab957dbaf8658cc19` with the tree `497619aaf05dee84bc045166265e3c29b429d934`. The manifest `32c13fb46a937bde` has the hashes of what was compared.
evidence base f52284f6477a5f5e152c898d10e7bf29f80410f1 ee0e46f44f4734fb1315e51768bea11fe3b11a1f
evidence head 7e25be32eb917d3e3e140e0ab957dbaf8658cc19 497619aaf05dee84bc045166265e3c29b429d934
evidence program base buster-cxx+0 181ac670c0345619
evidence program base buster-cxx+1056 32cf490cf4576caf
evidence program base buster-cxx+1584 395c715882c920e4
evidence program base buster-cxx+2112 e0882d939abf00a4
evidence program base buster-cxx+2640 bc139bf3ee4b64f6
evidence program base buster-cxx+3168 3dd302f78fcbfede
evidence program base buster-cxx+3696 157d3a51b082f376
evidence program base buster-cxx+528 e3a391dc5f661ff7
evidence program head buster-cxx+0 c55313959f89f120
evidence program head buster-cxx+1056 f4eb24977dfa8e8b
evidence program head buster-cxx+1584 679dec735bd00a3c
evidence program head buster-cxx+2112 b0b5b2a933fb1305
evidence program head buster-cxx+2640 8d32f5901b539042
evidence program head buster-cxx+3168 99c2c75303bc9795
evidence program head buster-cxx+3696 2533277119d8b7da
evidence program head buster-cxx+528 1f2e70e341d7fbec
evidence end
