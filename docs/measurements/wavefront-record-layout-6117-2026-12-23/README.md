# Wavefront: record layout (buster#6117, #6118, #6119)

Main `9dd989d` against the branch `claude/wavefront-layout-6117`: `buster-wf-cc` places nested, anonymous and bit-field members
as clang does. None of the four corpora has a type whose layout changes, so their objects are identical (1 + 1 + 33 + 1,336).

- **Host:** Ryzen 7 9700X (`benchpress`), under `exclusive.sh`, pinned to CPU 2. One hold for each corpus.
- **Binaries:** both arms built there by `build.sh` with the staged clang 23.1.4, at the eight standard placements. The five hot
  symbols sit at the same place in both arms at each pad; the warm `wf_handle_directive` and `wf_warp_inactive_if` moved, so
  `--check-placements` reports a mismatch and only the whole sweep speaks for the code.
- **Run:** `pair.sh`: `wf_bench --pair --copies 4`, arms base, head and base again (the A/A control), 25 rounds, musl 9.
- **Ratios:** `ratio.py`, from the raw samples: the means of the copies' after-itself medians.

## Run 4: the member loop keeps its registers

Main `a8c8ac018` against `ec24c3741`, both drivers, after run 3's miss. **Every cell is within 1%**, but for one that could not be
read (below). The largest ratio is 1.0064 in `buster-wf-cc` (shell p0); Lua at p2112, 1.0134 in run 3, is 1.0021. In
`buster-wf-opt -O2` it is 1.0036.

**What run 3's miss was.** Not placement alone, as run 3 has it. `step.c` single-steps a compile of `lapi.c` and counts every
address: the struct body parser ran 5,720 more instructions of 7.1 M, about 25 for each of 226 members (`main.ann.txt`,
`before.ann.txt`). The state for packing, requests, bit-fields and nested bodies was live in the member loop, so the token limit and
more were spilled. Those are functions of their own now. Two guesses made before counting, fewer reads of the `packed` flag and an
inline test for it, had made it worse.

**musl at `-O2`, p2640, could not be read.** One of base's four copies ran in the machine's fast state (10% faster), so head and base
again both read 1.0230, and head to base again 1.0000. Repeated (`again-p2640.log`), one of head's copies did: 0.9765, and its other
three copies average 1.0004 of base.

The pull request's head has since merged `main` `fba451c4f`, with a refusal of named `__int128` bit-fields in the bit-field function.
Its instructions against that `main` are the same: Lua +0.04%, `sqlite3.c` 0.00%, musl +0.04% (`ins-final.log`).

### buster-wf-cc, run 4

| Corpus | Pad | base | head | base again | head to base again | base copies spread |
|---|---|---:|---:|---:|---:|---:|
| sqlite | p0 | 8.918 ms | 0.9978 | 0.9964 | 1.0015 | 1.54% |
| sqlite | p528 | 8.855 ms | 1.0019 | 1.0068 | 0.9951 | 0.19% |
| sqlite | p1056 | 8.913 ms | 0.9968 | 0.9972 | 0.9996 | 1.39% |
| sqlite | p1584 | 8.867 ms | 0.9991 | 0.9995 | 0.9996 | 0.16% |
| sqlite | p2112 | 8.895 ms | 0.9998 | 1.0013 | 0.9985 | 0.70% |
| sqlite | p2640 | 8.881 ms | 1.0010 | 0.9998 | 1.0013 | 0.12% |
| sqlite | p3168 | 8.899 ms | 0.9986 | 0.9998 | 0.9987 | 0.50% |
| sqlite | p3696 | 8.866 ms | 1.0016 | 1.0002 | 1.0014 | 0.26% |
| sqlite | mean | | 0.9996 | 1.0001 | 0.9995 | |
| shell | p0 | 3.277 ms | 1.0064 | 1.0035 | 1.0029 | 0.37% |
| shell | p528 | 3.273 ms | 1.0014 | 0.9997 | 1.0016 | 0.56% |
| shell | p1056 | 3.288 ms | 0.9976 | 0.9976 | 1.0000 | 1.83% |
| shell | p1584 | 3.277 ms | 1.0031 | 1.0019 | 1.0012 | 0.12% |
| shell | p2112 | 3.299 ms | 0.9973 | 0.9977 | 0.9996 | 1.52% |
| shell | p2640 | 3.275 ms | 1.0013 | 1.0003 | 1.0009 | 0.43% |
| shell | p3168 | 3.284 ms | 1.0007 | 1.0029 | 0.9978 | 0.51% |
| shell | p3696 | 3.283 ms | 1.0016 | 0.9995 | 1.0020 | 0.40% |
| shell | mean | | 1.0012 | 1.0004 | 1.0008 | |
| lua | p0 | 7.463 ms | 1.0044 | 1.0014 | 1.0030 | 0.22% |
| lua | p528 | 7.462 ms | 1.0060 | 0.9999 | 1.0061 | 0.80% |
| lua | p1056 | 7.521 ms | 1.0022 | 1.0017 | 1.0005 | 0.12% |
| lua | p1584 | 7.512 ms | 0.9995 | 1.0011 | 0.9985 | 0.40% |
| lua | p2112 | 7.486 ms | 1.0021 | 1.0001 | 1.0020 | 0.42% |
| lua | p2640 | 7.474 ms | 1.0027 | 1.0013 | 1.0014 | 0.47% |
| lua | p3168 | 7.497 ms | 1.0012 | 1.0004 | 1.0009 | 0.12% |
| lua | p3696 | 7.510 ms | 0.9987 | 0.9985 | 1.0002 | 1.28% |
| lua | mean | | 1.0021 | 1.0005 | 1.0016 | |
| musl | p0 | 25.041 ms | 1.0017 | 1.0001 | 1.0016 | 0.37% |
| musl | p528 | 25.057 ms | 1.0038 | 1.0014 | 1.0024 | 0.61% |
| musl | p1056 | 25.141 ms | 1.0008 | 1.0026 | 0.9982 | 0.54% |
| musl | p1584 | 25.136 ms | 0.9988 | 1.0033 | 0.9955 | 0.23% |
| musl | p2112 | 25.099 ms | 1.0013 | 0.9999 | 1.0014 | 0.26% |
| musl | p2640 | 25.106 ms | 1.0006 | 1.0003 | 1.0003 | 0.36% |
| musl | p3168 | 25.110 ms | 1.0043 | 1.0009 | 1.0034 | 0.84% |
| musl | p3696 | 25.189 ms | 1.0017 | 1.0002 | 1.0015 | 0.55% |
| musl | mean | | 1.0016 | 1.0011 | 1.0005 | |

| Corpus | Instructions, base | head | change |
|---|---:|---:|---:|
| sqlite | 103,633,301 | 103,632,617 | -0.00% |
| shell | 36,504,683 | 36,508,152 | +0.01% |
| lua | 85,824,008 | 85,858,671 | +0.04% |
| musl | 282,833,210 | 282,932,336 | +0.04% |

### buster-wf-opt -O2, run 4

| Corpus | Pad | base | head | base again | head to base again | base copies spread |
|---|---|---:|---:|---:|---:|---:|
| sqlite | p0 | 46.252 ms | 1.0024 | 0.9993 | 1.0032 | 0.58% |
| sqlite | p528 | 46.493 ms | 1.0028 | 1.0024 | 1.0005 | 0.07% |
| sqlite | p1056 | 46.235 ms | 1.0009 | 1.0007 | 1.0002 | 0.21% |
| sqlite | p1584 | 46.180 ms | 1.0009 | 1.0016 | 0.9993 | 0.52% |
| sqlite | p2112 | 46.467 ms | 1.0013 | 1.0029 | 0.9984 | 0.42% |
| sqlite | p2640 | 46.437 ms | 0.9986 | 0.9993 | 0.9993 | 0.16% |
| sqlite | p3168 | 46.233 ms | 1.0004 | 0.9997 | 1.0008 | 0.38% |
| sqlite | p3696 | 46.233 ms | 1.0007 | 0.9982 | 1.0025 | 0.90% |
| sqlite | mean | | 1.0010 | 1.0005 | 1.0005 | |
| shell | p0 | 15.332 ms | 1.0036 | 1.0016 | 1.0020 | 0.24% |
| shell | p528 | 15.400 ms | 1.0027 | 1.0006 | 1.0021 | 0.34% |
| shell | p1056 | 15.342 ms | 1.0014 | 0.9995 | 1.0019 | 0.26% |
| shell | p1584 | 15.327 ms | 1.0022 | 1.0013 | 1.0009 | 0.26% |
| shell | p2112 | 15.397 ms | 0.9990 | 0.9996 | 0.9994 | 0.15% |
| shell | p2640 | 15.388 ms | 1.0004 | 0.9992 | 1.0012 | 0.25% |
| shell | p3168 | 15.356 ms | 0.9986 | 0.9996 | 0.9990 | 0.42% |
| shell | p3696 | 15.327 ms | 0.9994 | 0.9986 | 1.0008 | 0.32% |
| shell | mean | | 1.0009 | 1.0000 | 1.0009 | |
| lua | p0 | 66.582 ms | 0.9979 | 0.9979 | 1.0001 | 0.30% |
| lua | p528 | 66.483 ms | 1.0006 | 1.0014 | 0.9991 | 0.11% |
| lua | p1056 | 66.479 ms | 0.9989 | 1.0005 | 0.9984 | 0.19% |
| lua | p1584 | 66.453 ms | 1.0010 | 1.0017 | 0.9994 | 0.19% |
| lua | p2112 | 66.695 ms | 0.9963 | 0.9990 | 0.9974 | 0.51% |
| lua | p2640 | 66.556 ms | 0.9982 | 1.0008 | 0.9974 | 0.46% |
| lua | p3168 | 66.484 ms | 0.9997 | 1.0003 | 0.9994 | 0.38% |
| lua | p3696 | 66.400 ms | 1.0003 | 0.9994 | 1.0008 | 0.53% |
| lua | mean | | 0.9991 | 1.0001 | 0.9990 | |
| musl | p0 | 355.976 ms | 1.0010 | 1.0029 | 0.9981 | 0.47% |
| musl | p528 | 354.001 ms | 0.9973 | 0.9971 | 1.0002 | 0.49% |
| musl | p1056 | 357.997 ms | 1.0002 | 0.9983 | 1.0019 | 0.34% |
| musl | p1584 | 349.378 ms | 1.0010 | 0.9990 | 1.0020 | 0.72% |
| musl | p2112 | 356.949 ms | 0.9984 | 0.9980 | 1.0005 | 0.77% |
| musl | p2640 | 343.995 ms | 1.0230 | 1.0230 | 1.0000 | 10.16% |
| musl | p3168 | 358.309 ms | 0.9989 | 0.9968 | 1.0022 | 0.75% |
| musl | p3696 | 347.318 ms | 1.0013 | 1.0018 | 0.9995 | 0.28% |
| musl | mean | | 1.0026 | 1.0021 | 1.0005 | |

| Corpus | Instructions, base | head | change |
|---|---:|---:|---:|
| sqlite | 459,247,551 | 459,280,407 | +0.01% |
| shell | 140,797,531 | 140,810,605 | +0.01% |
| lua | 222,566,220 | 222,655,709 | +0.04% |
| musl | 325,133,977 | 325,238,100 | +0.03% |

## Run 3: both drivers, on #6211

`1e557930b` (#6211, which this branch contains and which landed first) against `6e93e275b`, the pull request's head, for
`buster-wf-cc` and `buster-wf-opt -O2`. All objects are identical. The method is run 2's; musl at `-O2` compiles a quarter of its
files at each placement (`run3/pair2.sh`), so that a hold stays under two minutes.

**63 of 64 cells are within 1%. One is not: Lua in `buster-wf-cc` at p2112, 1.0134.** Eight copies an arm confirm it: 1.0107
there and at most 1.0041 at the other seven. The next largest in the whole run are 1.0062 (`buster-wf-cc`) and 1.0055 (`-O2`).

The counters (`run3/cnt.log`, medians of three rounds of 20 runs) say that it is this placement and not more work:

| Lua, head to base | p0 | p1056 | p2112 |
|---|---:|---:|---:|
| User instructions | 1.0014 | 1.0014 | 1.0014 |
| User cycles | 1.0010 | 0.9998 | 1.0108 |
| Mispredicted branches | 1.0059 | 0.9973 | 1.0229 |
| Op-cache misses | 1.0019 | 1.0025 | 1.0120 |
| Slots with no op from the front end | 0.9966 | 0.9961 | 1.0149 |

### buster-wf-cc, run 3

| Corpus | Pad | base | head | base again | head to base again | base copies spread |
|---|---|---:|---:|---:|---:|---:|
| sqlite | p0 | 8.851 ms | 1.0013 | 0.9993 | 1.0021 | 0.43% |
| sqlite | p528 | 8.869 ms | 0.9964 | 0.9971 | 0.9993 | 0.91% |
| sqlite | p1056 | 8.853 ms | 1.0005 | 0.9986 | 1.0019 | 0.12% |
| sqlite | p1584 | 8.833 ms | 0.9983 | 1.0029 | 0.9954 | 0.39% |
| sqlite | p2112 | 8.815 ms | 1.0018 | 1.0018 | 1.0000 | 0.08% |
| sqlite | p2640 | 8.865 ms | 1.0003 | 0.9996 | 1.0007 | 0.41% |
| sqlite | p3168 | 8.857 ms | 1.0011 | 1.0014 | 0.9997 | 0.15% |
| sqlite | p3696 | 8.846 ms | 1.0003 | 1.0036 | 0.9967 | 0.25% |
| sqlite | mean | | 1.0000 | 1.0005 | 0.9995 | |
| shell | p0 | 3.281 ms | 1.0027 | 1.0021 | 1.0006 | 0.80% |
| shell | p528 | 3.276 ms | 1.0014 | 1.0007 | 1.0007 | 0.29% |
| shell | p1056 | 3.301 ms | 1.0017 | 1.0010 | 1.0007 | 0.20% |
| shell | p1584 | 3.308 ms | 0.9994 | 1.0025 | 0.9969 | 0.24% |
| shell | p2112 | 3.302 ms | 1.0030 | 1.0022 | 1.0008 | 0.24% |
| shell | p2640 | 3.300 ms | 1.0022 | 1.0010 | 1.0012 | 0.15% |
| shell | p3168 | 3.308 ms | 1.0023 | 1.0005 | 1.0018 | 0.79% |
| shell | p3696 | 3.296 ms | 1.0037 | 1.0024 | 1.0013 | 0.10% |
| shell | mean | | 1.0020 | 1.0016 | 1.0005 | |
| lua | p0 | 7.432 ms | 1.0037 | 0.9968 | 1.0069 | 0.57% |
| lua | p528 | 7.427 ms | 1.0004 | 1.0014 | 0.9989 | 0.43% |
| lua | p1056 | 7.458 ms | 1.0062 | 1.0012 | 1.0050 | 0.36% |
| lua | p1584 | 7.434 ms | 1.0025 | 1.0035 | 0.9990 | 0.30% |
| lua | p2112 | 7.409 ms | 1.0134 | 1.0012 | 1.0122 | 0.26% |
| lua | p2640 | 7.471 ms | 1.0002 | 0.9986 | 1.0016 | 0.51% |
| lua | p3168 | 7.492 ms | 1.0026 | 1.0004 | 1.0023 | 0.38% |
| lua | p3696 | 7.485 ms | 1.0016 | 0.9995 | 1.0021 | 0.51% |
| lua | mean | | 1.0038 | 1.0003 | 1.0035 | |
| musl | p0 | 24.951 ms | 1.0011 | 0.9999 | 1.0012 | 0.53% |
| musl | p528 | 24.984 ms | 1.0036 | 1.0011 | 1.0025 | 0.52% |
| musl | p1056 | 25.019 ms | 1.0016 | 1.0043 | 0.9974 | 0.28% |
| musl | p1584 | 25.013 ms | 1.0014 | 1.0018 | 0.9996 | 0.35% |
| musl | p2112 | 24.961 ms | 1.0041 | 1.0006 | 1.0035 | 0.26% |
| musl | p2640 | 25.152 ms | 0.9979 | 1.0001 | 0.9979 | 0.65% |
| musl | p3168 | 25.179 ms | 1.0020 | 1.0020 | 1.0001 | 0.20% |
| musl | p3696 | 25.160 ms | 0.9996 | 1.0020 | 0.9976 | 0.43% |
| musl | mean | | 1.0014 | 1.0015 | 1.0000 | |

| Corpus | Instructions, base | head | change |
|---|---:|---:|---:|
| sqlite | 103,162,518 | 103,221,798 | +0.06% |
| shell | 36,401,786 | 36,418,148 | +0.04% |
| lua | 85,642,964 | 85,763,481 | +0.14% |
| musl | 282,494,557 | 282,876,628 | +0.14% |

### buster-wf-cc on Lua, eight copies

| Corpus | Pad | base | head | base again | head to base again | base copies spread |
|---|---|---:|---:|---:|---:|---:|
| lua | p0 | 7.417 ms | 1.0041 | 1.0016 | 1.0025 | 0.94% |
| lua | p528 | 7.426 ms | 1.0025 | 1.0024 | 1.0001 | 0.57% |
| lua | p1056 | 7.453 ms | 1.0025 | 1.0004 | 1.0021 | 0.44% |
| lua | p1584 | 7.450 ms | 1.0008 | 0.9998 | 1.0010 | 0.52% |
| lua | p2112 | 7.409 ms | 1.0107 | 1.0003 | 1.0104 | 0.56% |
| lua | p2640 | 7.465 ms | 1.0015 | 0.9997 | 1.0018 | 0.78% |
| lua | p3168 | 7.499 ms | 1.0005 | 0.9995 | 1.0010 | 1.06% |
| lua | p3696 | 7.485 ms | 1.0036 | 1.0013 | 1.0023 | 0.43% |
| lua | mean | | 1.0033 | 1.0006 | 1.0026 | |

### buster-wf-opt -O2, run 3

| Corpus | Pad | base | head | base again | head to base again | base copies spread |
|---|---|---:|---:|---:|---:|---:|
| sqlite | p0 | 46.129 ms | 1.0022 | 1.0000 | 1.0022 | 0.25% |
| sqlite | p528 | 45.939 ms | 1.0055 | 1.0012 | 1.0043 | 0.24% |
| sqlite | p1056 | 46.123 ms | 1.0005 | 1.0010 | 0.9995 | 0.12% |
| sqlite | p1584 | 46.427 ms | 0.9976 | 0.9985 | 0.9991 | 0.85% |
| sqlite | p2112 | 46.168 ms | 1.0017 | 1.0016 | 1.0001 | 0.28% |
| sqlite | p2640 | 46.221 ms | 1.0017 | 0.9981 | 1.0035 | 1.06% |
| sqlite | p3168 | 46.245 ms | 0.9987 | 0.9970 | 1.0017 | 0.35% |
| sqlite | p3696 | 46.390 ms | 0.9971 | 1.0008 | 0.9963 | 0.22% |
| sqlite | mean | | 1.0006 | 0.9998 | 1.0008 | |
| shell | p0 | 15.321 ms | 1.0022 | 0.9993 | 1.0029 | 0.64% |
| shell | p528 | 15.289 ms | 1.0029 | 1.0016 | 1.0013 | 0.23% |
| shell | p1056 | 15.331 ms | 1.0000 | 1.0019 | 0.9981 | 0.52% |
| shell | p1584 | 15.363 ms | 0.9996 | 1.0005 | 0.9990 | 0.40% |
| shell | p2112 | 15.327 ms | 1.0036 | 1.0024 | 1.0012 | 0.11% |
| shell | p2640 | 15.309 ms | 1.0034 | 0.9988 | 1.0046 | 0.24% |
| shell | p3168 | 15.316 ms | 1.0009 | 0.9999 | 1.0010 | 0.13% |
| shell | p3696 | 15.352 ms | 0.9986 | 1.0001 | 0.9985 | 0.38% |
| shell | mean | | 1.0014 | 1.0006 | 1.0008 | |
| lua | p0 | 66.446 ms | 1.0007 | 0.9993 | 1.0014 | 0.31% |
| lua | p528 | 66.443 ms | 0.9996 | 1.0002 | 0.9994 | 0.24% |
| lua | p1056 | 66.631 ms | 0.9988 | 1.0012 | 0.9976 | 0.48% |
| lua | p1584 | 66.664 ms | 1.0017 | 1.0015 | 1.0002 | 0.39% |
| lua | p2112 | 66.600 ms | 1.0022 | 1.0015 | 1.0007 | 0.50% |
| lua | p2640 | 66.571 ms | 1.0022 | 1.0009 | 1.0013 | 0.31% |
| lua | p3168 | 66.349 ms | 1.0002 | 1.0011 | 0.9991 | 0.27% |
| lua | p3696 | 66.549 ms | 0.9996 | 1.0008 | 0.9988 | 0.23% |
| lua | mean | | 1.0006 | 1.0008 | 0.9998 | |
| musl | p0 | 354.709 ms | 1.0025 | 1.0001 | 1.0024 | 0.47% |
| musl | p528 | 350.895 ms | 0.9535 | 1.0005 | 0.9531 | 0.39% |
| musl | p1056 | 357.765 ms | 0.9999 | 0.9991 | 1.0008 | 0.16% |
| musl | p1584 | 348.440 ms | 0.9971 | 1.0040 | 0.9931 | 0.82% |
| musl | p2112 | 356.715 ms | 0.9955 | 0.9961 | 0.9994 | 0.68% |
| musl | p2640 | 353.394 ms | 0.9947 | 0.9993 | 0.9953 | 0.54% |
| musl | p3168 | 357.875 ms | 1.0006 | 0.9976 | 1.0030 | 0.24% |
| musl | p3696 | 348.059 ms | 1.0004 | 1.0000 | 1.0004 | 0.83% |
| musl | mean | | 0.9930 | 0.9996 | 0.9934 | |

| Corpus | Instructions, base | head | change |
|---|---:|---:|---:|
| sqlite | 458,714,306 | 458,770,232 | +0.01% |
| shell | 140,698,756 | 140,715,265 | +0.01% |
| lua | 222,392,373 | 222,503,610 | +0.05% |
| musl | 325,089,340 | 325,219,112 | +0.04% |

As in #6211's record, musl's 0.9535 is the machine's occasional fast state and no gain.

## Run 2: the final code before #6211 was merged in, `a444319`

| Corpus | Pad | base | head | base again | head to base again | base copies spread |
|---|---|---:|---:|---:|---:|---:|
| sqlite | p0 | 8.887 ms | 0.9927 | 0.9917 | 1.0011 | 3.48% |
| sqlite | p528 | 8.794 ms | 0.9996 | 0.9996 | 1.0001 | 0.16% |
| sqlite | p1056 | 8.807 ms | 1.0013 | 1.0020 | 0.9993 | 0.07% |
| sqlite | p1584 | 8.832 ms | 1.0019 | 0.9989 | 1.0030 | 0.54% |
| sqlite | p2112 | 8.831 ms | 0.9947 | 0.9952 | 0.9994 | 2.39% |
| sqlite | p2640 | 8.817 ms | 1.0009 | 0.9987 | 1.0021 | 0.26% |
| sqlite | p3168 | 8.807 ms | 1.0009 | 1.0005 | 1.0004 | 0.21% |
| sqlite | p3696 | 8.807 ms | 1.0001 | 0.9999 | 1.0002 | 0.28% |
| sqlite | mean | | 0.9990 | 0.9983 | 1.0007 | |
| shell | p0 | 3.267 ms | 1.0004 | 1.0076 | 0.9928 | 0.40% |
| shell | p528 | 3.291 ms | 0.9923 | 0.9909 | 1.0014 | 3.42% |
| shell | p1056 | 3.259 ms | 1.0031 | 1.0021 | 1.0011 | 0.39% |
| shell | p1584 | 3.301 ms | 0.9964 | 0.9997 | 0.9967 | 1.53% |
| shell | p2112 | 3.288 ms | 0.9997 | 0.9994 | 1.0003 | 0.25% |
| shell | p2640 | 3.291 ms | 1.0027 | 1.0027 | 0.9999 | 0.29% |
| shell | p3168 | 3.258 ms | 1.0009 | 1.0012 | 0.9997 | 0.46% |
| shell | p3696 | 3.264 ms | 1.0031 | 1.0033 | 0.9999 | 0.12% |
| shell | mean | | 0.9998 | 1.0009 | 0.9990 | |
| lua | p0 | 7.444 ms | 1.0016 | 1.0005 | 1.0011 | 0.49% |
| lua | p528 | 7.405 ms | 1.0033 | 1.0001 | 1.0032 | 0.42% |
| lua | p1056 | 7.448 ms | 1.0022 | 1.0005 | 1.0017 | 0.38% |
| lua | p1584 | 7.424 ms | 1.0025 | 0.9993 | 1.0032 | 0.51% |
| lua | p2112 | 7.404 ms | 0.9997 | 0.9998 | 0.9999 | 0.41% |
| lua | p2640 | 7.406 ms | 1.0027 | 1.0021 | 1.0006 | 0.38% |
| lua | p3168 | 7.419 ms | 1.0046 | 1.0020 | 1.0026 | 0.27% |
| lua | p3696 | 7.434 ms | 0.9995 | 1.0023 | 0.9972 | 0.24% |
| lua | mean | | 1.0020 | 1.0008 | 1.0012 | |
| musl | p0 | 24.969 ms | 1.0046 | 1.0042 | 1.0004 | 0.48% |
| musl | p528 | 24.986 ms | 0.9988 | 1.0021 | 0.9967 | 0.56% |
| musl | p1056 | 25.096 ms | 1.0024 | 1.0003 | 1.0021 | 0.25% |
| musl | p1584 | 25.126 ms | 0.9955 | 1.0019 | 0.9937 | 0.58% |
| musl | p2112 | 24.934 ms | 0.9997 | 1.0017 | 0.9980 | 0.38% |
| musl | p2640 | 25.075 ms | 0.9984 | 0.9982 | 1.0002 | 0.91% |
| musl | p3168 | 25.036 ms | 1.0024 | 0.9999 | 1.0024 | 0.32% |
| musl | p3696 | 25.214 ms | 0.9913 | 0.9992 | 0.9921 | 0.40% |
| musl | mean | | 0.9991 | 1.0009 | 0.9982 | |

Two base copies (sqlite p0 and p2112) and one in shell p528 read 2 to 3% slow, which favours the head in the `head` column there. The
`head to base again` column has no such copy.

| Corpus | Instructions, base | head | change |
|---|---:|---:|---:|
| sqlite | 102,572,602 | 102,632,195 | +0.06% |
| shell | 36,214,095 | 36,230,458 | +0.05% |
| lua | 85,282,465 | 85,402,983 | +0.14% |
| musl | 281,762,975 | 282,142,665 | +0.13% |

Largest ratio 1.0046 (lua p3168): the 1% gate holds at every placement.

## Run 1: the first version, `94376d7`

| Corpus | Pad | base | head | base again | head to base again | base copies spread |
|---|---|---:|---:|---:|---:|---:|
| sqlite | p0 | 8.830 ms | 1.0102 | 0.9984 | 1.0118 | 0.92% |
| sqlite | p528 | 8.805 ms | 1.0003 | 0.9983 | 1.0020 | 0.40% |
| sqlite | p1056 | 8.824 ms | 1.0015 | 0.9997 | 1.0018 | 0.33% |
| sqlite | p1584 | 8.829 ms | 1.0024 | 1.0007 | 1.0018 | 0.22% |
| sqlite | p2112 | 8.785 ms | 0.9996 | 1.0013 | 0.9983 | 0.36% |
| sqlite | p2640 | 8.807 ms | 1.0012 | 1.0002 | 1.0010 | 0.09% |
| sqlite | p3168 | 8.803 ms | 1.0026 | 1.0008 | 1.0018 | 0.27% |
| sqlite | p3696 | 8.822 ms | 0.9994 | 0.9989 | 1.0005 | 0.75% |
| sqlite | mean | | 1.0021 | 0.9998 | 1.0024 | |
| shell | p0 | 3.262 ms | 0.9997 | 1.0024 | 0.9973 | 0.32% |
| shell | p528 | 3.259 ms | 1.0082 | 0.9997 | 1.0085 | 0.11% |
| shell | p1056 | 3.260 ms | 0.9991 | 1.0000 | 0.9991 | 0.24% |
| shell | p1584 | 3.258 ms | 1.0018 | 1.0017 | 1.0001 | 0.28% |
| shell | p2112 | 3.261 ms | 0.9996 | 0.9977 | 1.0019 | 0.76% |
| shell | p2640 | 3.264 ms | 1.0017 | 1.0014 | 1.0002 | 0.63% |
| shell | p3168 | 3.252 ms | 1.0024 | 1.0042 | 0.9981 | 0.20% |
| shell | p3696 | 3.256 ms | 1.0111 | 1.0060 | 1.0051 | 0.12% |
| shell | mean | | 1.0029 | 1.0016 | 1.0013 | |
| lua | p0 | 7.433 ms | 1.0045 | 1.0024 | 1.0021 | 0.12% |
| lua | p528 | 7.411 ms | 1.0036 | 1.0000 | 1.0035 | 0.52% |
| lua | p1056 | 7.457 ms | 0.9997 | 1.0018 | 0.9979 | 0.48% |
| lua | p1584 | 7.426 ms | 1.0003 | 1.0013 | 0.9989 | 0.36% |
| lua | p2112 | 7.411 ms | 0.9991 | 0.9973 | 1.0018 | 1.10% |
| lua | p2640 | 7.408 ms | 1.0000 | 0.9986 | 1.0014 | 1.26% |
| lua | p3168 | 7.409 ms | 1.0026 | 1.0009 | 1.0016 | 0.64% |
| lua | p3696 | 7.441 ms | 1.0013 | 0.9989 | 1.0023 | 0.64% |
| lua | mean | | 1.0014 | 1.0002 | 1.0012 | |
| musl | p0 | 24.922 ms | 1.0005 | 1.0008 | 0.9997 | 0.70% |
| musl | p528 | 25.017 ms | 0.9996 | 0.9964 | 1.0032 | 0.70% |
| musl | p1056 | 25.284 ms | 1.0030 | 1.0015 | 1.0016 | 0.37% |
| musl | p1584 | 25.092 ms | 0.9943 | 0.9998 | 0.9945 | 0.48% |
| musl | p2112 | 24.886 ms | 1.0024 | 1.0031 | 0.9993 | 0.43% |
| musl | p2640 | 24.949 ms | 1.0035 | 0.9992 | 1.0043 | 0.22% |
| musl | p3168 | 25.005 ms | 1.0017 | 0.9993 | 1.0024 | 0.63% |
| musl | p3696 | 25.126 ms | 0.9978 | 0.9996 | 0.9982 | 0.39% |
| musl | mean | | 1.0004 | 1.0000 | 1.0004 | |

Two cells passed 1%: sqlite p0 (1.0102) and shell p3696 (1.0111), with 0.07 to 0.21% more instructions. That version looked for
`packed` after deferred bodies too, which never have it, and called a function that saves every register for each member. The final
code does neither, and the whole experiment was repeated on it.

`random-layouts.py` is the generator behind the correctness counts in the pull request.
