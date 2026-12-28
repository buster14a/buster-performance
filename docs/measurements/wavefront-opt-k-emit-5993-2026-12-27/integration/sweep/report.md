`buster-opt -O2`, head `22a95ad53` over its base `efa06771c` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `d501f30091d0c1b0`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds unless marked. Short runs bound the full ratio below 1.0075 and within 0.50 percentage points of the estimate. Controls and spreads use the observed rounds only.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 0.9745 (15 rounds) | 0.9746 (15 rounds) | 0.9745 (15 rounds) | 0.9748 (15 rounds) | 0.9744 (15 rounds) | 0.9752 (13 rounds) | 0.9736 (15 rounds) | 0.9734 (13 rounds) | **0.9744** | 0.9752 | 1.0016 | 0.73% |
| shell | 0.9775 (17 rounds) | 0.9785 (15 rounds) | 0.9766 (15 rounds) | 0.9781 (15 rounds) | 0.9807 (15 rounds) | 0.9779 (15 rounds) | 0.9786 (15 rounds) | 0.9768 (15 rounds) | **0.9781** | 0.9807 | 1.0004 | 0.73% |
| lua33 | 0.9886 (15 rounds) | 0.9887 (15 rounds) | 0.9840 (17 rounds) | 0.9858 (15 rounds) | 0.9881 (13 rounds) | 0.9879 (15 rounds) | 0.9858 (13 rounds) | 0.9886 (15 rounds) | **0.9872** | 0.9887 | 0.9993 | 0.30% |
| musl1336 | 0.9936 (17 rounds) | 0.9989 (17 rounds) | 0.9938 (15 rounds) | 1.0095 | 0.9931 (15 rounds) | 0.9949 (17 rounds) | 0.9903 (15 rounds) | 0.9931 (17 rounds) | **0.9959** | 1.0095 | 1.0016 | 3.09% |
| ctest220 | 0.9915 (19 rounds) | 0.9886 (17 rounds) | 0.9914 (17 rounds) | 0.9911 (19 rounds) | 0.9958 (19 rounds) | 0.9912 (19 rounds) | 0.9913 (19 rounds) | 0.9916 (19 rounds) | **0.9916** | 0.9958 | 1.0010 | 1.36% |
| raddbg | 0.9809 (15 rounds) | 0.9821 (15 rounds) | 0.9814 (15 rounds) | 0.9793 (17 rounds) | 0.9831 (15 rounds) | 0.9815 (15 rounds) | 0.9827 (15 rounds) | 0.9744 (13 rounds) | **0.9807** | 0.9831 | 1.0013 | 0.80% |
| radbin | 0.9820 (23 rounds) | 0.9807 (15 rounds) | 0.9821 (17 rounds) | 0.9766 (15 rounds) | 0.9823 (17 rounds) | 0.9801 (19 rounds) | 0.9784 (15 rounds) | 0.9756 (15 rounds) | **0.9797** | 0.9823 | 0.9992 | 0.48% |
| lnk | 0.9784 (13 rounds) | 0.9778 (15 rounds) | 0.9786 (17 rounds) | 0.9792 (13 rounds) | 0.9813 (13 rounds) | 0.9794 (15 rounds) | 0.9798 (15 rounds) | 0.9749 (19 rounds) | **0.9787** | 0.9813 | 0.9987 | 0.96% |

Within the 1% gate: the slowest placement reads 1.0095.
evidence result speed buster-opt sqlite3 within 0.9752
evidence input sqlite3 14a3058d7a4e2831
evidence result speed buster-opt shell within 0.9807
evidence input shell 3c93cce10b411fd2
evidence result speed buster-opt lua33 within 0.9887
evidence input lua33 ae759aa057977678
evidence result speed buster-opt musl1336 within 1.0095
evidence input musl1336 704cedacf9b758d1
evidence result speed buster-opt ctest220 within 0.9958
evidence input ctest220 0b1828ccf6750458
evidence result speed buster-opt raddbg within 0.9831
evidence input raddbg d2f96b15e8485a8f
evidence result speed buster-opt radbin within 0.9823
evidence input radbin a214c91250be11b5
evidence result speed buster-opt lnk within 0.9813
evidence input lnk cbbd8ebb0ad9d42b

Compared: base `efa06771c645c3a8c8e7e46de0f3f26d1d9bf397` with the tree `56ecad1dc9487b22e6404a242d81343bc51a5603`, head `22a95ad5321bc102f9ee048e9598ae31f372b9cd` with the tree `684a2fb6362cc9a3b50c98cc5dca73ed402e5dc8`. The manifest `d501f30091d0c1b0` has the hashes of what was compared.
evidence base efa06771c645c3a8c8e7e46de0f3f26d1d9bf397 56ecad1dc9487b22e6404a242d81343bc51a5603
evidence head 22a95ad5321bc102f9ee048e9598ae31f372b9cd 684a2fb6362cc9a3b50c98cc5dca73ed402e5dc8
evidence program base buster-opt+0 8a7117383f487756
evidence program base buster-opt+1056 140fa159a0905b81
evidence program base buster-opt+1584 0bf28876b9436b03
evidence program base buster-opt+2112 1cef1994738ec1a5
evidence program base buster-opt+2640 650f43aadc9a0195
evidence program base buster-opt+3168 08c29d2828754bf6
evidence program base buster-opt+3696 ff947ef7579a5afe
evidence program base buster-opt+528 29f2615b15165a48
evidence program head buster-opt+0 ae400ce01ef9f615
evidence program head buster-opt+1056 4ee272bc2057e82c
evidence program head buster-opt+1584 71a251996fb2bb5c
evidence program head buster-opt+2112 80986d46a0a21c49
evidence program head buster-opt+2640 6a4ec27e442fa570
evidence program head buster-opt+3168 9a8a5525ab2706dc
evidence program head buster-opt+3696 90e861cf80ab5a6a
evidence program head buster-opt+528 1096ec3f1e9f3b92
evidence end
