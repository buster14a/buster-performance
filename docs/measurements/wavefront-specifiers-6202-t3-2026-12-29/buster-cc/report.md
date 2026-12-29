`buster-cc`, head `7635474fc` over its base `dcd5860e2` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `dfa2a32fb73aa9aa`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds unless marked. Short runs bound the full ratio below 1.0075 and within 0.50 percentage points of the estimate. Controls and spreads use the observed rounds only.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 1.0007 (17 rounds) | 1.0091 (first 1.0136) | 0.9966 (17 rounds) | 0.9985 (17 rounds) | 1.0006 (19 rounds) | 0.9967 (17 rounds) | 1.0032 (17 rounds) | 1.0031 (15 rounds) | **1.0011** | 1.0091 | 0.9993 | 1.71% |
| shell | 1.0024 (17 rounds) | 1.0040 (19 rounds) | 0.9972 (19 rounds) | 1.0024 (17 rounds) | 0.9952 (19 rounds) | 1.0051 (19 rounds) | 1.0032 (19 rounds) | 1.0016 (17 rounds) | **1.0014** | 1.0051 | 1.0022 | 0.70% |
| lua33 | 0.9963 (17 rounds) | 1.0057 (23 rounds) | 0.9997 (19 rounds) | 1.0006 (17 rounds) | 0.9959 (17 rounds) | 0.9969 (17 rounds) | 1.0042 (19 rounds) | 1.0013 (15 rounds) | **1.0001** | 1.0057 | 1.0007 | 0.59% |
| musl1336 | 0.9961 (19 rounds) | 1.0095 | 1.0003 (21 rounds) | 1.0015 (21 rounds) | 0.9983 (21 rounds) | 1.0032 (21 rounds) | 0.9994 (15 rounds) | 1.0025 (17 rounds) | **1.0014** | 1.0095 | 0.9997 | 1.01% |
| ctest220 | 1.0021 (19 rounds) | 1.0045 (23 rounds) | 0.9992 (23 rounds) | 1.0026 (21 rounds) | 1.0051 (21 rounds) | 0.9986 (19 rounds) | 1.0040 (23 rounds) | 1.0053 (21 rounds) | **1.0027** | 1.0053 | 1.0049 | 1.12% |

Timed again with twice the copies:

| cell | ratio | main again | main copies' spread |
| --- | --- | --- | --- |
| sqlite3 at p528 | 1.0091 | 1.0000 | 0.33% |

Within the 1% gate: the slowest placement reads 1.0095.
evidence result speed buster-cc sqlite3 within 1.0091
evidence input sqlite3 14a3058d7a4e2831
evidence result speed buster-cc shell within 1.0051
evidence input shell 3c93cce10b411fd2
evidence result speed buster-cc lua33 within 1.0057
evidence input lua33 ae759aa057977678
evidence result speed buster-cc musl1336 within 1.0095
evidence input musl1336 704cedacf9b758d1
evidence result speed buster-cc ctest220 within 1.0053
evidence input ctest220 0b1828ccf6750458

Compared: base `dcd5860e20eb70346ad65de344049c9fd8840783` with the tree `af2bcfd83db31af537fea55f408b4f4a0f4ed2aa`, head `7635474fcfa7a0e57b77f2631282680fef580cdf` with the tree `b92bcbe17a5b9e547fcac374999e1c649d9c8109`. The manifest `dfa2a32fb73aa9aa` has the hashes of what was compared.
evidence base dcd5860e20eb70346ad65de344049c9fd8840783 af2bcfd83db31af537fea55f408b4f4a0f4ed2aa
evidence head 7635474fcfa7a0e57b77f2631282680fef580cdf b92bcbe17a5b9e547fcac374999e1c649d9c8109
evidence program base buster-cc+0 8c0ac0899dc11047
evidence program base buster-cc+1056 c74d30814419897c
evidence program base buster-cc+1584 0660f74370600120
evidence program base buster-cc+2112 eac8cf79961758be
evidence program base buster-cc+2640 6ebd8e3c81d2a8f5
evidence program base buster-cc+3168 2b8d2b98c27c72d2
evidence program base buster-cc+3696 0f24db3476459580
evidence program base buster-cc+528 2b408b98b5d87d94
evidence program head buster-cc+0 87750c4db966365f
evidence program head buster-cc+1056 0660013ab3a0b082
evidence program head buster-cc+1584 ab4eb0e87de3ed02
evidence program head buster-cc+2112 ca508279e0d3847a
evidence program head buster-cc+2640 1cc884eb10a14635
evidence program head buster-cc+3168 3d88a32143b1c3a8
evidence program head buster-cc+3696 aa5b118bcfe40031
evidence program head buster-cc+528 3f6ae3e6310b7ca9
evidence end
