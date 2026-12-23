## Text: whole processes, medians of 8 placements

| Unit | Tokens | X1, user cycles a token | X0's prototype | X1, instructions a token | X1, mispredicts a token | X1, kernel M cycles | X0 | X1, page faults | X0 |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| containers | 371,722 | 29.0 | 34.9 | 74.5 | 0.270 | 4.2 | 4.6 | 151 | 972 |
| regex | 354,100 | 28.5 | 32.8 | 72.1 | 0.272 | 4.0 | 4.0 | 149 | 679 |
| ranges | 398,487 | 25.5 | 29.3 | 66.5 | 0.239 | 3.5 | 3.8 | 156 | 705 |
| fmt | 314,821 | 44.1 | 41.5 | 130.5 | 0.397 | 3.6 | 3.9 | 156 | 722 |
| llvm | 597,689 | 32.2 | 36.5 | 86.8 | 0.297 | 5.7 | 6.6 | 196 | 1089 |
| pugixml | 297,361 | 45.4 | 37.1 | 134.5 | 0.413 | 3.7 | 3.2 | 164 | 239 |
| APInt | 412,291 | 40.4 | 34.7 | 117.7 | 0.362 | 4.7 | 4.4 | 182 | 474 |
| SourceMgr | 386,189 | 33.8 | 37.7 | 86.1 | 0.332 | 4.7 | 5.1 | 166 | 863 |
| json | 574,744 | 34.1 | 34.0 | 99.8 | 0.306 | 5.4 | 6.1 | 266 | 1153 |
| Instructions | 730,448 | 36.7 | 37.5 | 111.5 | 0.282 | 6.6 | 7.2 | 239 | 862 |
| AsmWriter | 744,532 | 37.3 | 37.4 | 111.7 | 0.295 | 6.8 | 7.3 | 242 | 916 |
| LoopInfo | 790,845 | 31.9 | 35.7 | 90.6 | 0.282 | 7.1 | 9.2 | 237 | 1773 |
| Verifier | 980,184 | 39.0 | 37.2 | 121.4 | 0.296 | 8.3 | 10.1 | 270 | 1251 |
| ScalarEvolution | 935,330 | 30.2 | 30.3 | 87.0 | 0.259 | 7.6 | 8.5 | 263 | 1111 |
| SimplifyCFG | 927,306 | 34.7 | 32.4 | 105.2 | 0.285 | 7.8 | 9.2 | 262 | 1220 |
| GVN | 891,185 | 31.0 | 31.3 | 87.7 | 0.271 | 7.7 | 9.0 | 253 | 1195 |
| ValueTracking | 895,531 | 31.3 | 31.6 | 88.6 | 0.267 | 7.7 | 8.8 | 271 | 1151 |
| **All** | 10,602,765 | **34.1** | 34.5 | 98.4 | 0.292 | 99.2 | 111.2 | 3622 | 16374 |

By placement, X1's user cycles a token over all units: 0: 34.21, 528: 34.02, 1056: 34.16, 1584: 34.01, 2112: 34.13, 2640: 34.09, 3168: 33.99, 3696: 33.99
X0's prototype: 0: 34.46, 528: 34.22, 1056: 34.58, 1584: 34.46, 2112: 34.48, 2640: 34.27, 3168: 34.35, 3696: 34.46
User and kernel cycles of a process at 5.46 GHz, ms: containers 2.7, regex 2.6, ranges 2.5, fmt 3.2, llvm 4.6, pugixml 3.1, APInt 3.9, SourceMgr 3.2, json 4.6, Instructions 6.1, AsmWriter 6.3, LoopInfo 5.9, Verifier 8.5, ScalarEvolution 6.6, SimplifyCFG 7.3, GVN 6.5, ValueTracking 6.5

## Index: --index less --text, medians of 8 placements

| Unit | Rows | User M cycles | A row: cycles | instructions | mispredicts | Kernel M cycles |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| containers | 6,439 | 1.89 | 294 | 812 | 3.8 | -0.16 |
| regex | 5,841 | 1.89 | 324 | 863 | 4.0 | 0.02 |
| ranges | 6,271 | 1.93 | 308 | 830 | 3.9 | 0.01 |
| fmt | 6,989 | 1.86 | 266 | 796 | 2.9 | 0.04 |
| llvm | 8,804 | 2.57 | 292 | 820 | 3.4 | -0.13 |
| pugixml | 6,840 | 1.74 | 254 | 778 | 2.7 | -0.02 |
| APInt | 7,894 | 2.24 | 283 | 839 | 3.1 | -0.05 |
| SourceMgr | 6,828 | 2.16 | 316 | 853 | 3.9 | 0.01 |
| json | 9,357 | 2.82 | 301 | 893 | 3.2 | -0.00 |
| Instructions | 11,281 | 3.15 | 280 | 795 | 3.0 | 0.07 |
| AsmWriter | 10,984 | 3.07 | 280 | 784 | 3.1 | -0.02 |
| LoopInfo | 10,803 | 3.28 | 303 | 834 | 3.5 | 0.03 |
| Verifier | 19,541 | 4.44 | 227 | 637 | 2.1 | 0.66 |
| ScalarEvolution | 12,381 | 4.27 | 345 | 891 | 3.3 | 0.75 |
| SimplifyCFG | 13,453 | 4.07 | 302 | 816 | 2.9 | 0.72 |
| GVN | 12,725 | 3.92 | 308 | 815 | 3.2 | 0.77 |
| ValueTracking | 17,853 | 3.93 | 220 | 593 | 2.2 | 0.75 |
| **All** | 174,284 | 49.3 | **283** | 783 | 3.0 | 3.5 |

## Small units: 200 runs each

| Unit | Mode | User K cycles | Kernel K cycles | Page faults | Both at 5.46 GHz, ms |
| --- | --- | ---: | ---: | ---: | ---: |
| none | text | 142 | 769 | 46 | 0.167 |
| none | index | 146 | 751 | 51 | 0.164 |
| cstdio | text | 1062 | 1297 | 83 | 0.432 |
| cstdio | index | 1149 | 1313 | 97 | 0.451 |
| vector | text | 3612 | 1928 | 120 | 1.015 |
| vector | index | 4391 | 1951 | 120 | 1.162 |
| containers | text | 10730 | 3843 | 149 | 2.669 |
| containers | index | 12708 | 3925 | 149 | 3.046 |

## 2 MiB pages

```
# [always] madvise never always defer defer+madvise [madvise] never
none text 600 2 MiB pages in 100 processes
none index 600 2 MiB pages in 100 processes
cstdio text 700 2 MiB pages in 100 processes
cstdio index 700 2 MiB pages in 100 processes
vector text 900 2 MiB pages in 100 processes
vector index 900 2 MiB pages in 100 processes
containers text 1000 2 MiB pages in 100 processes
containers index 1000 2 MiB pages in 100 processes
```
