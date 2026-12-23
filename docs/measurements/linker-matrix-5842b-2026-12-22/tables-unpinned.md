Runs that exited other than 0: 0 of 17400.

### Over its own last output, one lane, unpinned (median ms)

| Input | bald, morning's | bald, today's | wild | mold | LLD | main | main, equal work | Fastest other | Lead, default options | Lead, equal work |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | --- | ---: | ---: |
| hello, PIE | 3.234 | 3.245 | 2.477 | 3.631 | 7.813 | 0.992 | 0.997 | wild | 2.50x [2.46, 2.55] | 2.52x [2.45, 2.57] |
| hello, static | 5.589 | 5.692 | 5.272 | 7.395 | 10.168 | 2.003 | 2.126 | wild | 2.63x [2.59, 2.66] | 2.49x [2.42, 2.52] |
| SQLite `-O2` | 4.560 | 4.503 | 4.451 | 5.410 | 9.839 | 1.721 | 1.815 | wild | 2.60x [2.56, 2.64] | 2.42x [2.39, 2.48] |
| SQLite `-O2 -g` | 5.572 | 5.409 | 6.668 | 7.170 | 12.266 | 2.409 | 2.494 | baldn | 2.24x [2.22, 2.27] | 2.16x [2.13, 2.19] |
| RAD Debugger `-O0 -g` | 7.792 | 7.503 | 10.105 | 10.123 | 16.619 | 3.433 | 3.826 | baldn | 2.17x [2.15, 2.20] | 1.96x [1.94, 1.98] |
| 512 C objects `-O2` | 85.282 | 67.024 | 134.576 | 94.389 | 103.187 | 42.361 | 44.731 | baldn | 1.59x [1.58, 1.59] | 1.50x [1.50, 1.50] |
| 512 C objects `-O2 -g` | 116.662 | 94.163 | 232.629 | 139.716 | 163.214 | 65.793 | 67.934 | baldn | 1.43x [1.43, 1.44] | 1.39x [1.39, 1.39] |
| buster's 45 objects, static `-g` | 89.871 | 84.531 | 185.073 | 139.484 | 191.339 | 55.361 | 59.247 | baldn | 1.53x [1.52, 1.53] | 1.43x [1.43, 1.43] |
| 128 C++ objects `-O2` | 41.146 | 38.505 | 65.611 | 45.364 | 56.971 | 29.620 | 29.819 | baldn | 1.30x [1.30, 1.30] | 1.29x [1.28, 1.29] |
| 128 C++ objects `-O2 -g` | 222.277 | 245.968 | 420.718 | 274.212 | 435.537 | 152.978 | 149.314 | bald | 1.45x [1.45, 1.46] | 1.49x [1.49, 1.49] |
| Geometric mean | | | | | | | | | 1.88x | 1.80x |

### No output there, one lane, unpinned (median ms)

| Input | bald, morning's | bald, today's | wild | mold | LLD | main | main, equal work | Fastest other | Lead, default options | Lead, equal work |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | --- | ---: | ---: |
### main / this morning's main, paired (below 1: main is faster)

| Input | Output | one lane, unpinned | Equal work: one lane, unpinned |
| --- | --- | ---: | ---: | ---: | ---: |
| hello, PIE | warm | 0.977 [0.944, 0.999] | 0.948 [0.919, 0.979] |
| hello, static | warm | 0.865 [0.847, 0.876] | 0.735 [0.719, 0.745] |
| SQLite `-O2` | warm | 0.975 [0.959, 0.993] | 0.689 [0.676, 0.701] |
| SQLite `-O2 -g` | warm | 0.988 [0.968, 1.005] | 0.744 [0.733, 0.754] |
| RAD Debugger `-O0 -g` | warm | 0.977 [0.960, 0.990] | 0.763 [0.755, 0.770] |
| 512 C objects `-O2` | warm | 0.689 [0.689, 0.691] | 0.502 [0.501, 0.503] |
| 512 C objects `-O2 -g` | warm | 0.779 [0.777, 0.781] | 0.606 [0.605, 0.609] |
| buster's 45 objects, static `-g` | warm | 0.933 [0.932, 0.935] | 0.692 [0.690, 0.693] |
| 128 C++ objects `-O2` | warm | 0.647 [0.644, 0.649] | 0.539 [0.537, 0.542] |
| 128 C++ objects `-O2 -g` | warm | 0.930 [0.928, 0.931] | 0.858 [0.857, 0.860] |
| Geometric mean | warm | 0.867 | 0.696 |

### Second offset / first offset of the same build, paired

| Input | Output | main, one lane, unpinned | this morning's main, one lane, unpinned |
| --- | --- | ---: | ---: | ---: | ---: |
| hello, PIE | warm | 1.012 [0.975, 1.074] | 1.015 [0.983, 1.053] |
| hello, static | warm | 1.004 [0.976, 1.024] | 1.017 [1.002, 1.037] |
| SQLite `-O2` | warm | 1.006 [0.985, 1.029] | 1.012 [0.987, 1.023] |
| SQLite `-O2 -g` | warm | 0.994 [0.977, 1.019] | 1.006 [0.978, 1.039] |
| RAD Debugger `-O0 -g` | warm | 1.003 [0.982, 1.014] | 1.004 [0.989, 1.018] |
| 512 C objects `-O2` | warm | 1.002 [0.998, 1.005] | 0.998 [0.994, 0.999] |
| 512 C objects `-O2 -g` | warm | 1.000 [0.996, 1.004] | 0.999 [0.995, 1.003] |
| buster's 45 objects, static `-g` | warm | 1.000 [0.998, 1.002] | 0.999 [0.995, 1.001] |
| 128 C++ objects `-O2` | warm | 0.999 [0.995, 1.003] | 1.005 [1.001, 1.009] |
| 128 C++ objects `-O2 -g` | warm | 0.998 [0.996, 1.001] | 1.002 [0.999, 1.004] |

### Lanes and equal work on main, paired

| Input | Output | Default lanes / one lane pinned | Equal work / default options, one lane pinned | Equal work / default options, default lanes |
| --- | --- | ---: | ---: | ---: |
