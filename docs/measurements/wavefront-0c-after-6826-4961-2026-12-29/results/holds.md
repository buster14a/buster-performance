
### `base1`

**A** = `A` (main 46d2a75a, baseline A until 06:20); **B** = `B` (#6826 at 18aed4fd, baseline B until 06:20).

| row | A ms |B | rounds |
|---|---:|---:|---:|
| ctest220 | 2.656 | 1.000 | 1 |
| lua33 | 7.594 | 1.184 | 1 |
| musl1336 | 25.295 | 1.342 | 1 |
| sqlite3 | 9.332 | 1.008 | 1 |
| shell | 3.505 | 1.000 | 1 |
| geometric mean | | 1.099 | |

### `base2`

**A** = `A` (main 46d2a75a, baseline A until 06:20); **B** = `B` (#6826 at 18aed4fd, baseline B until 06:20); **order** = `order` (B with an order of whole functions); **bolt** = `bolt` (B with the block layout that BOLT makes).

| row | A ms |B | order | bolt | rounds |
|---|---:|---:|---:|---:|---:|
| ctest220 | 2.847 | 1.053 | 1.016 | 1.098 | 57 |
| lua33 | 7.675 | 1.206 | 1.206 | 1.226 | 57 |
| musl1336 | 24.926 | 1.385 | 1.382 | 1.409 | 57 |
| sqlite3 | 9.370 | 1.016 | 1.015 | 1.030 | 57 |
| shell | 3.584 | 1.027 | 1.025 | 1.045 | 57 |
| raddbg | 36.137 | 1.017 | 1.017 | 1.029 | 57 |
| radbin | 10.252 | 1.007 | 1.007 | 1.025 | 57 |
| lnk | 13.321 | 1.008 | 1.009 | 1.024 | 57 |
| ctest220:1 | 31.470 | 1.112 | 1.109 | 1.120 | 57 |
| lua33:1 | 26.022 | 1.040 | 1.045 | 1.070 | 57 |
| musl1336:4 | 79.679 | 1.120 | 1.136 | 1.146 | 57 |
| geometric mean | | 1.085 | 1.083 | 1.106 | |

### `h4`

**A** = `A` (main 46d2a75a, baseline A until 06:20); **B** = `B` (#6826 at 18aed4fd, baseline B until 06:20); **wl** = `wl` (not reconstructed); **wm** = `wm` (not reconstructed); **ld2** = `ld2` (b9af39e7 (built 05:43 UTC: "Build and count the second version on shell")).

| row | A ms |B | wl | wm | ld2 | rounds |
|---|---:|---:|---:|---:|---:|---:|
| ctest220 | 2.756 | 1.028 | 1.020 | 1.037 | 1.040 | 58 |
| lua33 | 7.681 | 1.195 | 1.208 | 1.203 | 1.200 | 58 |
| musl1336 | 24.951 | 1.383 | 1.395 | 1.378 | 1.393 | 58 |
| sqlite3 | 9.340 | 1.013 | 1.028 | 1.013 | 0.990 | 58 |
| shell | 3.598 | 1.030 | 1.035 | 1.024 | 1.008 | 58 |
| raddbg | 36.172 | 1.016 | 1.033 | 1.019 | 1.013 | 58 |
| radbin | 10.249 | 1.006 | 1.022 | 1.007 | 0.987 | 58 |
| lnk | 13.381 | 1.008 | 1.027 | 1.007 | 0.996 | 58 |
| ctest220:1 | 31.397 | 1.113 | 1.106 | 1.140 | 1.117 | 58 |
| lua33:1 | 26.013 | 1.046 | 1.052 | 1.047 | 1.029 | 58 |
| musl1336:4 | 79.926 | 1.118 | 1.123 | 1.143 | 1.144 | 58 |
| geometric mean | | 1.082 | 1.090 | 1.087 | 1.077 | |

### `h5`

**B** = `B` (#6826 at 18aed4fd, baseline B until 06:20); **ni3** = `ni3` (b9af39e7 (built 05:56 UTC: "Use the plain-name test at every place that makes a name")); **if2** = `if2` (not reconstructed); **ld4** = `ld4` (not reconstructed); **ld5** = `ld5` (2258dba5 (built 06:08 UTC: "Drop two unpredictable branches from the define reader")).

| row | B ms |ni3 | if2 | ld4 | ld5 | rounds |
|---|---:|---:|---:|---:|---:|---:|
| shell | 3.588 | 1.012 | 1.021 | 1.020 | 1.013 | 92 |
| radbin | 10.377 | 1.003 | 1.005 | 1.002 | 1.009 | 92 |
| sqlite3 | 9.205 | 1.003 | 1.003 | 1.005 | 1.001 | 92 |
| lua33 | 6.443 | 1.001 | 1.008 | 1.010 | 1.009 | 92 |
| ctest220:1 | 28.076 | 1.019 | 1.025 | 1.008 | 1.012 | 92 |
| lua33:1 | 24.820 | 1.007 | 1.015 | 0.994 | 1.001 | 92 |
| musl1336:4 | 71.148 | 1.008 | 1.029 | 1.032 | 1.040 | 92 |
| geometric mean | | 1.008 | 1.015 | 1.010 | 1.012 | |

### `h6`

**A** = `A2` (main 380f326c, baseline A until 12:25); **B** = `B2` (#6826 at 26917b5f, baseline B until 12:25); **i1** = `i1` (3ee7c0c1 (built 06:29 UTC: "Add my two tables to the description and build")); **wl** = `wl2` (not reconstructed); **wm** = `wm2` (not reconstructed).

| row | A ms |B | i1 | wl | wm | rounds |
|---|---:|---:|---:|---:|---:|---:|
| ctest220 | 2.756 | 0.985 | 0.994 | 1.040 | 1.047 | 84 |
| lua33 | 7.749 | 1.169 | 1.192 | 1.221 | 1.206 | 84 |
| musl1336 | 25.562 | 1.334 | 1.358 | 1.434 | 1.434 | 84 |
| sqlite3 | 9.421 | 1.017 | 1.055 | 1.029 | 1.021 | 84 |
| shell | 3.622 | 1.031 | 1.061 | 1.038 | 1.036 | 84 |
| raddbg | 36.342 | 1.023 | 1.050 | 1.037 | 1.024 | 84 |
| radbin | 10.389 | 1.014 | 1.040 | 1.028 | 1.020 | 84 |
| lnk | 13.513 | 1.015 | 1.052 | 1.040 | 1.022 | 84 |
| ctest220:1 | 31.229 | 1.104 | 1.264 | 1.114 | 1.284 | 84 |
| lua33:1 | 26.039 | 1.036 | 1.062 | 1.054 | 1.073 | 84 |
| musl1336:4 | 80.458 | 1.115 | 1.269 | 1.143 | 1.236 | 84 |
| geometric mean | | 1.073 | 1.121 | 1.101 | 1.120 | |

### `h7`

**A** = `A2` (main 380f326c, baseline A until 12:25); **B** = `B2` (#6826 at 26917b5f, baseline B until 12:25); **i1** = `i1` (3ee7c0c1 (built 06:29 UTC: "Add my two tables to the description and build")); **i8** = `i8` (d5b313f9 (built 07:19 UTC: "Build and check, then merge the macro head")).

| row | A ms |B | i1 | i8 | rounds |
|---|---:|---:|---:|---:|---:|
| ctest220 | 2.881 | 1.036 | 1.019 | 1.045 | 99 |
| lua33 | 7.691 | 1.160 | 1.187 | 1.207 | 99 |
| musl1336 | 25.605 | 1.332 | 1.357 | 1.370 | 99 |
| sqlite3 | 9.395 | 1.020 | 1.052 | 1.070 | 99 |
| shell | 3.601 | 1.028 | 1.057 | 1.079 | 99 |
| raddbg | 36.317 | 1.023 | 1.049 | 1.066 | 99 |
| radbin | 10.354 | 1.010 | 1.036 | 1.048 | 99 |
| lnk | 13.437 | 1.015 | 1.051 | 1.067 | 99 |
| ctest220:1 | 31.170 | 1.102 | 1.266 | 1.321 | 99 |
| lua33:1 | 26.040 | 1.040 | 1.063 | 1.140 | 99 |
| musl1336:4 | 80.956 | 1.120 | 1.266 | 1.284 | 99 |
| geometric mean | | 1.077 | 1.122 | 1.149 | |

### `h8`

**A** = `A2` (main 380f326c, baseline A until 12:25); **B** = `B2` (#6826 at 26917b5f, baseline B until 12:25); **i11** = `i11` (b754564c (built 07:36 UTC: "Merge both workers' new heads, build and compare")); **L** = `i11L` (14c17f5f (built 07:49 UTC: "Make the layout for the merged code and build with it")); **Lp** = `i11Lp` (14c17f5f (built 07:50 UTC: "Build the variant that maps the image at start")).

| row | A ms |B | i11 | L | Lp | rounds |
|---|---:|---:|---:|---:|---:|---:|
| ctest220 | 2.772 | 1.009 | 1.008 | 1.033 | 1.043 | 88 |
| lua33 | 7.730 | 1.165 | 1.207 | 1.231 | 1.221 | 88 |
| musl1336 | 25.641 | 1.339 | 1.364 | 1.385 | 1.390 | 88 |
| sqlite3 | 9.400 | 1.022 | 1.071 | 1.079 | 1.079 | 88 |
| shell | 3.618 | 1.035 | 1.081 | 1.096 | 1.098 | 88 |
| raddbg | 36.302 | 1.023 | 1.065 | 1.065 | 1.066 | 88 |
| radbin | 10.367 | 1.011 | 1.049 | 1.055 | 1.060 | 88 |
| lnk | 13.442 | 1.015 | 1.065 | 1.069 | 1.070 | 88 |
| ctest220:1 | 31.215 | 1.105 | 1.326 | 1.459 | 1.436 | 88 |
| lua33:1 | 26.039 | 1.035 | 1.145 | 1.194 | 1.185 | 88 |
| musl1336:4 | 81.060 | 1.115 | 1.311 | 1.414 | 1.395 | 88 |
| geometric mean | | 1.075 | 1.148 | 1.180 | 1.177 | |

### `h9`

**A** = `A2` (main 380f326c, baseline A until 12:25); **B** = `B2` (#6826 at 26917b5f, baseline B until 12:25); **P** = `i11L` (14c17f5f (built 07:49 UTC: "Make the layout for the merged code and build with it")); **X** = `m2L` (c09dc70d (built 09:36 UTC: "Make the layout for the merged code")).

| row | A ms |B | P | X | rounds |
|---|---:|---:|---:|---:|---:|
| geometric mean | | - | - | - | |

### `h10`

**A** = `A2` (main 380f326c, baseline A until 12:25); **B** = `B2` (#6826 at 26917b5f, baseline B until 12:25); **P** = `i11L` (14c17f5f (built 07:49 UTC: "Make the layout for the merged code and build with it")); **X** = `m2L` (c09dc70d (built 09:36 UTC: "Make the layout for the merged code")).

| row | A ms |B | P | X | rounds |
|---|---:|---:|---:|---:|---:|
| ctest220 | 2.794 | 1.007 | 1.029 | 1.167 | 106 |
| lua33 | 7.721 | 1.168 | 1.229 | 1.277 | 106 |
| musl1336 | 25.576 | 1.325 | 1.374 | 1.454 | 106 |
| sqlite3 | 9.407 | 1.018 | 1.079 | 1.099 | 106 |
| shell | 3.609 | 1.031 | 1.094 | 1.119 | 106 |
| raddbg | 36.315 | 1.023 | 1.065 | 1.064 | 106 |
| radbin | 10.347 | 1.013 | 1.053 | 1.062 | 106 |
| lnk | 13.461 | 1.016 | 1.067 | 1.070 | 106 |
| ctest220:1 | 31.018 | 1.100 | 1.455 | 1.451 | 106 |
| lua33:1 | 26.075 | 1.037 | 1.188 | 1.195 | 106 |
| musl1336:4 | 81.180 | 1.125 | 1.412 | 1.410 | 106 |
| geometric mean | | 1.075 | 1.177 | 1.206 | |

### `h11`

**P** = `m2L` (c09dc70d (built 09:36 UTC: "Make the layout for the merged code")); **2** = `vP2` (dd730a9f (built 10:09 UTC: "Build the variants with their own layouts")); **12** = `vP12` (dd730a9f (built 10:09 UTC: "Build the variants with their own layouts")); **12b** = `vP12b` (dd730a9f (built 10:10 UTC: "A variant with a short first round; prepare the timing")).

| row | P ms |2 | 12 | 12b | rounds |
|---|---:|---:|---:|---:|---:|
| ctest220 | 2.386 | 1.004 | 0.989 | 0.991 | 165 |
| lua33 | 6.030 | 1.002 | 0.996 | 1.002 | 165 |
| musl1336 | 17.123 | 0.997 | 0.998 | 1.001 | 165 |
| sqlite3 | 8.513 | 0.991 | 0.991 | 0.996 | 165 |
| shell | 3.188 | 0.999 | 0.991 | 0.998 | 165 |
| radbin | 9.792 | 0.998 | 0.993 | 0.998 | 165 |
| ctest220:1 | 21.259 | 1.003 | 0.995 | 1.000 | 165 |
| lua33:1 | 21.751 | 0.997 | 0.993 | 1.000 | 165 |
| musl1336:4 | 57.289 | 0.997 | 0.986 | 0.995 | 165 |
| geometric mean | | 0.999 | 0.992 | 0.998 | |

### `h12`

**P** = `m3` (680a6485 (built 10:41 UTC: "Check, build three arms with their own layouts, queue")); **S** = `vS` (680a6485 (built 10:41 UTC: "Check, build three arms with their own layouts, queue")); **I** = `vI` (680a6485 (built 10:41 UTC: "Check, build three arms with their own layouts, queue")).

| row | P ms |S | I | rounds |
|---|---:|---:|---:|---:|
| ctest220 | 2.366 | 0.986 | 0.985 | 189 |
| lua33 | 6.031 | 0.998 | 0.996 | 189 |
| sqlite3 | 8.530 | 0.996 | 0.996 | 189 |
| shell | 3.186 | 0.998 | 0.995 | 189 |
| raddbg | 34.363 | 0.998 | 0.996 | 189 |
| radbin | 9.774 | 0.999 | 0.994 | 189 |
| ctest220:1 | 21.419 | 1.004 | 1.040 | 189 |
| lua33:1 | 21.773 | 0.999 | 1.020 | 189 |
| musl1336:4 | 56.987 | 1.007 | 1.024 | 189 |
| geometric mean | | 0.998 | 1.005 | |

### `h13`

**P** = `m3` (680a6485 (built 10:41 UTC: "Check, build three arms with their own layouts, queue")); **N** = `vN` (ae89f767 (built 10:58 UTC: "Build both arms with their layouts, check, queue")); **T** = `vT` (ae89f767 (built 10:58 UTC: "Build both arms with their layouts, check, queue")).

| row | P ms |N | T | rounds |
|---|---:|---:|---:|---:|
| ctest220 | 2.382 | 1.006 | 1.010 | 191 |
| lua33 | 6.006 | 0.998 | 0.999 | 191 |
| sqlite3 | 8.511 | 1.001 | 0.998 | 191 |
| shell | 3.189 | 1.003 | 0.999 | 191 |
| raddbg | 34.191 | 0.999 | 0.998 | 191 |
| radbin | 9.727 | 0.997 | 0.998 | 191 |
| ctest220:1 | 21.344 | 1.036 | 1.040 | 191 |
| lua33:1 | 21.756 | 1.026 | 1.020 | 191 |
| musl1336:4 | 56.656 | 1.025 | 1.040 | 191 |
| geometric mean | | 1.010 | 1.011 | |

### `h14`

**A** = `A2` (main 380f326c, baseline A until 12:25); **B** = `B2` (#6826 at 26917b5f, baseline B until 12:25); **N** = `vN` (ae89f767 (built 10:58 UTC: "Build both arms with their layouts, check, queue")); **X** = `vS1` (271a6acf (built 11:14 UTC: "Commit the merge, build with a layout, queue all rows")).

| row | A ms |B | N | X | rounds |
|---|---:|---:|---:|---:|---:|
| ctest220 | 2.880 | 0.967 | 1.186 | 1.184 | 107 |
| lua33 | 7.718 | 1.162 | 1.280 | 1.277 | 107 |
| musl1336 | 25.480 | 1.316 | 1.444 | 1.467 | 107 |
| sqlite3 | 9.436 | 1.022 | 1.102 | 1.105 | 107 |
| shell | 3.606 | 1.029 | 1.122 | 1.121 | 107 |
| raddbg | 36.346 | 1.023 | 1.064 | 1.065 | 107 |
| radbin | 10.362 | 1.013 | 1.056 | 1.071 | 107 |
| lnk | 13.456 | 1.012 | 1.070 | 1.084 | 107 |
| ctest220:1 | 31.165 | 1.109 | 1.511 | 1.542 | 107 |
| lua33:1 | 26.026 | 1.040 | 1.229 | 1.239 | 107 |
| musl1336:4 | 80.148 | 1.120 | 1.459 | 1.498 | 107 |
| geometric mean | | 1.070 | 1.219 | 1.230 | |

### `h15`

**P** = `vS1` (271a6acf (built 11:14 UTC: "Commit the merge, build with a layout, queue all rows")); **U** = `vU1` (e8921dcf (built 11:29 UTC: "Commit, queue the comparison, look at the gate")).

| row | P ms |U | rounds |
|---|---:|---:|---:|
| ctest220:1 | 19.923 | 0.999 | 49 |
| lua33:1 | 21.066 | 1.002 | 49 |
| musl1336:4 | 53.218 | 1.008 | 49 |
| shell | 3.224 | 1.002 | 49 |
| sqlite3 | 8.459 | 0.989 | 48 |
| ctest220 | 2.259 | 0.994 | 48 |
| geometric mean | | 0.999 | |

### `h16`

**A** = `A2` (main 380f326c, baseline A until 12:25); **P** = `vS1` (271a6acf (built 11:14 UTC: "Commit the merge, build with a layout, queue all rows")); **M** = `vX1` (e3badcef (built 11:39 UTC: "Commit the merge, make the layout again, queue the timing")).

| row | A ms |P | M | rounds |
|---|---:|---:|---:|---:|
| ctest220 | 2.881 | 1.199 | 1.219 | 147 |
| lua33 | 7.733 | 1.277 | 1.431 | 147 |
| musl1336 | 25.460 | 1.451 | 1.419 | 147 |
| sqlite3 | 9.472 | 1.108 | 1.115 | 147 |
| shell | 3.615 | 1.131 | 1.136 | 147 |
| raddbg | 36.588 | 1.070 | 1.074 | 147 |
| radbin | 10.359 | 1.080 | 1.116 | 147 |
| lnk | 13.411 | 1.088 | 1.116 | 147 |
| ctest220:1 | 31.085 | 1.552 | 1.534 | 147 |
| lua33:1 | 25.751 | 1.239 | 1.296 | 147 |
| musl1336:4 | 78.306 | 1.496 | 1.486 | 147 |
| geometric mean | | 1.234 | 1.257 | |

### `h17`

**S** = `n0` (c4fcf28f (built 11:50 UTC: "Build the names worker's two ends")); **N** = `n1` (5fcffdb5 (built 09:53 UTC: "Tighten two conditions, build and count")); **D** = `d1` (3ee7c0c1 (built 06:49 UTC: "Drop the unused function, build, compare and count")); **P** = `vS1` (271a6acf (built 11:14 UTC: "Commit the merge, build with a layout, queue all rows")); **Y** = `y1` (c4fcf28f (built 11:50 UTC: "Build the declaration and memory workers' heads")).

| row | S ms |N | D | P | Y | rounds |
|---|---:|---:|---:|---:|---:|---:|
| ctest220 | 2.347 | 1.011 | 1.000 | 0.991 | 1.010 | 102 |
| lua33 | 6.034 | 1.010 | 1.018 | 1.003 | 1.003 | 102 |
| musl1336 | 17.053 | 1.015 | 1.012 | 1.008 | 1.009 | 102 |
| sqlite3 | 8.612 | 1.011 | 1.012 | 1.010 | 1.008 | 102 |
| shell | 3.250 | 1.017 | 1.017 | 1.016 | 1.016 | 102 |
| raddbg | 34.401 | 1.017 | 1.006 | 1.010 | 1.017 | 102 |
| radbin | 9.739 | 1.018 | 1.002 | 1.011 | 1.011 | 102 |
| lnk | 12.628 | 1.022 | 1.015 | 1.021 | 1.023 | 102 |
| ctest220:1 | 21.072 | 0.999 | 0.991 | 1.062 | 1.065 | 102 |
| lua33:1 | 21.553 | 1.016 | 1.001 | 1.037 | 1.038 | 102 |
| musl1336:4 | 55.932 | 1.021 | 0.996 | 1.071 | 1.073 | 102 |
| geometric mean | | 1.014 | 1.006 | 1.022 | 1.024 | |

### `h18`

**A** = `A3` (A: main d916139e, linked anew); **B** = `B3` (B: de36fcc4, linked anew); **N** = `mn2` (main 816ee566); **X** = `vM1` (f7a33e1c (built 12:25 UTC: "Build the new baselines and my head with its layout")).

| row | A ms |B | N | X | rounds |
|---|---:|---:|---:|---:|---:|
| ctest220 | 2.867 | 1.017 | 1.016 | 1.184 | 106 |
| lua33 | 7.852 | 1.165 | 1.162 | 1.433 | 106 |
| musl1336 | 26.098 | 1.285 | 1.310 | 1.410 | 106 |
| sqlite3 | 9.473 | 1.012 | 1.010 | 1.104 | 106 |
| shell | 3.623 | 1.022 | 1.026 | 1.128 | 106 |
| raddbg | 36.610 | 1.016 | 1.018 | 1.072 | 106 |
| radbin | 10.382 | 1.004 | 1.010 | 1.105 | 106 |
| lnk | 13.465 | 1.008 | 1.009 | 1.108 | 106 |
| ctest220:1 | 31.695 | 1.100 | 1.109 | 1.555 | 106 |
| lua33:1 | 26.335 | 1.031 | 1.048 | 1.289 | 106 |
| musl1336:4 | 81.401 | 1.113 | 1.119 | 1.477 | 106 |
| geometric mean | | 1.067 | 1.073 | 1.250 | |

### `h19`

**X** = `vM1` (f7a33e1c (built 12:25 UTC: "Build the new baselines and my head with its layout")); **a** = `vH1` (f7a33e1c (built 12:26 UTC: "Variants for the size of mapped headers; queue both comparisons")); **b** = `vH2` (f7a33e1c (built 12:26 UTC: "Variants for the size of mapped headers; queue both comparisons")); **c** = `vH3` (f7a33e1c (built 12:26 UTC: "Variants for the size of mapped headers; queue both comparisons")).

| row | X ms |a | b | c | rounds |
|---|---:|---:|---:|---:|---:|
| raddbg | 34.163 | 0.996 | 0.990 | 0.967 | 154 |
| radbin | 9.388 | 1.006 | 1.003 | 1.007 | 154 |
| lnk | 12.088 | 1.009 | 1.003 | 1.004 | 154 |
| shell | 3.189 | 0.995 | 1.001 | 0.992 | 154 |
| sqlite3 | 8.419 | 1.002 | 1.001 | 1.000 | 154 |
| geometric mean | | 1.002 | 1.000 | 0.994 | |

### `h20`

**A** = `A3` (A: main d916139e, linked anew); **N** = `mn2` (main 816ee566); **P** = `vM1` (f7a33e1c (built 12:25 UTC: "Build the new baselines and my head with its layout")); **X** = `vX2` (789e0af5 (built 12:47 UTC: "Build the newest head with its layout and queue all rows")).

| row | A ms |N | P | X | rounds |
|---|---:|---:|---:|---:|---:|
| ctest220 | 2.899 | 1.018 | 1.220 | 1.206 | 47 |
| lua33 | 7.894 | 1.169 | 1.442 | 1.432 | 47 |
| musl1336 | 26.134 | 1.315 | 1.432 | 1.456 | 47 |
| sqlite3 | 9.496 | 1.013 | 1.110 | 1.108 | 47 |
| shell | 3.639 | 1.029 | 1.140 | 1.135 | 47 |
| raddbg | 36.719 | 1.021 | 1.075 | 1.083 | 47 |
| radbin | 10.338 | 1.007 | 1.107 | 1.108 | 47 |
| lnk | 13.445 | 1.007 | 1.112 | 1.115 | 47 |
| ctest220:1 | 31.802 | 1.105 | 1.558 | 1.572 | 47 |
| lua33:1 | 26.330 | 1.042 | 1.299 | 1.310 | 46 |
| musl1336:4 | 81.691 | 1.121 | 1.476 | 1.504 | 46 |
| geometric mean | | 1.073 | 1.259 | 1.263 | |

### `h21`

**A** = `A3` (A: main d916139e, linked anew); **N** = `mn3` (main 36f4fd39); **X** = `vX3` (4ee39135 (built 13:07 UTC: "Build both with their layouts and queue all rows")); **D** = `vD1` (4ee39135 (built 13:07 UTC: "Build both with their layouts and queue all rows")).

| row | A ms |N | X | D | rounds |
|---|---:|---:|---:|---:|---:|
| ctest220 | 2.835 | 0.974 | 1.172 | 1.172 | 110 |
| lua33 | 7.865 | 1.163 | 1.428 | 1.426 | 110 |
| musl1336 | 26.050 | 1.312 | 1.473 | 1.467 | 110 |
| sqlite3 | 9.481 | 1.014 | 1.106 | 1.100 | 110 |
| shell | 3.621 | 1.020 | 1.123 | 1.117 | 110 |
| raddbg | 36.658 | 0.983 | 1.040 | 1.036 | 110 |
| radbin | 10.338 | 0.985 | 1.082 | 1.073 | 110 |
| lnk | 13.428 | 0.988 | 1.093 | 1.087 | 110 |
| ctest220:1 | 31.629 | 1.093 | 1.557 | 1.535 | 110 |
| lua33:1 | 26.328 | 1.039 | 1.302 | 1.279 | 110 |
| musl1336:4 | 81.661 | 1.124 | 1.499 | 1.472 | 110 |
| geometric mean | | 1.059 | 1.248 | 1.239 | |

### `h22`

**A** = `A3` (A: main d916139e, linked anew); **N** = `mn3` (main 36f4fd39); **X** = `vD1` (4ee39135 (built 13:07 UTC: "Build both with their layouts and queue all rows")); **Y** = `vX4` (7da77504 (built 13:12 UTC: "Commit the merge, build it with its layout")).

| row | A ms |N | X | Y | rounds |
|---|---:|---:|---:|---:|---:|
| ctest220 | 2.935 | 1.030 | 1.225 | 1.232 | 109 |
| lua33 | 7.875 | 1.164 | 1.426 | 1.467 | 108 |
| musl1336 | 26.106 | 1.320 | 1.476 | 1.509 | 108 |
| sqlite3 | 9.484 | 1.009 | 1.096 | 1.108 | 108 |
| shell | 3.625 | 1.023 | 1.118 | 1.133 | 108 |
| raddbg | 36.720 | 0.981 | 1.036 | 1.044 | 108 |
| radbin | 10.412 | 0.983 | 1.076 | 1.088 | 108 |
| lnk | 13.520 | 0.986 | 1.087 | 1.105 | 108 |
| ctest220:1 | 31.602 | 1.086 | 1.534 | 1.538 | 108 |
| lua33:1 | 26.400 | 1.040 | 1.277 | 1.303 | 108 |
| musl1336:4 | 81.535 | 1.117 | 1.461 | 1.467 | 108 |
| geometric mean | | 1.063 | 1.243 | 1.259 | |

### `h23`

**A** = `A3` (A: main d916139e, linked anew); **N** = `mn3` (main 36f4fd39); **X** = `vX3` (4ee39135 (built 13:07 UTC: "Build both with their layouts and queue all rows")); **Z** = `vZ1` (dec524d0 (built 13:31 UTC: "Fuzz again, commit, build with its layout")).

| row | A ms |N | X | Z | rounds |
|---|---:|---:|---:|---:|---:|
| ctest220 | 2.902 | 1.023 | 1.188 | 1.221 | 111 |
| lua33 | 8.185 | 1.201 | 1.445 | 1.498 | 111 |
| musl1336 | 26.032 | 1.316 | 1.477 | 1.504 | 111 |
| sqlite3 | 9.494 | 1.016 | 1.106 | 1.124 | 111 |
| shell | 3.634 | 1.027 | 1.122 | 1.141 | 111 |
| raddbg | 36.582 | 0.982 | 1.040 | 1.066 | 111 |
| radbin | 10.334 | 0.983 | 1.081 | 1.114 | 111 |
| lnk | 13.460 | 0.987 | 1.093 | 1.130 | 111 |
| ctest220:1 | 31.536 | 1.089 | 1.552 | 1.550 | 111 |
| lua33:1 | 26.310 | 1.039 | 1.308 | 1.318 | 111 |
| musl1336:4 | 81.605 | 1.119 | 1.496 | 1.507 | 111 |
| geometric mean | | 1.067 | 1.251 | 1.276 | |

### `h24`

**A** = `A3` (A: main d916139e, linked anew); **N** = `mn3` (main 36f4fd39); **X** = `vZ1` (dec524d0 (built 13:31 UTC: "Fuzz again, commit, build with its layout")); **Z** = `vZ3` (7539be6c (built 13:53 UTC: "Commit the merge and build it with its layout")).

| row | A ms |N | X | Z | rounds |
|---|---:|---:|---:|---:|---:|
| ctest220 | 2.906 | 1.009 | 1.218 | 1.220 | 101 |
| lua33 | 7.934 | 1.169 | 1.482 | 1.497 | 101 |
| musl1336 | 26.122 | 1.321 | 1.516 | 1.524 | 100 |
| sqlite3 | 9.500 | 1.010 | 1.121 | 1.126 | 100 |
| shell | 3.634 | 1.021 | 1.137 | 1.146 | 100 |
| raddbg | 36.674 | 0.983 | 1.065 | 1.080 | 100 |
| radbin | 10.382 | 0.983 | 1.117 | 1.133 | 100 |
| lnk | 13.530 | 0.989 | 1.130 | 1.142 | 100 |
| ctest220:1 | 31.696 | 1.092 | 1.556 | 1.565 | 100 |
| lua33:1 | 26.396 | 1.031 | 1.318 | 1.351 | 100 |
| musl1336:4 | 81.816 | 1.119 | 1.494 | 1.549 | 100 |
| geometric mean | | 1.062 | 1.274 | 1.290 | |

### `h25`

**Z** = `vZ3` (7539be6c (built 13:53 UTC: "Commit the merge and build it with its layout")); **P** = `pf0` (not reconstructed); **Q** = `pf2048` (not reconstructed); **R** = `pf4096` (not reconstructed).

| row | Z ms |P | Q | R | rounds |
|---|---:|---:|---:|---:|---:|
| raddbg | 34.183 | 0.997 | 1.003 | 1.002 | 112 |
| radbin | 9.142 | 1.000 | 0.999 | 1.000 | 112 |
| lnk | 11.783 | 1.000 | 1.001 | 1.000 | 112 |
| sqlite3 | 8.324 | 1.000 | 1.003 | 1.001 | 112 |
| shell | 3.075 | 1.003 | 1.003 | 1.001 | 112 |
| lua33 | 5.247 | 0.999 | 1.000 | 1.002 | 112 |
| musl1336 | 16.752 | 0.996 | 0.995 | 0.999 | 112 |
| geometric mean | | 0.999 | 1.001 | 1.001 | |

### `h26`

**A** = `A3` (A: main d916139e, linked anew); **N** = `mn4` (main 0ec2b18b); **F** = `fx2` (#6945 on main 0ec2b18b); **Z** = `vZ5` (f41addf6 (built 14:13 UTC: "Build the head with its layout and queue it with main and the fix")).

| row | A ms |N | F | Z | rounds |
|---|---:|---:|---:|---:|---:|
| ctest220 | 2.853 | 0.985 | 0.988 | 1.191 | 76 |
| lua33 | 7.968 | 1.155 | 1.167 | 1.470 | 76 |
| musl1336 | 26.347 | 1.316 | 1.315 | 1.511 | 76 |
| sqlite3 | 9.555 | 1.001 | 1.013 | 1.132 | 76 |
| shell | 3.670 | 1.017 | 1.032 | 1.153 | 76 |
| raddbg | 36.885 | 0.973 | 0.998 | 1.072 | 76 |
| radbin | 10.489 | 0.978 | 0.995 | 1.129 | 76 |
| lnk | 13.614 | 0.978 | 0.995 | 1.140 | 76 |
| ctest220:1 | 31.737 | 1.089 | 1.088 | 1.578 | 76 |
| lua33:1 | 26.506 | 1.039 | 1.037 | 1.348 | 76 |
| musl1336:4 | 81.829 | 1.123 | 1.115 | 1.554 | 75 |
| geometric mean | | 1.055 | 1.064 | 1.285 | |

### `h27`

**0** = `pc0` (1ba20b4a); **2** = `pc2` (1ba20b4a with 128 KB of its code prefetched); **4** = `pc4` (256 KB); **6** = `pc6` (384 KB); **8** = `pc8` (512 KB).

| row | 0 ms |2 | 4 | 6 | 8 | rounds |
|---|---:|---:|---:|---:|---:|---:|
| ctest220:1 | 19.187 | 0.998 | 0.997 | 1.000 | 0.997 | 149 |
| lua33:1 | 18.819 | 1.000 | 0.999 | 1.000 | 1.001 | 149 |
| musl1336:4 | 52.375 | 1.001 | 0.998 | 0.999 | 0.995 | 149 |
| shell | 3.202 | 1.014 | 0.997 | 1.008 | 1.002 | 149 |
| sqlite3 | 8.326 | 1.002 | 0.999 | 1.001 | 0.999 | 149 |
| geometric mean | | 1.003 | 0.998 | 1.002 | 0.999 | |

### `h28`

**A** = `A3` (A: main d916139e, linked anew); **N** = `mn4` (main 0ec2b18b); **P** = `vZ5` (f41addf6 (built 14:13 UTC: "Build the head with its layout and queue it with main and the fix")); **T** = `vT5` (4e94bf5b (built 15:37 UTC: "Queue the full comparison; look at one Lua file")).

| row | A ms |N | P | T | rounds |
|---|---:|---:|---:|---:|---:|
| ctest220 | 2.873 | 0.995 | 1.207 | 1.235 | 112 |
| lua33 | 8.030 | 1.163 | 1.492 | 1.494 | 112 |
| musl1336 | 26.071 | 1.314 | 1.518 | 1.513 | 112 |
| sqlite3 | 9.493 | 0.998 | 1.134 | 1.134 | 112 |
| shell | 3.641 | 1.014 | 1.159 | 1.162 | 112 |
| raddbg | 36.698 | 0.974 | 1.076 | 1.077 | 112 |
| radbin | 10.416 | 0.977 | 1.132 | 1.136 | 112 |
| lnk | 13.538 | 0.981 | 1.143 | 1.147 | 112 |
| ctest220:1 | 31.679 | 1.091 | 1.586 | 1.634 | 112 |
| lua33:1 | 26.323 | 1.036 | 1.352 | 1.395 | 112 |
| musl1336:4 | 81.389 | 1.122 | 1.555 | 1.555 | 112 |
| geometric mean | | 1.056 | 1.291 | 1.302 | |

### `h29`

**A** = `A3` (A: main d916139e, linked anew); **N** = `mn5` (main 3ee23462); **T** = `vT5` (4e94bf5b (built 15:37 UTC: "Queue the full comparison; look at one Lua file")); **U** = `vT9` (b9b1b386 (built 16:10 UTC: "Layout of the merged head; queue h29")).

| row | A ms |N | T | U | rounds |
|---|---:|---:|---:|---:|---:|
| ctest220 | 2.881 | 1.005 | 1.257 | 1.281 | 112 |
| lua33 | 7.872 | 1.162 | 1.486 | 1.481 | 112 |
| musl1336 | 25.997 | 1.309 | 1.520 | 1.494 | 112 |
| sqlite3 | 9.490 | 1.006 | 1.135 | 1.122 | 112 |
| shell | 3.634 | 1.016 | 1.165 | 1.157 | 112 |
| raddbg | 36.648 | 0.976 | 1.079 | 1.063 | 112 |
| radbin | 10.385 | 0.969 | 1.132 | 1.111 | 112 |
| lnk | 13.503 | 0.977 | 1.145 | 1.124 | 112 |
| ctest220:1 | 31.622 | 1.087 | 1.638 | 1.646 | 112 |
| lua33:1 | 26.453 | 1.030 | 1.399 | 1.392 | 112 |
| musl1336:4 | 81.303 | 1.110 | 1.560 | 1.558 | 112 |
| geometric mean | | 1.055 | 1.305 | 1.297 | |

### `h30`

**A** = `A3` (A: main d916139e, linked anew); **U** = `vT9` (b9b1b386 (built 16:10 UTC: "Layout of the merged head; queue h29")); **T** = `vT5` (4e94bf5b (built 15:37 UTC: "Queue the full comparison; look at one Lua file")); **F** = `vF9` (b9b1b386 with an order of the functions found by simulation).

| row | A ms |U | T | F | rounds |
|---|---:|---:|---:|---:|---:|
| ctest220 | 2.979 | 1.307 | 1.296 | 1.320 | 118 |
| lua33 | 7.966 | 1.490 | 1.503 | 1.503 | 118 |
| musl1336 | 26.130 | 1.492 | 1.522 | 1.502 | 118 |
| sqlite3 | 9.563 | 1.127 | 1.142 | 1.142 | 118 |
| shell | 3.650 | 1.159 | 1.159 | 1.172 | 118 |
| raddbg | 36.766 | 1.068 | 1.081 | 1.074 | 118 |
| radbin | 10.421 | 1.113 | 1.139 | 1.129 | 118 |
| lnk | 13.560 | 1.129 | 1.150 | 1.144 | 118 |
| ctest220:1 | 31.669 | 1.642 | 1.636 | 1.648 | 118 |
| lua33:1 | 26.606 | 1.389 | 1.399 | 1.400 | 118 |
| musl1336:4 | 81.834 | 1.564 | 1.559 | 1.558 | 118 |
| geometric mean | | 1.302 | 1.312 | 1.312 | |

### `h31`

**A** = `A3` (A: main d916139e, linked anew); **N** = `mn6` (main cca7475a); **T** = `vW2` (28843bc3); **G** = `vW2a` (28843bc3 with functions on 64 bytes).

| row | A ms |N | T | G | rounds |
|---|---:|---:|---:|---:|---:|
| ctest220 | 2.887 | 0.959 | 1.225 | 1.216 | 111 |
| lua33 | 7.923 | 1.147 | 1.494 | 1.493 | 111 |
| musl1336 | 26.036 | 1.287 | 1.476 | 1.475 | 111 |
| sqlite3 | 9.497 | 1.001 | 1.125 | 1.122 | 111 |
| shell | 3.627 | 1.003 | 1.156 | 1.152 | 111 |
| raddbg | 36.625 | 0.954 | 1.049 | 1.051 | 111 |
| radbin | 10.359 | 0.960 | 1.113 | 1.115 | 111 |
| lnk | 13.460 | 0.966 | 1.116 | 1.121 | 111 |
| ctest220:1 | 31.588 | 1.064 | 1.656 | 1.633 | 111 |
| lua33:1 | 26.437 | 1.020 | 1.398 | 1.385 | 111 |
| musl1336:4 | 81.825 | 1.094 | 1.549 | 1.540 | 111 |
| geometric mean | | 1.037 | 1.290 | 1.286 | |

### `h32`

**T** = `vW2` (28843bc3); **S** = `vW3a` (a496826e (built 17:16 UTC: "Check the picks against main; build variants to time")); **J** = `vW3` (a496826e (built 17:16 UTC: "Check the picks against main; build variants to time")); **A** = `A3` (A: main d916139e, linked anew).

| row | T ms |S | J | A | rounds |
|---|---:|---:|---:|---:|---:|
| ctest220 | 2.326 | 1.010 | 0.999 | 0.802 | 118 |
| lua33 | 5.298 | 1.001 | 1.000 | 0.666 | 118 |
| musl1336 | 17.669 | 1.001 | 0.996 | 0.677 | 118 |
| sqlite3 | 8.436 | 0.996 | 1.004 | 0.884 | 118 |
| shell | 3.130 | 0.994 | 1.001 | 0.857 | 118 |
| raddbg | 34.915 | 1.002 | 1.002 | 0.951 | 118 |
| radbin | 9.336 | 1.002 | 1.007 | 0.896 | 118 |
| lnk | 12.056 | 1.000 | 1.003 | 0.891 | 118 |
| ctest220:1 | 19.002 | 0.996 | 0.999 | 0.601 | 118 |
| lua33:1 | 19.019 | 0.996 | 1.002 | 0.717 | 118 |
| musl1336:4 | 52.566 | 1.003 | 0.994 | 0.641 | 118 |
| geometric mean | | 1.000 | 1.001 | 0.771 | |

### `h33`

**J** = `vW3` (a496826e (built 17:16 UTC: "Check the picks against main; build variants to time")); **K** = `L1` (a496826e linked with constants and code in one segment); **L** = `L2` (the same, the segments on 64 KiB).

| row | J ms |K | L | rounds |
|---|---:|---:|---:|---:|
| ctest220:1 | 19.254 | 0.998 | 0.999 | 149 |
| lua33:1 | 19.094 | 1.005 | 1.010 | 148 |
| musl1336:4 | 52.133 | 1.007 | 1.009 | 148 |
| geometric mean | | 1.003 | 1.006 | |

### `h34`

**J** = `vW3` (a496826e (built 17:16 UTC: "Check the picks against main; build variants to time")); **L** = `L2` (the same, the segments on 64 KiB); **M** = `L3` (the same, the code on 64 KiB too).

| row | J ms |L | M | rounds |
|---|---:|---:|---:|---:|
| ctest220:1 | 18.960 | 0.990 | 1.008 | 190 |
| lua33:1 | 18.929 | 1.000 | 1.007 | 190 |
| musl1336:4 | 52.340 | 1.009 | 1.014 | 189 |
| ctest220 | 2.296 | 0.987 | 1.007 | 189 |
| shell | 3.074 | 0.986 | 0.999 | 189 |
| geometric mean | | 0.994 | 1.007 | |

### `h35`

**J** = `vW3` (a496826e (built 17:16 UTC: "Check the picks against main; build variants to time")); **M** = `L3` (the same, the code on 64 KiB too); **A** = `A3` (A: main d916139e, linked anew); **X** = `exit0` (a program that only exits).

| row | J ms |M | A | X | rounds |
|---|---:|---:|---:|---:|---:|
| one:1 | 1.880 | 1.013 | 0.635 | 2.487 | 200 |
| hello:1 | 7.296 | 1.005 | 0.562 | 9.686 | 200 |
| geometric mean | | 1.009 | 0.598 | 4.908 | |

### `h36`

**V** = `vW4` (bf6e2e53 (built 17:37 UTC: "Build the head and two prefetch variants, each with its layout")); **P** = `vP1` (bf6e2e53 with prefetches 1 KB ahead in three readers of the text); **Q** = `vP4` (bf6e2e53 with prefetches 4 KB ahead); **W** = `vW5` (ae5d0bc8 (built 17:40 UTC: "Merge both workers' branches; check; queue h36")); **A** = `A3` (A: main d916139e, linked anew).

| row | V ms |P | Q | W | A | rounds |
|---|---:|---:|---:|---:|---:|---:|
| sqlite3 | 8.354 | 0.993 | 0.999 | 0.997 | 0.878 | 200 |
| shell | 3.106 | 0.992 | 0.996 | 0.997 | 0.850 | 200 |
| raddbg | 34.656 | 0.998 | 1.001 | 1.003 | 0.948 | 200 |
| radbin | 9.237 | 0.999 | 1.004 | 1.011 | 0.888 | 200 |
| lnk | 11.988 | 0.997 | 1.004 | 1.006 | 0.885 | 200 |
| geometric mean | | 0.996 | 1.001 | 1.003 | 0.889 | |

### `h37`

**H** = `vH1x` (751f7fae); **1** = `vO1` (751f7fae without waiting #defines); **2** = `vO2` (751f7fae without the borrowed entry at a macro's first use); **3** = `vO3` (751f7fae with main's include search); **4** = `vO4` (751f7fae without cc.layout and cc.order).

| row | H ms |1 | 2 | 3 | 4 | rounds |
|---|---:|---:|---:|---:|---:|---:|
| ctest220:1 | 18.798 | 1.002 | 0.987 | 0.963 | 0.886 | 147 |
| lua33:1 | 18.813 | 0.976 | 0.990 | 0.977 | 0.953 | 147 |
| musl1336:4 | 51.931 | 0.948 | 0.998 | 0.985 | 0.907 | 147 |
| ctest220 | 2.286 | 1.006 | 1.009 | 1.016 | 0.959 | 147 |
| lua33 | 5.243 | 0.997 | 0.995 | 1.000 | 0.976 | 147 |
| musl1336 | 17.107 | 0.994 | 0.997 | 1.003 | 0.978 | 147 |
| sqlite3 | 8.384 | 0.992 | 0.997 | 1.003 | 0.990 | 147 |
| radbin | 9.191 | 0.999 | 1.001 | 1.005 | 0.994 | 147 |
| geometric mean | | 0.989 | 0.997 | 0.994 | 0.955 | |

### `h38`

**A** = `A3` (A: main d916139e, linked anew); **B** = `B3` (B: de36fcc4, linked anew); **N** = `mn7` (main 55684418); **H** = `vH1x` (751f7fae).

| row | A ms |B | N | H | rounds |
|---|---:|---:|---:|---:|---:|
| ctest220 | 2.895 | 1.029 | 0.940 | 1.235 | 79 |
| lua33 | 7.971 | 1.174 | 1.157 | 1.498 | 79 |
| musl1336 | 26.174 | 1.304 | 1.270 | 1.468 | 79 |
| sqlite3 | 9.495 | 1.011 | 0.994 | 1.123 | 79 |
| shell | 3.647 | 1.021 | 1.009 | 1.157 | 79 |
| raddbg | 36.749 | 1.015 | 0.971 | 1.051 | 79 |
| radbin | 10.405 | 1.007 | 0.975 | 1.123 | 78 |
| lnk | 13.532 | 1.007 | 0.975 | 1.129 | 78 |
| ctest220:1 | 31.714 | 1.101 | 1.067 | 1.663 | 78 |
| lua33:1 | 26.371 | 1.027 | 1.018 | 1.396 | 78 |
| musl1336:4 | 81.888 | 1.117 | 1.097 | 1.564 | 78 |
| geometric mean | | 1.070 | 1.039 | 1.294 | |

### `h39`

**H** = `vI1x` (28125d10); **5** = `vO5` (28125d10 without macro plans); **6** = `vO6` (28125d10 without kept calls in conditions); **7** = `vO7` (28125d10 without items by masks); **G** = `vH1x` (751f7fae).

| row | H ms |5 | 6 | 7 | G | rounds |
|---|---:|---:|---:|---:|---:|---:|
| ctest220:1 | 18.714 | 0.984 | 0.915 | 1.000 | 0.994 | 157 |
| lua33:1 | 18.606 | 0.958 | 0.940 | 0.998 | 0.988 | 157 |
| musl1336:4 | 51.531 | 1.000 | 0.989 | 1.003 | 0.990 | 157 |
| ctest220 | 2.269 | 0.988 | 0.969 | 1.008 | 0.993 | 157 |
| lua33 | 5.239 | 0.948 | 0.989 | 0.990 | 0.993 | 157 |
| musl1336 | 17.109 | 0.998 | 1.002 | 1.001 | 1.004 | 157 |
| radbin | 9.148 | 0.991 | 0.994 | 0.998 | 0.993 | 157 |
| shell | 3.139 | 0.988 | 0.978 | 0.998 | 0.991 | 157 |
| geometric mean | | 0.982 | 0.972 | 1.000 | 0.993 | |

### `h40`

**H** = `vI1x` (28125d10); **5** = `vO5` (28125d10 without macro plans); **8** = `vO8` (28125d10 without runs of enumerators); **G** = `vH1x` (751f7fae).

| row | H ms |5 | 8 | G | rounds |
|---|---:|---:|---:|---:|---:|
| raddbg | 34.609 | 0.999 | 0.996 | 1.001 | 218 |
| radbin | 9.110 | 0.992 | 0.994 | 0.995 | 218 |
| lnk | 11.873 | 0.994 | 0.993 | 0.996 | 218 |
| sqlite3 | 8.397 | 0.996 | 1.001 | 1.003 | 218 |
| geometric mean | | 0.995 | 0.996 | 0.999 | |

### `h41`

**J** = `vJ1x` (6c1b8ccf); **1** = `vR1` (6c1b8ccf with its baked tables fetched ahead, first form); **2** = `vR2` (6c1b8ccf, second form); **3** = `vR3` (6c1b8ccf, both).

| row | J ms |1 | 2 | 3 | rounds |
|---|---:|---:|---:|---:|---:|
| ctest220:1 | 18.644 | 1.001 | 0.999 | 0.999 | 243 |
| musl1336:4 | 51.911 | 0.994 | 0.998 | 0.994 | 243 |
| lua33:1 | 18.833 | 1.006 | 1.007 | 0.999 | 243 |
| geometric mean | | 1.000 | 1.001 | 0.997 | |

### `h42`

**K** = `vK1x` (da5be063); **1** = `vY1` (da5be063 with a change for loads that raddbg waits for); **2** = `vY2` (da5be063 with another one); **3** = `vY3` (da5be063 with both).

| row | K ms |1 | 2 | 3 | rounds |
|---|---:|---:|---:|---:|---:|
| raddbg | 34.639 | 1.002 | 1.001 | 1.002 | 287 |
| radbin | 9.090 | 1.001 | 0.998 | 1.000 | 287 |
| lnk | 11.859 | 1.003 | 1.000 | 1.000 | 287 |
| geometric mean | | 1.002 | 1.000 | 1.001 | |

### `h43`

**K** = `vK1x` (da5be063); **L** = `vL1x` (8740d7dd).

| row | K ms |L | rounds |
|---|---:|---:|---:|
| raddbg | 35.081 | 1.014 | 200 |
| radbin | 9.086 | 0.997 | 200 |
| lnk | 11.800 | 1.001 | 200 |
| sqlite3 | 8.311 | 0.995 | 200 |
| shell | 3.084 | 1.002 | 200 |
| ctest220 | 2.154 | 1.011 | 200 |
| lua33 | 5.228 | 1.000 | 200 |
| musl1336 | 17.232 | 1.003 | 200 |
| ctest220:1 | 18.778 | 0.997 | 200 |
| lua33:1 | 18.771 | 0.998 | 200 |
| musl1336:4 | 51.741 | 0.999 | 200 |
| geometric mean | | 1.002 | |

### `h44`

**A** = `A3` (A: main d916139e, linked anew); **B** = `B3` (B: de36fcc4, linked anew); **N** = `mn9` (main e0ea14e5); **M** = `vM1x` (50938f32).

| row | A ms |B | N | M | rounds |
|---|---:|---:|---:|---:|---:|
| ctest220 | 2.881 | 1.034 | 0.959 | 1.249 | 108 |
| lua33 | 7.892 | 1.166 | 1.146 | 1.506 | 108 |
| musl1336 | 26.080 | 1.296 | 1.263 | 1.472 | 108 |
| sqlite3 | 9.456 | 1.009 | 0.995 | 1.126 | 108 |
| shell | 3.630 | 1.023 | 1.012 | 1.165 | 108 |
| raddbg | 36.562 | 1.016 | 0.967 | 1.067 | 108 |
| radbin | 10.353 | 1.006 | 0.976 | 1.128 | 108 |
| lnk | 13.432 | 1.005 | 0.972 | 1.132 | 108 |
| ctest220:1 | 31.702 | 1.098 | 1.075 | 1.661 | 108 |
| lua33:1 | 26.260 | 1.030 | 1.023 | 1.403 | 108 |
| musl1336:4 | 81.919 | 1.119 | 1.105 | 1.562 | 108 |
| geometric mean | | 1.070 | 1.041 | 1.301 | |

### `h45`

**O** = `vN0` (9d1e0ef8 with the layout of the rule before); **S** = `vN1` (9d1e0ef8 with the searched order).

| row | O ms |S | rounds |
|---|---:|---:|---:|
| ctest220 | 2.235 | 0.997 | 200 |
| lua33 | 5.226 | 1.002 | 200 |
| musl1336 | 17.297 | 0.993 | 200 |
| sqlite3 | 8.405 | 1.005 | 200 |
| shell | 3.096 | 0.996 | 200 |
| raddbg | 34.296 | 1.001 | 200 |
| radbin | 9.072 | 1.000 | 200 |
| lnk | 11.788 | 1.000 | 200 |
| ctest220:1 | 18.791 | 0.996 | 200 |
| lua33:1 | 18.789 | 1.002 | 200 |
| musl1336:4 | 51.525 | 1.000 | 200 |
| geometric mean | | 0.999 | |

### `h46`

**O** = `vN0` (9d1e0ef8 with the layout of the rule before); **Q** = `vQ1x` (5d2fbb57).

| row | O ms |Q | rounds |
|---|---:|---:|---:|
| raddbg | 34.732 | 1.000 | 200 |
| radbin | 9.135 | 0.997 | 200 |
| lnk | 11.854 | 0.998 | 200 |
| sqlite3 | 8.367 | 1.003 | 200 |
| shell | 3.099 | 1.000 | 200 |
| ctest220 | 2.145 | 1.002 | 200 |
| lua33 | 5.220 | 0.999 | 200 |
| musl1336 | 17.075 | 0.987 | 200 |
| ctest220:1 | 18.820 | 0.995 | 200 |
| lua33:1 | 18.793 | 0.997 | 200 |
| musl1336:4 | 51.358 | 0.995 | 200 |
| geometric mean | | 0.997 | |

### `h47`

**O** = `vN0+3168`; **Q** = `vQ1x+3168`.

| row | O ms |Q | rounds |
|---|---:|---:|---:|
| geometric mean | | - | |

### `h48`

**O** = `buster-cc`; **Q** = `buster-cc`.

| row | O ms |Q | rounds |
|---|---:|---:|---:|
| raddbg | 34.477 | 1.002 | 200 |
| musl1336 | 17.287 | 1.002 | 200 |
| ctest220:1 | 18.870 | 0.998 | 200 |
| lua33:1 | 19.043 | 0.998 | 200 |
| geometric mean | | 1.000 | |

### `h49`

**O** = `buster-cc`; **T** = `buster-cc`.

| row | O ms |T | rounds |
|---|---:|---:|---:|
| raddbg | 35.810 | 1.024 | 200 |
| radbin | 10.276 | 1.003 | 200 |
| lnk | 13.331 | 0.995 | 200 |
| sqlite3 | 9.319 | 1.002 | 200 |
| geometric mean | | 1.006 | |

### `h50`

**A** = `A3` (A: main d916139e, linked anew); **M** = `mn10` (main 8ecc33ec); **O** = `vN0` (9d1e0ef8 with the layout of the rule before); **S** = `vS1x` (3ea4ecbe).

| row | A ms |M | O | S | rounds |
|---|---:|---:|---:|---:|---:|
| raddbg | 37.004 | 0.969 | 1.072 | 1.066 | 113 |
| radbin | 10.370 | 0.968 | 1.135 | 1.127 | 113 |
| lnk | 13.501 | 0.972 | 1.138 | 1.129 | 113 |
| sqlite3 | 9.457 | 0.992 | 1.122 | 1.122 | 113 |
| shell | 3.626 | 1.003 | 1.157 | 1.155 | 113 |
| ctest220 | 2.644 | 0.951 | 1.220 | 1.222 | 113 |
| lua33 | 7.807 | 1.144 | 1.492 | 1.490 | 113 |
| musl1336 | 25.947 | 1.276 | 1.492 | 1.478 | 113 |
| ctest220:1 | 31.685 | 1.053 | 1.674 | 1.657 | 113 |
| lua33:1 | 26.439 | 1.008 | 1.410 | 1.398 | 113 |
| musl1336:4 | 81.942 | 1.086 | 1.567 | 1.553 | 113 |
| geometric mean | | 1.034 | 1.301 | 1.294 | |

### `h51`

**Z** = `buster-cc`; **D** = `buster-cc`.

| row | Z ms |D | rounds |
|---|---:|---:|---:|
| musl1336:4 | 52.233 | 0.991 | 200 |
| lua33:1 | 19.201 | 0.999 | 200 |
| ctest220:1 | 18.943 | 1.000 | 200 |
| musl1336 | 17.896 | 1.000 | 200 |
| lua33 | 5.388 | 1.000 | 200 |
| ctest220 | 2.203 | 1.012 | 200 |
| sqlite3 | 8.453 | 0.998 | 200 |
| shell | 3.179 | 1.000 | 200 |
| lnk | 12.081 | 1.003 | 200 |
| radbin | 9.249 | 0.996 | 200 |
| raddbg | 34.444 | 0.996 | 200 |
| geometric mean | | 1.000 | |

### `h52`

**Z** = `buster-cc`; **D** = `buster-cc`; **E** = `buster-cc`.

| row | Z ms |D | E | rounds |
|---|---:|---:|---:|---:|
| musl1336:4 | 52.386 | 0.991 | 0.997 | 186 |
| lua33:1 | 19.107 | 0.998 | 1.001 | 186 |
| ctest220:1 | 18.932 | 1.002 | 1.001 | 186 |
| musl1336 | 17.717 | 0.994 | 0.981 | 186 |
| lua33 | 5.411 | 1.004 | 0.999 | 186 |
| shell | 3.218 | 1.002 | 1.004 | 186 |
| radbin | 9.287 | 0.995 | 0.994 | 186 |
| geometric mean | | 0.998 | 0.996 | |

### `h53`

**E** = `buster-cc`.

| row | E ms | | rounds |
|---|---:|---:|
| radbin | 9.266 |  | 200 |
| radbint24 | 9.217 |  | 200 |
| radbint32 | 9.246 |  | 200 |
| radbint40 | 9.262 |  | 200 |
| lnk | 11.895 |  | 200 |
| lnkt24 | 11.996 |  | 200 |
| lnkt32 | 11.942 |  | 200 |
| lnkt40 | 11.940 |  | 200 |
| shell | 3.159 |  | 200 |
| shellt32 | 3.168 |  | 200 |
| shellt40 | 3.128 |  | 200 |
| sqlite3 | 8.358 |  | 200 |
| sqlite3t32 | 8.380 |  | 200 |
| sqlite3t40 | 8.363 |  | 200 |
| raddbg | 34.806 |  | 200 |
| raddbgt32 | 34.799 |  | 200 |
| geometric mean | |  | |

### `h54`

**A** = `buster-cc`; **M** = `buster-cc`; **Z** = `buster-cc`; **U** = `buster-cc`.

| row | A ms |M | Z | U | rounds |
|---|---:|---:|---:|---:|---:|
| musl1336:4 | 81.314 | 1.091 | 1.546 | 1.519 | 115 |
| lua33:1 | 26.503 | 1.015 | 1.400 | 1.384 | 115 |
| ctest220:1 | 31.407 | 1.058 | 1.652 | 1.622 | 115 |
| musl1336 | 26.384 | 1.257 | 1.453 | 1.451 | 115 |
| lua33 | 7.994 | 1.135 | 1.483 | 1.475 | 115 |
| ctest220 | 2.726 | 0.952 | 1.204 | 1.202 | 115 |
| sqlite3 | 9.450 | 0.984 | 1.113 | 1.098 | 115 |
| shell | 3.703 | 1.003 | 1.148 | 1.147 | 115 |
| lnk | 13.679 | 0.966 | 1.129 | 1.129 | 115 |
| radbin | 10.386 | 0.967 | 1.124 | 1.114 | 115 |
| raddbg | 36.703 | 0.962 | 1.066 | 1.061 | 115 |
| geometric mean | | 1.032 | 1.287 | 1.277 | |

### `h56`

**A** = `buster-cc`; **B** = `buster-cc`; **M** = `buster-cc`; **H** = `buster-cc`.

| row | A ms |B | M | H | rounds |
|---|---:|---:|---:|---:|---:|
| musl1336:4 | 81.246 | 1.111 | 1.089 | 1.510 | 106 |
| lua33:1 | 26.412 | 1.040 | 1.014 | 1.379 | 106 |
| ctest220:1 | 31.244 | 1.094 | 1.052 | 1.629 | 106 |
| musl1336 | 26.332 | 1.292 | 1.249 | 1.425 | 106 |
| lua33 | 7.984 | 1.163 | 1.132 | 1.461 | 106 |
| ctest220 | 2.723 | 1.011 | 0.951 | 1.188 | 106 |
| sqlite3 | 9.434 | 1.011 | 0.983 | 1.095 | 106 |
| shell | 3.694 | 1.025 | 0.999 | 1.148 | 106 |
| lnk | 13.587 | 1.006 | 0.961 | 1.117 | 106 |
| radbin | 10.367 | 1.009 | 0.961 | 1.108 | 106 |
| raddbg | 36.053 | 1.019 | 0.958 | 1.052 | 106 |
| geometric mean | | 1.068 | 1.028 | 1.269 | |

### `h57`

**A** = `buster-cc`; **B** = `buster-cc`; **M** = `buster-cc`; **H** = `buster-cc`.

| row | A ms |B | M | H | rounds |
|---|---:|---:|---:|---:|---:|
| musl1336:4 | 80.936 | 1.114 | 1.088 | 1.509 | 106 |
| lua33:1 | 26.358 | 1.039 | 1.012 | 1.377 | 106 |
| ctest220:1 | 31.288 | 1.099 | 1.049 | 1.633 | 106 |
| musl1336 | 26.299 | 1.294 | 1.243 | 1.428 | 106 |
| lua33 | 7.976 | 1.166 | 1.126 | 1.462 | 106 |
| ctest220 | 2.713 | 1.007 | 0.950 | 1.181 | 106 |
| sqlite3 | 9.441 | 1.013 | 0.984 | 1.099 | 106 |
| shell | 3.670 | 1.024 | 0.994 | 1.139 | 106 |
| lnk | 13.608 | 1.015 | 0.962 | 1.119 | 106 |
| radbin | 10.379 | 1.011 | 0.959 | 1.103 | 106 |
| raddbg | 36.353 | 1.018 | 0.956 | 1.048 | 106 |
| geometric mean | | 1.070 | 1.026 | 1.267 | |

### `h58`

**A** = `buster-cc`; **B** = `buster-cc`; **M** = `buster-cc`; **H** = `buster-cc`.

| row | A ms |B | M | H | rounds |
|---|---:|---:|---:|---:|---:|
| musl1336:4 | 81.044 | 1.110 | 1.084 | 1.512 | 106 |
| lua33:1 | 26.481 | 1.039 | 1.019 | 1.371 | 106 |
| ctest220:1 | 31.270 | 1.096 | 1.047 | 1.630 | 106 |
| musl1336 | 26.347 | 1.301 | 1.248 | 1.432 | 106 |
| lua33 | 7.998 | 1.167 | 1.129 | 1.463 | 106 |
| ctest220 | 2.729 | 1.010 | 0.950 | 1.183 | 106 |
| sqlite3 | 9.450 | 1.012 | 0.982 | 1.094 | 106 |
| shell | 3.687 | 1.022 | 0.992 | 1.133 | 106 |
| lnk | 13.594 | 1.010 | 0.963 | 1.113 | 106 |
| radbin | 10.301 | 1.010 | 0.958 | 1.100 | 106 |
| raddbg | 35.921 | 1.018 | 0.955 | 1.044 | 106 |
| geometric mean | | 1.069 | 1.026 | 1.265 | |

### `h59`

**A** = `buster-cc`; **B** = `buster-cc`; **M** = `buster-cc`; **H** = `buster-cc`.

| row | A ms |B | M | H | rounds |
|---|---:|---:|---:|---:|---:|
| musl1336:4 | 81.083 | 1.113 | 1.084 | 1.511 | 106 |
| lua33:1 | 26.420 | 1.042 | 1.012 | 1.380 | 106 |
| ctest220:1 | 31.175 | 1.093 | 1.041 | 1.633 | 106 |
| musl1336 | 26.349 | 1.308 | 1.255 | 1.428 | 106 |
| lua33 | 7.977 | 1.168 | 1.125 | 1.452 | 106 |
| ctest220 | 2.715 | 1.013 | 0.943 | 1.184 | 106 |
| sqlite3 | 9.417 | 1.016 | 0.980 | 1.093 | 106 |
| shell | 3.670 | 1.027 | 0.991 | 1.131 | 106 |
| lnk | 13.603 | 1.013 | 0.963 | 1.116 | 106 |
| radbin | 10.323 | 1.011 | 0.956 | 1.098 | 106 |
| raddbg | 35.816 | 1.021 | 0.954 | 1.047 | 106 |
| geometric mean | | 1.072 | 1.024 | 1.265 | |

### `null2`

**null** = `null` (B again).

| row | null ms | | rounds |
|---|---:|---:|
| ctest220:1 | 3.481 |  | 30 |
| lua33:1 | 0.517 |  | 30 |
| sqlite3 | 0.015 |  | 30 |
| geometric mean | |  | |

### `ti1`

**X** = `vX1` (e3badcef (built 11:39 UTC: "Commit the merge, make the layout again, queue the timing")).

| row | X ms | | rounds |
|---|---:|---:|
| geometric mean | |  | |

### `ti2`

**X** = `vX1` (e3badcef (built 11:39 UTC: "Commit the merge, make the layout again, queue the timing")).

| row | X ms | | rounds |
|---|---:|---:|
| sqlite3 | 8.370 |  | 200 |
| sqlite3t32 | 8.344 |  | 200 |
| sqlite3t64 | 8.297 |  | 200 |
| shell | 3.095 |  | 200 |
| shellt32 | 3.117 |  | 200 |
| shellt64 | 3.136 |  | 200 |
| raddbg | 33.879 |  | 200 |
| raddbgt32 | 33.829 |  | 200 |
| raddbgt64 | 33.805 |  | 200 |
| radbin | 9.154 |  | 200 |
| radbint32 | 8.999 |  | 200 |
| radbint64 | 9.012 |  | 200 |
| geometric mean | |  | |

### `h60`

**A** = `A3` (d916139e with nothing added: A at four placements); **B** = `B3` (de36fcc4: B at four placements); **M** = `mn19` (main 4b9722fe); **H** = `vz` (b9dbbe2d: constants and code in one segment, no protected pages).

| row | A ms |B | M | H | rounds |
|---|---:|---:|---:|---:|---:|
| musl1336:4 | 81.140 | 1.116 | 1.082 | 1.511 | 105 |
| lua33:1 | 26.261 | 1.037 | 0.994 | 1.368 | 105 |
| ctest220:1 | 31.444 | 1.098 | 1.040 | 1.623 | 105 |
| musl1336 | 26.462 | 1.302 | 1.253 | 1.425 | 105 |
| lua33 | 7.974 | 1.165 | 1.125 | 1.447 | 105 |
| ctest220 | 2.715 | 1.010 | 0.951 | 1.160 | 105 |
| sqlite3 | 9.430 | 1.015 | 0.979 | 1.090 | 105 |
| shell | 3.688 | 1.032 | 0.994 | 1.133 | 105 |
| lnk | 13.643 | 1.013 | 0.961 | 1.109 | 105 |
| radbin | 10.382 | 1.013 | 0.955 | 1.093 | 105 |
| raddbg | 36.166 | 1.021 | 0.948 | 1.039 | 105 |
| geometric mean | | 1.071 | 1.022 | 1.258 | |

### `h61`

**A** = `A3` (d916139e with nothing added: A at four placements); **B** = `B3` (de36fcc4: B at four placements); **M** = `mn19` (main 4b9722fe); **H** = `vz` (b9dbbe2d: constants and code in one segment, no protected pages).

| row | A ms |B | M | H | rounds |
|---|---:|---:|---:|---:|---:|
| musl1336:4 | 81.081 | 1.115 | 1.080 | 1.507 | 106 |
| lua33:1 | 26.344 | 1.041 | 0.999 | 1.370 | 106 |
| ctest220:1 | 31.400 | 1.097 | 1.038 | 1.625 | 106 |
| musl1336 | 26.315 | 1.293 | 1.237 | 1.415 | 106 |
| lua33 | 7.981 | 1.164 | 1.124 | 1.444 | 106 |
| ctest220 | 2.715 | 1.010 | 0.931 | 1.176 | 106 |
| sqlite3 | 9.413 | 1.016 | 0.979 | 1.088 | 106 |
| shell | 3.673 | 1.021 | 0.987 | 1.127 | 106 |
| lnk | 13.567 | 1.011 | 0.956 | 1.106 | 106 |
| radbin | 10.304 | 1.010 | 0.952 | 1.093 | 106 |
| raddbg | 35.892 | 1.020 | 0.946 | 1.042 | 106 |
| geometric mean | | 1.069 | 1.017 | 1.258 | |

### `h62`

**H** = `vz` (b9dbbe2d: constants and code in one segment, no protected pages); **R** = `vzr` (b9dbbe2d with the read-only segment, which is 296492cb); **P** = `vzp` (vzr with lld's -z relro).

| row | H ms |R | P | rounds |
|---|---:|---:|---:|---:|
| ctest220:1 | 19.348 | 0.997 | 0.965 | 202 |
| lua33:1 | 19.331 | 0.997 | 0.987 | 202 |
| musl1336:4 | 53.428 | 0.998 | 0.973 | 202 |
| ctest220 | 2.394 | 0.978 | 1.002 | 202 |
| shell | 3.241 | 1.002 | 0.995 | 202 |
| sqlite3 | 8.681 | 1.002 | 1.006 | 202 |
| lua33 | 5.475 | 0.999 | 1.000 | 202 |
| geometric mean | | 0.996 | 0.990 | |

### `h63`

**A** = `A3` (d916139e with nothing added: A at four placements); **B** = `B3` (de36fcc4: B at four placements); **M** = `mn19` (main 4b9722fe); **H** = `vzr` (b9dbbe2d with the read-only segment, which is 296492cb).

| row | A ms |B | M | H | rounds |
|---|---:|---:|---:|---:|---:|
| musl1336:4 | 81.072 | 1.113 | 1.080 | 1.502 | 106 |
| lua33:1 | 26.232 | 1.037 | 0.993 | 1.368 | 106 |
| ctest220:1 | 31.396 | 1.096 | 1.040 | 1.615 | 106 |
| musl1336 | 26.284 | 1.295 | 1.232 | 1.424 | 106 |
| lua33 | 7.980 | 1.164 | 1.127 | 1.449 | 106 |
| ctest220 | 2.724 | 1.018 | 0.950 | 1.189 | 106 |
| sqlite3 | 9.413 | 1.015 | 0.978 | 1.094 | 106 |
| shell | 3.677 | 1.026 | 0.985 | 1.131 | 106 |
| lnk | 13.604 | 1.009 | 0.955 | 1.111 | 106 |
| radbin | 10.363 | 1.009 | 0.952 | 1.095 | 106 |
| raddbg | 35.771 | 1.020 | 0.946 | 1.039 | 106 |
| geometric mean | | 1.070 | 1.018 | 1.260 | |

### `h64`

**A** = `A3` (d916139e with nothing added: A at four placements); **B** = `B3` (de36fcc4: B at four placements); **M** = `mn19` (main 4b9722fe); **H** = `vzr` (b9dbbe2d with the read-only segment, which is 296492cb).

| row | A ms |B | M | H | rounds |
|---|---:|---:|---:|---:|---:|
| musl1336:4 | 81.603 | 1.116 | 1.080 | 1.510 | 105 |
| lua33:1 | 26.387 | 1.036 | 0.996 | 1.360 | 105 |
| ctest220:1 | 31.520 | 1.087 | 1.033 | 1.611 | 105 |
| musl1336 | 26.407 | 1.282 | 1.228 | 1.421 | 105 |
| lua33 | 8.006 | 1.162 | 1.125 | 1.444 | 105 |
| ctest220 | 2.721 | 1.005 | 0.945 | 1.175 | 105 |
| sqlite3 | 9.448 | 1.012 | 0.979 | 1.094 | 105 |
| shell | 3.694 | 1.024 | 0.994 | 1.134 | 105 |
| lnk | 13.617 | 1.006 | 0.956 | 1.111 | 105 |
| radbin | 10.364 | 1.008 | 0.953 | 1.097 | 105 |
| raddbg | 36.038 | 1.017 | 0.946 | 1.041 | 105 |
| geometric mean | | 1.066 | 1.018 | 1.259 | |

### `h65`

**H** = `m9` (fde5f7b1: the pull request's head when the last table was made); **N** = `m9n` (m9's object linked without the protected pages); **R** = `m9r` (m9's object linked with lld's -z relro and without them).

| row | H ms |N | R | rounds |
|---|---:|---:|---:|---:|
| musl1336:4 | 53.650 | 0.997 | 0.975 | 305 |
| lua33:1 | 19.308 | 1.000 | 0.993 | 305 |
| ctest220:1 | 19.186 | 1.000 | 0.970 | 305 |
| geometric mean | | 0.999 | 0.979 | |

### `h66`

**A** = `A3` (d916139e with nothing added: A at four placements); **B** = `B3` (de36fcc4: B at four placements); **M** = `mn21` (main ef7f31cd (#6988), whose buster-cc is mn20's file); **H** = `m9` (fde5f7b1: the pull request's head when the last table was made).

| row | A ms |B | M | H | rounds |
|---|---:|---:|---:|---:|---:|
| musl1336:4 | 80.959 | 1.115 | 1.083 | 1.502 | 105 |
| lua33:1 | 26.334 | 1.040 | 0.999 | 1.363 | 105 |
| ctest220:1 | 31.304 | 1.099 | 1.047 | 1.614 | 105 |
| musl1336 | 26.345 | 1.294 | 1.250 | 1.409 | 105 |
| lua33 | 7.987 | 1.163 | 1.130 | 1.436 | 105 |
| ctest220 | 2.717 | 1.007 | 0.963 | 1.183 | 105 |
| sqlite3 | 9.452 | 1.016 | 0.978 | 1.090 | 105 |
| shell | 3.674 | 1.023 | 0.988 | 1.124 | 105 |
| lnk | 13.640 | 1.013 | 0.961 | 1.114 | 105 |
| radbin | 10.411 | 1.010 | 0.954 | 1.094 | 105 |
| raddbg | 36.356 | 1.020 | 0.948 | 1.043 | 105 |
| geometric mean | | 1.069 | 1.024 | 1.256 | |

### `h67`

**A** = `A3` (d916139e with nothing added: A at four placements); **B** = `B3` (de36fcc4: B at four placements); **M** = `mn21` (main ef7f31cd (#6988), whose buster-cc is mn20's file); **H** = `m9` (fde5f7b1: the pull request's head when the last table was made).

| row | A ms |B | M | H | rounds |
|---|---:|---:|---:|---:|---:|
| musl1336:4 | 80.878 | 1.110 | 1.080 | 1.497 | 105 |
| lua33:1 | 26.366 | 1.040 | 0.999 | 1.366 | 105 |
| ctest220:1 | 31.233 | 1.096 | 1.044 | 1.614 | 105 |
| musl1336 | 26.400 | 1.293 | 1.244 | 1.426 | 105 |
| lua33 | 7.967 | 1.163 | 1.125 | 1.433 | 105 |
| ctest220 | 2.722 | 1.011 | 0.958 | 1.199 | 105 |
| sqlite3 | 9.466 | 1.018 | 0.983 | 1.093 | 105 |
| shell | 3.689 | 1.026 | 0.991 | 1.130 | 105 |
| lnk | 13.653 | 1.010 | 0.963 | 1.118 | 105 |
| radbin | 10.427 | 1.011 | 0.956 | 1.096 | 105 |
| raddbg | 36.584 | 1.019 | 0.950 | 1.043 | 105 |
| geometric mean | | 1.069 | 1.023 | 1.260 | |
