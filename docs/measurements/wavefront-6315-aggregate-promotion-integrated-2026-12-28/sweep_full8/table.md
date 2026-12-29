`buster-opt -O2`, head `21345d604` over its base `1bdb438aa` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `e52fc333c9f88d5d`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds unless marked. Short runs bound the full ratio below 1.0075 and within 0.50 percentage points of the estimate. Controls and spreads use the observed rounds only.

| corpus | p0 | p528 | p1056 | p1648 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 1.0031 (17 rounds) | 1.0062 (23 rounds) | 1.0055 (19 rounds) | 1.0042 (17 rounds) | 1.0053 (17 rounds) | 1.0037 (15 rounds) | 1.0088 | 1.0074 | **1.0055** | 1.0088 | 1.0003 | 0.80% |
| shell | 1.0064 (23 rounds) | 1.0060 (21 rounds) | 1.0054 (21 rounds) | 1.0082 | 1.0037 (19 rounds) | 1.0029 (15 rounds) | 1.0097 | 1.0037 (17 rounds) | **1.0057** | 1.0097 | 0.9984 | 1.37% |
| lua33 | 1.0038 (15 rounds) | 1.0067 (21 rounds) | 1.0087 | 1.0057 (19 rounds) | 1.0028 (15 rounds) | 1.0010 (15 rounds) | 1.0066 (21 rounds) | 1.0069 (23 rounds) | **1.0053** | 1.0087 | 0.9998 | 1.16% |
| musl1336 | 0.9908 (17 rounds) | 1.0076 | 1.0020 (17 rounds) | 0.9949 (17 rounds) | 1.0015 (15 rounds) | 1.0014 (17 rounds) | 0.9924 (17 rounds) | 1.0008 (15 rounds) | **0.9989** | 1.0076 | 0.9999 | 3.46% |
| ctest220 | 1.0005 (19 rounds) | 1.0016 (17 rounds) | 1.0091 | 0.9991 (17 rounds) | 1.0078 | 1.0036 (19 rounds) | 1.0073 | 1.0079 | **1.0046** | 1.0091 | 1.0022 | 2.83% |
| raddbg | 0.9914 (17 rounds) | 0.9924 (15 rounds) | 0.9956 (17 rounds) | 0.9933 (17 rounds) | 0.9931 (17 rounds) | 0.9888 (15 rounds) | 0.9935 (15 rounds) | 0.9922 (17 rounds) | **0.9925** | 0.9956 | 0.9995 | 0.63% |
| radbin | 1.0074 | 1.0074 | 1.0067 (first 1.0115) | 1.0153 (first 1.0144) | 1.0076 | 1.0054 (17 rounds) | 1.0087 | 1.0123 (first 1.0142) | **1.0088** | 1.0153 | 0.9990 | 0.57% |
| lnk | 1.0089 | 1.0058 (19 rounds) | 1.0085 | 1.0094 | 1.0071 (23 rounds) | 1.0049 (17 rounds) | 1.0083 | 1.0107 (first 1.0107) | **1.0080** | 1.0107 | 0.9991 | 0.50% |

Timed again with twice the copies:

| cell | ratio | main again | main copies' spread |
| --- | --- | --- | --- |
| radbin at p1056 | 1.0067 | 1.0011 | 0.53% |
| radbin at p1648 | 1.0153 | 0.9999 | 0.16% |
| radbin at p3696 | 1.0123 | 1.0052 | 1.01% |
| lnk at p3696 | 1.0107 | 1.0006 | 0.34% |

**Over the 1% gate**: the slowest placement reads 1.0153.
evidence result speed buster-opt sqlite3 within 1.0088
evidence input sqlite3 14a3058d7a4e2831
evidence result speed buster-opt shell within 1.0097
evidence input shell 3c93cce10b411fd2
evidence result speed buster-opt lua33 within 1.0087
evidence input lua33 ae759aa057977678
evidence result speed buster-opt musl1336 within 1.0076
evidence input musl1336 704cedacf9b758d1
evidence result speed buster-opt ctest220 within 1.0091
evidence input ctest220 0b1828ccf6750458
evidence result speed buster-opt raddbg within 0.9956
evidence input raddbg d2f96b15e8485a8f
evidence result speed buster-opt radbin over 1.0153
evidence input radbin a214c91250be11b5
evidence result speed buster-opt lnk over 1.0107
evidence input lnk cbbd8ebb0ad9d42b

Compared: base `1bdb438aa7c05f66800de37a23d589bd9cc3a8b2` with the tree `70bf4393951fd5be11a5fb63fb966db1c98494a4`, head `21345d6044157a44444db96c7e8b9b62bd014863` with the tree `d830c118f4a9e2232a9b746fe208dfe483e3d4c3`. The manifest `e52fc333c9f88d5d` has the hashes of what was compared.
evidence base 1bdb438aa7c05f66800de37a23d589bd9cc3a8b2 70bf4393951fd5be11a5fb63fb966db1c98494a4
evidence head 21345d6044157a44444db96c7e8b9b62bd014863 d830c118f4a9e2232a9b746fe208dfe483e3d4c3
evidence program base buster-opt+0 0510dafb5586ee76
evidence program base buster-opt+1056 b7551d4a2d2f1db2
evidence program base buster-opt+1648 d70da85dd596085b
evidence program base buster-opt+2112 34ebce4e053ca5e5
evidence program base buster-opt+2640 29199047e7e66208
evidence program base buster-opt+3168 8d6c6052e5d9059d
evidence program base buster-opt+3696 98c1271774ed268d
evidence program base buster-opt+528 1834c09c6d1ce957
evidence program head buster-opt+0 835e9fdcc49aa0db
evidence program head buster-opt+1056 6e0f8cfd1e1a31b5
evidence program head buster-opt+1648 7d3e542f250a9a74
evidence program head buster-opt+2112 3ea8cd8caaff6895
evidence program head buster-opt+2640 d03e43405b380ed7
evidence program head buster-opt+3168 6f6879ea88a7f0cb
evidence program head buster-opt+3696 2393fbc3e63fe4e0
evidence program head buster-opt+528 33529f5987c73f51
evidence end
