# Wavefront: record layout (buster#6117, #6118, #6119)

Main `9dd989d` against the branch `claude/wavefront-layout-6117`: `buster-wf-cc` places nested, anonymous and bit-field members
as clang does. None of the four corpora has a type whose layout changes, so their objects are identical (1 + 1 + 33 + 1,336).

- **Host:** Ryzen 7 9700X (`benchpress`), under `exclusive.sh`, pinned to CPU 2. One hold for each corpus.
- **Binaries:** both arms built there by `build.sh` with the staged clang 23.1.4, at the eight standard placements. The five hot
  symbols sit at the same place in both arms at each pad; the warm `wf_handle_directive` and `wf_warp_inactive_if` moved, so
  `--check-placements` reports a mismatch and only the whole sweep speaks for the code.
- **Run:** `pair.sh`: `wf_bench --pair --copies 4`, arms base, head and base again (the A/A control), 25 rounds, musl 9.
- **Ratios:** `ratio.py`, from the raw samples: the means of the copies' after-itself medians.

## Run 2: the final code, `a444319`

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
