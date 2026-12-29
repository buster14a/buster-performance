# 127 parameters, 63 nested structures and 12 declarator levels

What slice T5 of [buster#6202](https://github.com/buster14a/buster/issues/6202)
([buster#6689](https://github.com/buster14a/buster/pull/6689)) costs the two drivers' compile time on the 9700X.
`wf_bench --sweep` over five corpora and eight code placements, head `20309137b` over base `02fd8c2d1`. A value over 1 means
that the head is slower. Both drivers are within the 1% gate.

The pull request merged `main`'s `5204aa485` after the comparison was sent, so the timed head isn't the merged one.

## `buster-cc`

Manifest `07a6539b62c4dd4b`, files in `sweep-20309137b-cc/`. Lua at p2112 read 1.0106 first and 1.0069 when timed again.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 0.9930 (15 rounds) | 1.0034 (15 rounds) | 1.0035 (17 rounds) | 1.0064 (21 rounds) | 1.0090 | 1.0012 (15 rounds) | 1.0053 (21 rounds) | 1.0031 (19 rounds) | **1.0031** | 1.0090 | 1.0025 | 2.82% |
| shell | 1.0027 (17 rounds) | 0.9930 (17 rounds) | 1.0017 (19 rounds) | 0.9997 (17 rounds) | 1.0057 (21 rounds) | 1.0024 (17 rounds) | 1.0014 (17 rounds) | 1.0016 (17 rounds) | **1.0010** | 1.0057 | 1.0013 | 1.13% |
| lua33 | 0.9977 (15 rounds) | 0.9986 (15 rounds) | 0.9997 (15 rounds) | 0.9956 (15 rounds) | 1.0069 (first 1.0106) | 1.0092 | 1.0021 (15 rounds) | 1.0002 (15 rounds) | **1.0013** | 1.0092 | 1.0003 | 0.65% |
| musl1336 | 0.9951 (15 rounds) | 0.9972 (15 rounds) | 1.0021 (15 rounds) | 0.9950 (15 rounds) | 1.0017 (17 rounds) | 1.0075 | 1.0022 (15 rounds) | 0.9978 (17 rounds) | **0.9998** | 1.0075 | 0.9997 | 0.79% |
| ctest220 | 0.9995 (15 rounds) | 1.0014 (17 rounds) | 1.0019 (19 rounds) | 1.0022 (21 rounds) | 1.0071 (23 rounds) | 0.9953 (21 rounds) | 0.9926 (23 rounds) | 1.0047 (19 rounds) | **1.0006** | 1.0071 | 1.0033 | 1.39% |

## `buster-opt`

Manifest `7ced7770d8ca16d1`, files in `sweep-20309137b-opt/`.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 1.0014 (15 rounds) | 1.0052 (17 rounds) | 1.0014 (21 rounds) | 1.0011 (15 rounds) | 0.9981 (15 rounds) | 1.0039 (15 rounds) | 1.0022 (17 rounds) | 0.9958 (15 rounds) | **1.0011** | 1.0052 | 1.0014 | 0.71% |
| shell | 1.0009 (17 rounds) | 1.0025 (15 rounds) | 1.0025 (15 rounds) | 1.0009 (17 rounds) | 1.0027 (15 rounds) | 0.9992 (17 rounds) | 1.0011 (17 rounds) | 0.9973 (15 rounds) | **1.0009** | 1.0027 | 1.0007 | 0.60% |
| lua33 | 1.0060 (19 rounds) | 1.0072 (21 rounds) | 1.0016 (17 rounds) | 1.0013 (15 rounds) | 0.9990 (15 rounds) | 1.0042 (17 rounds) | 0.9994 (15 rounds) | 0.9946 (15 rounds) | **1.0017** | 1.0072 | 0.9989 | 1.20% |
| musl1336 | 1.0023 (17 rounds) | 0.9990 (19 rounds) | 1.0089 | 1.0006 (17 rounds) | 1.0007 (17 rounds) | 0.9884 (17 rounds) | 0.9943 (15 rounds) | 0.9952 (15 rounds) | **0.9987** | 1.0089 | 1.0014 | 1.14% |
| ctest220 | 1.0071 | 1.0008 (21 rounds) | 1.0035 (19 rounds) | 1.0012 (19 rounds) | 0.9956 (17 rounds) | 1.0097 | 1.0002 (19 rounds) | 1.0075 | **1.0032** | 1.0097 | 1.0010 | 1.21% |
