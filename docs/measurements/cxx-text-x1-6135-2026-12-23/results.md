## Text: whole processes, medians of 8 placements

| Unit | Tokens | X1, user cycles a token | X0's prototype | X1, instructions a token | X1, mispredicts a token | X1, kernel M cycles | X0 | X1, page faults | X0 |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| containers | 371,722 | 28.8 | 34.9 | 73.2 | 0.270 | 4.2 | 4.6 | 151 | 972 |
| regex | 354,100 | 28.2 | 32.8 | 70.7 | 0.272 | 3.9 | 4.0 | 149 | 679 |
| ranges | 398,487 | 25.3 | 29.4 | 65.4 | 0.239 | 3.5 | 3.8 | 156 | 705 |
| fmt | 314,821 | 43.8 | 41.5 | 128.5 | 0.395 | 3.6 | 3.9 | 156 | 722 |
| llvm | 597,689 | 32.0 | 36.4 | 85.5 | 0.297 | 5.9 | 6.6 | 196 | 1089 |
| pugixml | 297,361 | 45.1 | 37.1 | 132.5 | 0.410 | 3.7 | 3.2 | 164 | 239 |
| APInt | 412,291 | 40.1 | 34.8 | 116.0 | 0.360 | 4.7 | 4.4 | 182 | 473 |
| SourceMgr | 386,189 | 33.5 | 37.7 | 84.8 | 0.332 | 4.7 | 5.1 | 166 | 863 |
| json | 574,744 | 34.0 | 34.0 | 98.3 | 0.305 | 5.5 | 6.0 | 266 | 1153 |
| Instructions | 730,448 | 36.5 | 37.5 | 110.0 | 0.282 | 6.6 | 7.1 | 239 | 862 |
| AsmWriter | 744,532 | 37.0 | 37.4 | 110.2 | 0.295 | 6.7 | 7.3 | 242 | 916 |
| LoopInfo | 790,845 | 31.6 | 35.6 | 89.3 | 0.282 | 7.1 | 9.3 | 237 | 1773 |
| Verifier | 980,184 | 38.7 | 37.2 | 119.8 | 0.295 | 8.2 | 10.1 | 270 | 1251 |
| ScalarEvolution | 935,330 | 30.0 | 30.3 | 85.8 | 0.258 | 7.6 | 8.5 | 263 | 1111 |
| SimplifyCFG | 927,306 | 34.4 | 32.4 | 103.7 | 0.284 | 7.8 | 9.2 | 262 | 1220 |
| GVN | 891,185 | 30.8 | 31.2 | 86.5 | 0.270 | 7.6 | 9.0 | 253 | 1195 |
| ValueTracking | 895,531 | 31.0 | 31.5 | 87.2 | 0.267 | 7.7 | 8.8 | 271 | 1151 |
| **All** | 10,602,765 | **33.8** | 34.4 | 97.0 | 0.292 | 99.3 | 111.0 | 3623 | 16374 |

By placement, X1's user cycles a token over all units: 0: 33.76, 528: 33.84, 1056: 33.76, 1584: 33.75, 2112: 33.95, 2640: 33.95, 3168: 33.76, 3696: 33.66
X0's prototype: 0: 34.51, 528: 34.18, 1056: 34.51, 1584: 34.40, 2112: 34.50, 2640: 34.33, 3168: 34.30, 3696: 34.43
User and kernel cycles of a process at 5.46 GHz, ms: containers 2.7, regex 2.5, ranges 2.5, fmt 3.2, llvm 4.6, pugixml 3.1, APInt 3.9, SourceMgr 3.2, json 4.6, Instructions 6.1, AsmWriter 6.3, LoopInfo 5.9, Verifier 8.5, ScalarEvolution 6.5, SimplifyCFG 7.3, GVN 6.4, ValueTracking 6.5

## Index: --index less --text, medians of 8 placements

| Unit | Rows | User M cycles | A row: cycles | instructions | mispredicts | Kernel M cycles |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| containers | 6,439 | 1.88 | 292 | 812 | 3.8 | -0.19 |
| regex | 5,841 | 1.91 | 327 | 863 | 4.0 | 0.00 |
| ranges | 6,271 | 1.94 | 309 | 830 | 3.9 | -0.02 |
| fmt | 6,989 | 1.84 | 264 | 796 | 2.9 | -0.01 |
| llvm | 8,804 | 2.56 | 290 | 820 | 3.5 | -0.07 |
| pugixml | 6,840 | 1.73 | 253 | 778 | 2.7 | -0.00 |
| APInt | 7,894 | 2.24 | 284 | 839 | 3.1 | -0.02 |
| SourceMgr | 6,828 | 2.17 | 318 | 853 | 4.0 | 0.03 |
| json | 9,357 | 2.83 | 303 | 893 | 3.2 | 0.02 |
| Instructions | 11,281 | 3.17 | 281 | 795 | 3.0 | 0.07 |
| AsmWriter | 10,984 | 3.04 | 277 | 784 | 3.0 | 0.02 |
| LoopInfo | 10,803 | 3.27 | 303 | 834 | 3.5 | 0.06 |
| Verifier | 19,541 | 4.37 | 224 | 637 | 2.1 | 0.61 |
| ScalarEvolution | 12,381 | 4.26 | 344 | 891 | 3.3 | 0.75 |
| SimplifyCFG | 13,453 | 4.08 | 303 | 816 | 3.0 | 0.71 |
| GVN | 12,725 | 3.91 | 308 | 815 | 3.2 | 0.75 |
| ValueTracking | 17,853 | 3.98 | 223 | 593 | 2.2 | 0.70 |
| **All** | 174,284 | 49.4 | **283** | 783 | 3.0 | 3.4 |

## Small units: 200 runs each

| Unit | Mode | User K cycles | Kernel K cycles | Page faults | Both at 5.46 GHz, ms |
| --- | --- | ---: | ---: | ---: | ---: |
| none | text | 140 | 759 | 45 | 0.165 |
| none | index | 146 | 752 | 50 | 0.165 |
| cstdio | text | 1063 | 1293 | 82 | 0.431 |
| cstdio | index | 1138 | 1314 | 96 | 0.449 |
| vector | text | 3554 | 1928 | 118 | 1.004 |
| vector | index | 4330 | 1963 | 118 | 1.153 |
| containers | text | 10551 | 3843 | 147 | 2.636 |
| containers | index | 12545 | 3966 | 147 | 3.024 |

## 2 MiB pages

```
# [always] madvise never always defer defer+madvise [madvise] never
none text 602 2 MiB pages in 100 processes
none index 600 2 MiB pages in 100 processes
cstdio text 700 2 MiB pages in 100 processes
cstdio index 700 2 MiB pages in 100 processes
vector text 900 2 MiB pages in 100 processes
vector index 900 2 MiB pages in 100 processes
containers text 1000 2 MiB pages in 100 processes
containers index 1000 2 MiB pages in 100 processes
```
