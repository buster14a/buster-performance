`buster-opt -O2`, head `de668fe2d` over its base `7109e7957` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `09751a7fc5eeeaeb`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds unless marked. Short runs bound the full ratio below 1.0075 and within 0.50 percentage points of the estimate. Controls and spreads use the observed rounds only.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 0.9689 (17 rounds) | 0.9708 (15 rounds) | 0.9741 (15 rounds) | 0.9694 (15 rounds) | 0.9713 (15 rounds) | 0.9753 (15 rounds) | 0.9790 (15 rounds) | 0.9720 (15 rounds) | **0.9726** | 0.9790 | 0.9999 | 1.49% |
| shell | 0.9507 (19 rounds) | 0.9448 (21 rounds) | 0.9525 (15 rounds) | 0.9487 (17 rounds) | 0.9500 (15 rounds) | 0.9547 (15 rounds) | 0.9600 (15 rounds) | 0.9504 (15 rounds) | **0.9515** | 0.9600 | 1.0055 | 1.73% |
| lua33 | 0.9181 (15 rounds) | 0.9173 (17 rounds) | 0.9261 (17 rounds) | 0.9178 (15 rounds) | 0.9215 (15 rounds) | 0.9224 (15 rounds) | 0.9288 (15 rounds) | 0.9190 (15 rounds) | **0.9214** | 0.9288 | 1.0016 | 0.79% |
| musl1336 | 0.9640 (17 rounds) | 0.9615 (17 rounds) | 0.9609 (17 rounds) | 0.9576 (17 rounds) | 0.9618 (17 rounds) | 0.9602 (17 rounds) | 0.9713 (17 rounds) | 0.9575 (17 rounds) | **0.9618** | 0.9713 | 1.0004 | 1.11% |
| ctest220 | 0.9074 (21 rounds) | 0.9105 (21 rounds) | 0.9058 (19 rounds) | 0.9080 (19 rounds) | 0.9099 (19 rounds) | 0.9059 (19 rounds) | 0.9092 (17 rounds) | 0.9054 (19 rounds) | **0.9078** | 0.9105 | 1.0053 | 1.25% |
| raddbg | 0.9758 (17 rounds) | 0.9734 (15 rounds) | 0.9755 (17 rounds) | 0.9718 (17 rounds) | 0.9788 (15 rounds) | 0.9771 (17 rounds) | 0.9757 (17 rounds) | 0.9768 (17 rounds) | **0.9756** | 0.9788 | 0.9984 | 0.75% |
| radbin | 0.9685 (17 rounds) | 0.9724 (15 rounds) | 0.9708 (21 rounds) | 0.9720 (21 rounds) | 0.9705 (19 rounds) | 0.9712 (15 rounds) | 0.9690 (17 rounds) | 0.9689 (21 rounds) | **0.9704** | 0.9724 | 0.9986 | 0.67% |
| lnk | 0.9764 (15 rounds) | 0.9773 (15 rounds) | 0.9767 (15 rounds) | 0.9751 (15 rounds) | 0.9791 (15 rounds) | 0.9809 (15 rounds) | 0.9797 (15 rounds) | 0.9754 (15 rounds) | **0.9776** | 0.9809 | 0.9993 | 0.78% |

Within the 1% gate: the slowest placement reads 0.9809.
evidence result speed buster-opt sqlite3 within 0.9790
evidence input sqlite3 14a3058d7a4e2831
evidence result speed buster-opt shell within 0.9600
evidence input shell 3c93cce10b411fd2
evidence result speed buster-opt lua33 within 0.9288
evidence input lua33 ae759aa057977678
evidence result speed buster-opt musl1336 within 0.9713
evidence input musl1336 704cedacf9b758d1
evidence result speed buster-opt ctest220 within 0.9105
evidence input ctest220 0b1828ccf6750458
evidence result speed buster-opt raddbg within 0.9788
evidence input raddbg d2f96b15e8485a8f
evidence result speed buster-opt radbin within 0.9724
evidence input radbin a214c91250be11b5
evidence result speed buster-opt lnk within 0.9809
evidence input lnk cbbd8ebb0ad9d42b

Compared: base `7109e7957352fce413a88e0d70af7350702b52c7` with the tree `73b02780eb391c1faddcc5d5a7695170835906ce`, head `de668fe2df64decc7c7b2802797aa0aa4f2637cc` with the tree `95b598c90d4834332973211864171cbed1eb7808`. The manifest `09751a7fc5eeeaeb` has the hashes of what was compared.
evidence base 7109e7957352fce413a88e0d70af7350702b52c7 73b02780eb391c1faddcc5d5a7695170835906ce
evidence head de668fe2df64decc7c7b2802797aa0aa4f2637cc 95b598c90d4834332973211864171cbed1eb7808
evidence program base buster-opt+0 874bb9aa75373059
evidence program base buster-opt+1056 18e60963a0388c39
evidence program base buster-opt+1584 633f599092e01fc9
evidence program base buster-opt+2112 8212d81b03a649bc
evidence program base buster-opt+2640 8a23beb5ed76f9c1
evidence program base buster-opt+3168 d7af4d5d2e793623
evidence program base buster-opt+3696 bf33f386a09fb1cf
evidence program base buster-opt+528 c2f9f60f37afb744
evidence program head buster-opt+0 fed3e8b5f4f67a1e
evidence program head buster-opt+1056 9e2f875da4695a43
evidence program head buster-opt+1584 97f09681dba7ad7b
evidence program head buster-opt+2112 26a5ef1024c6d822
evidence program head buster-opt+2640 4285da9bd2c23056
evidence program head buster-opt+3168 b9b75183b1aeb34c
evidence program head buster-opt+3696 99e00a83ba6ed0c2
evidence program head buster-opt+528 4b9acbbd9992e83f
evidence end
