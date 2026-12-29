`buster-cc`, head `103b3d077` over its base `0ec2b18bc` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `8abf36dacf1a7198`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds unless marked. Short runs bound the full ratio below 1.0075 and within 0.50 percentage points of the estimate. Controls and spreads use the observed rounds only.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 1.0017 (15 rounds) | 1.0046 (17 rounds) | 1.0064 (21 rounds) | 1.0077 | 1.0069 (23 rounds) | 1.0038 (17 rounds) | 1.0045 (17 rounds) | 1.0019 (15 rounds) | **1.0047** | 1.0077 | 1.0010 | 1.64% |
| shell | 1.0009 (17 rounds) | 1.0073 | 1.0023 (17 rounds) | 1.0067 | 1.0066 (23 rounds) | 1.0040 (19 rounds) | 1.0057 (19 rounds) | 1.0025 (17 rounds) | **1.0045** | 1.0073 | 1.0018 | 0.59% |
| lua33 | 1.0026 (17 rounds) | 1.0056 (21 rounds) | 1.0045 (19 rounds) | 1.0073 | 1.0080 | 1.0022 (17 rounds) | 1.0057 (19 rounds) | 1.0047 (19 rounds) | **1.0051** | 1.0080 | 1.0007 | 0.60% |
| musl1336 | 1.0033 (15 rounds) | 1.0060 (21 rounds) | 1.0063 (21 rounds) | 1.0060 (21 rounds) | 1.0083 | 1.0050 (19 rounds) | 1.0053 (19 rounds) | 1.0043 (19 rounds) | **1.0055** | 1.0083 | 1.0003 | 0.66% |

Within the 1% gate: the slowest placement reads 1.0083.
evidence result speed buster-cc sqlite3 within 1.0077
evidence input sqlite3 14a3058d7a4e2831
evidence result speed buster-cc shell within 1.0073
evidence input shell 3c93cce10b411fd2
evidence result speed buster-cc lua33 within 1.0080
evidence input lua33 ae759aa057977678
evidence result speed buster-cc musl1336 within 1.0083
evidence input musl1336 704cedacf9b758d1

Compared: base `0ec2b18bcaa410b8c9efdd2763db800f3d24143b` with the tree `7b7bf7b65d7d094ac9a97b825230bd005fffb7b6`, head `103b3d07765fb64e82fe6358ee487b801f34339d` with the tree `38fb1771dacf44de6d68182989557566120173c0`. The manifest `8abf36dacf1a7198` has the hashes of what was compared.
evidence base 0ec2b18bcaa410b8c9efdd2763db800f3d24143b 7b7bf7b65d7d094ac9a97b825230bd005fffb7b6
evidence head 103b3d07765fb64e82fe6358ee487b801f34339d 38fb1771dacf44de6d68182989557566120173c0
evidence program base buster-cc+0 05c7a221d1025eda
evidence program base buster-cc+1056 1697587e1f0eefad
evidence program base buster-cc+1584 ba861f3811933874
evidence program base buster-cc+2112 011e18e64f770051
evidence program base buster-cc+2640 9b3a72104a412ad9
evidence program base buster-cc+3168 daa5ba26b7a1c8ee
evidence program base buster-cc+3696 00fbfae4dadd4db1
evidence program base buster-cc+528 33b7f0c9c31a3b33
evidence program head buster-cc+0 5a0713cad570e927
evidence program head buster-cc+1056 23d87f0e9b7ea5fd
evidence program head buster-cc+1584 eaa325c94ed8cacb
evidence program head buster-cc+2112 4e39be356a8ad350
evidence program head buster-cc+2640 7118bf876e70ced3
evidence program head buster-cc+3168 719c41fecbc46f0d
evidence program head buster-cc+3696 e9ba75897d08cb16
evidence program head buster-cc+528 5a82760fbe1a0e65
evidence end
