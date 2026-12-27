`buster-wf-opt -O2`, head `8347a33c3` over its base `9dbbb6926` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `26b0a456e832b7d4`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds unless marked. Short runs bound the full ratio below 1.0075 and within 0.50 percentage points of the estimate. Controls and spreads use the observed rounds only.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 1.0026 (13 rounds) | 0.9968 (17 rounds) | 0.9989 (15 rounds) | 1.0000 (15 rounds) | 0.9999 (13 rounds) | 0.9998 (15 rounds) | 1.0003 (15 rounds) | 1.0065 (21 rounds) | **1.0006** | 1.0065 | 1.0003 | 0.54% |
| shell | 1.0015 (15 rounds) | 0.9988 (19 rounds) | 0.9959 (15 rounds) | 0.9984 (15 rounds) | 0.9967 (15 rounds) | 0.9973 (17 rounds) | 1.0008 (15 rounds) | 1.0039 (17 rounds) | **0.9992** | 1.0039 | 1.0000 | 1.08% |
| lua33 | 0.9983 (15 rounds) | 1.0002 (17 rounds) | 0.9978 (15 rounds) | 1.0001 (15 rounds) | 1.0044 (15 rounds) | 1.0005 (15 rounds) | 1.0055 (15 rounds) | 1.0001 (15 rounds) | **1.0009** | 1.0055 | 1.0020 | 1.59% |
| musl1336 | 0.9956 (first 1.0133) | 1.0024 (19 rounds) | 1.0017 (15 rounds) | 1.0007 (17 rounds) | 1.0113 (first 1.0148) | 0.9972 (17 rounds) | 1.0061 (23 rounds) | 1.0016 (17 rounds) | **1.0021** | 1.0113 | 0.9999 | 1.23% |
| ctest220 | 1.0005 (19 rounds) | 1.0052 (first 1.0165) | 0.9991 (19 rounds) | 1.0011 (17 rounds) | 1.0063 (23 rounds) | 0.9982 (17 rounds) | 1.0054 (21 rounds) | 1.0012 (17 rounds) | **1.0021** | 1.0063 | 1.0013 | 1.00% |
| raddbg | 1.0005 (19 rounds) | 0.9963 (15 rounds) | 0.9999 (13 rounds) | 1.0008 (15 rounds) | 0.9991 (15 rounds) | 1.0006 (13 rounds) | 1.0016 (15 rounds) | 1.0018 (15 rounds) | **1.0001** | 1.0018 | 0.9995 | 0.82% |
| radbin | 1.0023 (17 rounds) | 0.9970 (19 rounds) | 1.0034 (17 rounds) | 1.0041 (15 rounds) | 0.9993 (15 rounds) | 0.9976 (15 rounds) | 1.0023 (15 rounds) | 1.0052 (15 rounds) | **1.0014** | 1.0052 | 0.9997 | 0.39% |
| lnk | 1.0014 (17 rounds) | 1.0007 (13 rounds) | 1.0023 (15 rounds) | 1.0017 (15 rounds) | 0.9982 (15 rounds) | 0.9986 (15 rounds) | 1.0020 (15 rounds) | 1.0055 | **1.0013** | 1.0055 | 1.0006 | 0.42% |

Timed again with twice the copies:

| cell | ratio | main again | main copies' spread |
| --- | --- | --- | --- |
| musl1336 at p0 | 0.9956 | 0.9975 | 0.73% |
| musl1336 at p2112 | 1.0113 | 0.9982 | 0.75% |
| ctest220 at p528 | 1.0052 | 0.9995 | 0.36% |

**Over the 1% gate**: the slowest placement reads 1.0113.
evidence result speed buster-wf-opt sqlite3 within 1.0065
evidence input sqlite3 14a3058d7a4e2831
evidence result speed buster-wf-opt shell within 1.0039
evidence input shell 3c93cce10b411fd2
evidence result speed buster-wf-opt lua33 within 1.0055
evidence input lua33 ae759aa057977678
evidence result speed buster-wf-opt musl1336 over 1.0113
evidence input musl1336 704cedacf9b758d1
evidence result speed buster-wf-opt ctest220 within 1.0063
evidence input ctest220 0b1828ccf6750458
evidence result speed buster-wf-opt raddbg within 1.0018
evidence input raddbg d2f96b15e8485a8f
evidence result speed buster-wf-opt radbin within 1.0052
evidence input radbin a214c91250be11b5
evidence result speed buster-wf-opt lnk within 1.0055
evidence input lnk cbbd8ebb0ad9d42b

Compared: base `9dbbb6926afef8fee1567daf70ce0c28afa4497a` with the tree `a3c46a5d4958ec12dd2383f7b61af37a7e76df11`, head `8347a33c338bb8c4175055fc5f51eacc093f9fd4` with the tree `0d3065d4c436c99e80f9e04774f7d870a5b8086e`. The manifest `26b0a456e832b7d4` has the hashes of what was compared.
evidence base 9dbbb6926afef8fee1567daf70ce0c28afa4497a a3c46a5d4958ec12dd2383f7b61af37a7e76df11
evidence head 8347a33c338bb8c4175055fc5f51eacc093f9fd4 0d3065d4c436c99e80f9e04774f7d870a5b8086e
evidence program base buster-wf-opt+0 cacfda2f7a0a11b3
evidence program base buster-wf-opt+1056 b642320888787299
evidence program base buster-wf-opt+1584 42a71452180ccb8e
evidence program base buster-wf-opt+2112 1b2531274575f074
evidence program base buster-wf-opt+2640 3d8a86383c30c74d
evidence program base buster-wf-opt+3168 3d13794689c3abb0
evidence program base buster-wf-opt+3696 6f5220fe1b0019e8
evidence program base buster-wf-opt+528 33467560e561c45a
evidence program head buster-wf-opt+0 7d9932a80b4269a0
evidence program head buster-wf-opt+1056 cf5a3e49170ca02d
evidence program head buster-wf-opt+1584 1db8d9be784415a7
evidence program head buster-wf-opt+2112 6db61be2fd4cec1d
evidence program head buster-wf-opt+2640 ace334ccca2ab65e
evidence program head buster-wf-opt+3168 7d123f047e59cadd
evidence program head buster-wf-opt+3696 8451e40c4b57813b
evidence program head buster-wf-opt+528 c2284ba6cf0919e4
evidence end
