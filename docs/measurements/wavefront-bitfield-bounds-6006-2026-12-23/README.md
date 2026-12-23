# Wavefront: a packed bit-field's access stays inside its record (buster#6006)

Two runs of the same change. Run 2 is the one that counts: it has the `main` that the pull request had merged in. The 1% gate
holds in both.

`page-end-bitfields.py` is the generator behind the correctness counts in the pull request.

## Run 2: on `main` `413a64d2e`

`413a64d2e` against `1e557930b`, the pull request's head with that `main` merged in. The method is run 1's (below), except for
musl at `-O2`. All objects are identical in both drivers. Largest head ratios: 1.0074 for `buster-wf-cc` (lua p3696) and 1.0049
for `buster-wf-opt` (shell p1584).

**musl at `-O2`** takes 1.4 s for all files, so nine rounds of one placement hold the machine for six minutes (run 1 did
that, two placements a hold, which is far over the two minutes that a hold may take). Here each placement compiles a quarter of
the files (`run2/pair2.sh`), a different one for each of four placements, so the eight cover all 1,336 files twice at nine
rounds. Its largest head ratio is 1.0009.

**A first try with all files and two rounds is void**; its samples are `two/` in the archive. About one run in twelve, in every
arm, took 1.24 s instead of 1.39 s, and with two rounds one such run moves a copy's median by 5%: base again read 0.9733 to
1.0131 and the head 0.9856 to 1.0143. The same fast state is behind the head's 0.9546 and 0.9560 below, which are no gain: the
runs after another arm read 1.0000 and 0.9998 there.

### buster-wf-cc, run 2

| Corpus | Pad | base | head | base again | head to base again | base copies spread |
|---|---|---:|---:|---:|---:|---:|
| sqlite | p0 | 8.833 ms | 1.0017 | 1.0017 | 1.0001 | 0.23% |
| sqlite | p528 | 8.833 ms | 1.0012 | 1.0001 | 1.0012 | 0.15% |
| sqlite | p1056 | 8.839 ms | 1.0049 | 1.0010 | 1.0039 | 0.10% |
| sqlite | p1584 | 8.841 ms | 0.9992 | 0.9986 | 1.0006 | 0.51% |
| sqlite | p2112 | 8.827 ms | 0.9999 | 1.0007 | 0.9992 | 0.35% |
| sqlite | p2640 | 8.884 ms | 0.9972 | 1.0004 | 0.9968 | 0.16% |
| sqlite | p3168 | 8.931 ms | 1.0017 | 1.0001 | 1.0016 | 0.23% |
| sqlite | p3696 | 8.867 ms | 0.9997 | 1.0014 | 0.9983 | 0.17% |
| sqlite | mean | | 1.0007 | 1.0005 | 1.0002 | |
| shell | p0 | 3.270 ms | 1.0029 | 1.0025 | 1.0004 | 0.64% |
| shell | p528 | 3.271 ms | 1.0025 | 1.0065 | 0.9960 | 0.71% |
| shell | p1056 | 3.295 ms | 0.9964 | 0.9978 | 0.9986 | 0.68% |
| shell | p1584 | 3.281 ms | 1.0032 | 1.0020 | 1.0012 | 0.25% |
| shell | p2112 | 3.274 ms | 0.9993 | 1.0007 | 0.9986 | 0.30% |
| shell | p2640 | 3.279 ms | 1.0019 | 1.0042 | 0.9977 | 0.14% |
| shell | p3168 | 3.282 ms | 1.0016 | 1.0101 | 0.9915 | 0.23% |
| shell | p3696 | 3.282 ms | 1.0021 | 1.0022 | 0.9999 | 0.50% |
| shell | mean | | 1.0012 | 1.0032 | 0.9980 | |
| lua | p0 | 7.434 ms | 0.9990 | 1.0019 | 0.9971 | 0.29% |
| lua | p528 | 7.420 ms | 1.0027 | 1.0048 | 0.9978 | 0.37% |
| lua | p1056 | 7.467 ms | 0.9982 | 0.9995 | 0.9986 | 0.36% |
| lua | p1584 | 7.465 ms | 0.9993 | 0.9992 | 1.0001 | 1.18% |
| lua | p2112 | 7.434 ms | 0.9978 | 1.0023 | 0.9955 | 0.64% |
| lua | p2640 | 7.477 ms | 0.9975 | 1.0003 | 0.9972 | 0.27% |
| lua | p3168 | 7.515 ms | 0.9979 | 0.9977 | 1.0003 | 0.86% |
| lua | p3696 | 7.444 ms | 1.0074 | 1.0025 | 1.0049 | 0.43% |
| lua | mean | | 1.0000 | 1.0010 | 0.9989 | |
| musl | p0 | 24.954 ms | 1.0007 | 1.0023 | 0.9984 | 0.19% |
| musl | p528 | 24.933 ms | 0.9998 | 0.9987 | 1.0011 | 0.41% |
| musl | p1056 | 25.089 ms | 1.0005 | 1.0028 | 0.9977 | 0.35% |
| musl | p1584 | 25.017 ms | 0.9998 | 0.9981 | 1.0018 | 0.89% |
| musl | p2112 | 24.953 ms | 0.9996 | 1.0002 | 0.9993 | 0.72% |
| musl | p2640 | 24.993 ms | 1.0010 | 0.9989 | 1.0021 | 0.81% |
| musl | p3168 | 25.094 ms | 1.0007 | 1.0011 | 0.9995 | 0.80% |
| musl | p3696 | 24.990 ms | 1.0041 | 1.0014 | 1.0026 | 0.55% |
| musl | mean | | 1.0008 | 1.0004 | 1.0003 | |

| Corpus | Instructions, base | head | change |
|---|---:|---:|---:|
| sqlite | 103,110,704 | 103,161,925 | +0.050% |
| shell | 36,392,854 | 36,401,049 | +0.023% |
| lua | 85,589,286 | 85,643,734 | +0.064% |
| musl | 282,327,222 | 282,498,236 | +0.061% |

### buster-wf-opt -O2, run 2

| Corpus | Pad | base | head | base again | head to base again | base copies spread |
|---|---|---:|---:|---:|---:|---:|
| sqlite | p0 | 46.091 ms | 1.0014 | 1.0011 | 1.0003 | 0.31% |
| sqlite | p528 | 46.045 ms | 0.9984 | 1.0016 | 0.9969 | 0.13% |
| sqlite | p1056 | 46.113 ms | 1.0017 | 1.0025 | 0.9992 | 0.10% |
| sqlite | p1584 | 46.263 ms | 1.0016 | 0.9990 | 1.0026 | 0.52% |
| sqlite | p2112 | 46.143 ms | 1.0009 | 1.0001 | 1.0008 | 0.34% |
| sqlite | p2640 | 46.148 ms | 1.0001 | 0.9998 | 1.0002 | 0.30% |
| sqlite | p3168 | 46.156 ms | 0.9996 | 1.0016 | 0.9980 | 0.18% |
| sqlite | p3696 | 46.188 ms | 1.0038 | 1.0018 | 1.0019 | 0.18% |
| sqlite | mean | | 1.0009 | 1.0009 | 1.0000 | |
| shell | p0 | 15.282 ms | 1.0020 | 1.0013 | 1.0007 | 0.27% |
| shell | p528 | 15.288 ms | 0.9987 | 1.0002 | 0.9985 | 0.23% |
| shell | p1056 | 15.265 ms | 1.0005 | 1.0015 | 0.9990 | 0.37% |
| shell | p1584 | 15.310 ms | 1.0049 | 1.0013 | 1.0036 | 0.18% |
| shell | p2112 | 15.280 ms | 1.0039 | 1.0003 | 1.0036 | 0.11% |
| shell | p2640 | 15.326 ms | 0.9971 | 0.9988 | 0.9983 | 0.28% |
| shell | p3168 | 15.313 ms | 1.0019 | 0.9986 | 1.0033 | 0.69% |
| shell | p3696 | 15.309 ms | 1.0029 | 0.9989 | 1.0041 | 0.07% |
| shell | mean | | 1.0015 | 1.0001 | 1.0014 | |
| lua | p0 | 66.401 ms | 0.9987 | 0.9993 | 0.9995 | 0.41% |
| lua | p528 | 66.448 ms | 0.9993 | 0.9994 | 1.0000 | 0.42% |
| lua | p1056 | 66.389 ms | 1.0009 | 1.0003 | 1.0005 | 0.29% |
| lua | p1584 | 66.479 ms | 1.0018 | 0.9989 | 1.0029 | 0.68% |
| lua | p2112 | 66.505 ms | 1.0008 | 0.9992 | 1.0016 | 0.22% |
| lua | p2640 | 66.394 ms | 1.0025 | 0.9988 | 1.0037 | 0.37% |
| lua | p3168 | 66.453 ms | 1.0019 | 1.0012 | 1.0007 | 0.40% |
| lua | p3696 | 66.365 ms | 1.0018 | 1.0002 | 1.0016 | 0.41% |
| lua | mean | | 1.0010 | 0.9997 | 1.0013 | |
| musl | p0 | 357.423 ms | 1.0004 | 0.9993 | 1.0011 | 0.85% |
| musl | p528 | 352.135 ms | 0.9546 | 0.9990 | 0.9555 | 0.34% |
| musl | p1056 | 357.770 ms | 0.9993 | 1.0019 | 0.9973 | 0.49% |
| musl | p1584 | 348.074 ms | 1.0009 | 0.9993 | 1.0016 | 0.62% |
| musl | p2112 | 355.584 ms | 1.0003 | 1.0021 | 0.9982 | 0.25% |
| musl | p2640 | 352.928 ms | 0.9560 | 0.9969 | 0.9590 | 0.48% |
| musl | p3168 | 357.306 ms | 0.9976 | 0.9986 | 0.9990 | 0.34% |
| musl | p3696 | 347.080 ms | 0.9988 | 0.9990 | 0.9998 | 0.74% |
| musl | mean | | 0.9885 | 0.9995 | 0.9889 | |

| Corpus | Instructions, base | head | change |
|---|---:|---:|---:|
| sqlite | 458,676,663 | 458,713,952 | +0.008% |
| shell | 140,697,411 | 140,698,387 | +0.001% |
| lua | 222,388,393 | 222,391,757 | +0.002% |
| musl | 325,080,090 | 325,089,667 | +0.003% |

## Run 1: on `main` `1ed25b4b2`

Main `1ed25b4b2` against `ffbacf41f` (branch `claude/wavefront-6006-bitfield-bounds`), for `buster-wf-cc` and for
`buster-wf-opt -O2`. None of the four corpora has such a bit-field, so all their objects are identical in both drivers
(1 + 1 + 33 + 1,336).

- **Host:** Ryzen 7 9700X (`benchpress`), under `exclusive.sh`, pinned to CPU 2.
- **Binaries:** both arms built there by `build.sh` with the staged clang 23.1.4, at the eight standard placements. Some
  functions moved between the arms, `wf_eval_expr` and `wf_lower_function_body_fast` of `buster-wf-opt` among them, so
  `--check-placements` reports mismatches (`run1/build.log`) and only the whole sweep speaks for the code.
- **Run:** `run1/start.sh`, which calls `run1/pair.sh`: `wf_bench --pair --copies 4`, arms base, head and base again (the A/A control),
  25 rounds, musl 9.
- **Headers:** `buster-wf-cc` reads the frozen set. `-O2` defines `__OPTIMIZE__`, whose glibc headers that set lacks, so
  `buster-wf-opt` reads the host's, in every arm.
- **Ratios:** `ratio.py cc` and `ratio.py opt`, from the raw samples: the means of the copies' after-itself medians.

**The 1% gate holds at every placement in both drivers.** The largest ratio is 1.0080 for `buster-wf-cc` (shell p3168, whose
base again reads 1.0043) and 1.0045 for `buster-wf-opt` (sqlite p1056).

### buster-wf-cc

| Corpus | Pad | base | head | base again | head to base again | base copies spread |
|---|---|---:|---:|---:|---:|---:|
| sqlite | p0 | 8.821 ms | 0.9977 | 0.9992 | 0.9985 | 0.38% |
| sqlite | p528 | 8.793 ms | 1.0017 | 1.0027 | 0.9990 | 0.36% |
| sqlite | p1056 | 8.819 ms | 0.9999 | 1.0013 | 0.9986 | 0.18% |
| sqlite | p1584 | 8.831 ms | 0.9969 | 1.0004 | 0.9965 | 0.47% |
| sqlite | p2112 | 8.800 ms | 0.9983 | 0.9982 | 1.0001 | 1.05% |
| sqlite | p2640 | 8.824 ms | 1.0016 | 1.0001 | 1.0015 | 0.41% |
| sqlite | p3168 | 8.817 ms | 1.0021 | 0.9988 | 1.0033 | 0.62% |
| sqlite | p3696 | 8.816 ms | 1.0033 | 1.0000 | 1.0033 | 0.49% |
| sqlite | mean | | 1.0002 | 1.0001 | 1.0001 | |
| shell | p0 | 3.260 ms | 1.0041 | 1.0016 | 1.0024 | 0.23% |
| shell | p528 | 3.263 ms | 1.0000 | 0.9993 | 1.0006 | 0.75% |
| shell | p1056 | 3.262 ms | 1.0048 | 1.0020 | 1.0028 | 0.14% |
| shell | p1584 | 3.261 ms | 1.0038 | 1.0043 | 0.9995 | 0.05% |
| shell | p2112 | 3.253 ms | 1.0050 | 1.0047 | 1.0003 | 0.28% |
| shell | p2640 | 3.270 ms | 1.0028 | 1.0029 | 0.9999 | 0.17% |
| shell | p3168 | 3.256 ms | 1.0080 | 1.0043 | 1.0037 | 0.14% |
| shell | p3696 | 3.260 ms | 1.0013 | 1.0018 | 0.9996 | 0.29% |
| shell | mean | | 1.0037 | 1.0026 | 1.0011 | |
| lua | p0 | 7.446 ms | 0.9968 | 1.0017 | 0.9951 | 0.39% |
| lua | p528 | 7.436 ms | 0.9977 | 0.9983 | 0.9994 | 0.45% |
| lua | p1056 | 7.470 ms | 0.9969 | 0.9990 | 0.9979 | 0.59% |
| lua | p1584 | 7.435 ms | 1.0001 | 1.0023 | 0.9978 | 0.20% |
| lua | p2112 | 7.410 ms | 1.0017 | 0.9996 | 1.0021 | 0.52% |
| lua | p2640 | 7.416 ms | 1.0054 | 1.0018 | 1.0037 | 0.08% |
| lua | p3168 | 7.439 ms | 1.0075 | 1.0001 | 1.0075 | 0.15% |
| lua | p3696 | 7.449 ms | 0.9986 | 1.0023 | 0.9963 | 0.16% |
| lua | mean | | 1.0006 | 1.0006 | 1.0000 | |
| musl | p0 | 24.996 ms | 0.9998 | 1.0011 | 0.9987 | 0.42% |
| musl | p528 | 24.861 ms | 1.0046 | 1.0036 | 1.0010 | 0.52% |
| musl | p1056 | 25.140 ms | 0.9985 | 1.0012 | 0.9973 | 0.40% |
| musl | p1584 | 24.995 ms | 1.0005 | 1.0026 | 0.9979 | 1.02% |
| musl | p2112 | 24.932 ms | 0.9986 | 0.9993 | 0.9994 | 0.59% |
| musl | p2640 | 24.963 ms | 1.0025 | 0.9985 | 1.0040 | 0.23% |
| musl | p3168 | 25.049 ms | 1.0066 | 1.0008 | 1.0058 | 0.34% |
| musl | p3696 | 24.985 ms | 1.0015 | 1.0008 | 1.0007 | 0.76% |
| musl | mean | | 1.0016 | 1.0010 | 1.0006 | |

| Corpus | Instructions, base | head | change |
|---|---:|---:|---:|
| sqlite | 102,572,557 | 102,624,770 | +0.051% |
| shell | 36,213,657 | 36,222,225 | +0.024% |
| lua | 85,285,186 | 85,339,884 | +0.064% |
| musl | 281,771,618 | 281,938,813 | +0.059% |

### buster-wf-opt -O2

| Corpus | Pad | base | head | base again | head to base again | base copies spread |
|---|---|---:|---:|---:|---:|---:|
| sqlite | p0 | 46.207 ms | 0.9959 | 0.9993 | 0.9965 | 0.13% |
| sqlite | p528 | 46.123 ms | 0.9971 | 0.9990 | 0.9981 | 0.34% |
| sqlite | p1056 | 46.048 ms | 1.0045 | 0.9998 | 1.0047 | 0.33% |
| sqlite | p1584 | 46.227 ms | 1.0005 | 0.9976 | 1.0030 | 0.66% |
| sqlite | p2112 | 46.245 ms | 0.9964 | 0.9994 | 0.9969 | 0.22% |
| sqlite | p2640 | 46.049 ms | 0.9965 | 1.0004 | 0.9960 | 0.26% |
| sqlite | p3168 | 46.098 ms | 1.0028 | 1.0000 | 1.0028 | 0.44% |
| sqlite | p3696 | 46.111 ms | 0.9996 | 0.9981 | 1.0015 | 0.54% |
| sqlite | mean | | 0.9991 | 0.9992 | 1.0000 | |
| shell | p0 | 15.351 ms | 0.9939 | 0.9986 | 0.9953 | 1.00% |
| shell | p528 | 15.286 ms | 0.9996 | 1.0007 | 0.9989 | 0.17% |
| shell | p1056 | 15.282 ms | 1.0033 | 1.0003 | 1.0030 | 0.29% |
| shell | p1584 | 15.292 ms | 1.0001 | 1.0018 | 0.9984 | 0.20% |
| shell | p2112 | 15.328 ms | 0.9987 | 1.0004 | 0.9984 | 0.22% |
| shell | p2640 | 15.271 ms | 0.9985 | 1.0011 | 0.9974 | 0.22% |
| shell | p3168 | 15.286 ms | 1.0013 | 0.9993 | 1.0020 | 0.31% |
| shell | p3696 | 15.271 ms | 1.0012 | 1.0001 | 1.0011 | 0.10% |
| shell | mean | | 0.9996 | 1.0003 | 0.9993 | |
| lua | p0 | 66.465 ms | 0.9973 | 1.0017 | 0.9957 | 0.25% |
| lua | p528 | 66.401 ms | 0.9999 | 1.0007 | 0.9992 | 0.32% |
| lua | p1056 | 66.524 ms | 1.0032 | 0.9983 | 1.0050 | 0.55% |
| lua | p1584 | 66.717 ms | 1.0004 | 1.0000 | 1.0005 | 0.40% |
| lua | p2112 | 66.629 ms | 0.9987 | 0.9990 | 0.9997 | 0.31% |
| lua | p2640 | 66.561 ms | 1.0013 | 1.0016 | 0.9997 | 0.67% |
| lua | p3168 | 66.274 ms | 1.0020 | 1.0007 | 1.0013 | 0.33% |
| lua | p3696 | 66.476 ms | 1.0025 | 1.0012 | 1.0014 | 0.71% |
| lua | mean | | 1.0007 | 1.0004 | 1.0003 | |
| musl | p0 | 1387.140 ms | 0.9980 | 0.9989 | 0.9990 | 0.13% |
| musl | p528 | 1391.103 ms | 0.9991 | 0.9972 | 1.0019 | 0.24% |
| musl | p1056 | 1389.716 ms | 1.0039 | 1.0019 | 1.0020 | 0.42% |
| musl | p1584 | 1392.981 ms | 0.9998 | 1.0001 | 0.9998 | 0.39% |
| musl | p2112 | 1396.257 ms | 0.9963 | 0.9994 | 0.9969 | 0.36% |
| musl | p2640 | 1394.740 ms | 0.9975 | 1.0002 | 0.9974 | 0.69% |
| musl | p3168 | 1390.868 ms | 1.0010 | 1.0003 | 1.0008 | 0.29% |
| musl | p3696 | 1392.495 ms | 0.9963 | 0.9987 | 0.9976 | 0.25% |
| musl | mean | | 0.9990 | 0.9996 | 0.9994 | |

| Corpus | Instructions, base | head | change |
|---|---:|---:|---:|
| sqlite | 458,180,185 | 458,217,718 | +0.008% |
| shell | 140,544,876 | 140,545,557 | +0.000% |
| lua | 222,159,725 | 222,162,973 | +0.001% |
| musl | 1,233,811,844 | 1,233,849,078 | +0.003% |
