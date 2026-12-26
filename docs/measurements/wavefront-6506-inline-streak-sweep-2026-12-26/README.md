# Wavefront `FILE_SCOPE` inline-streak prefix cache and decl-phrase fast path (`#6506`)

9700X measurements for commit `f59c356adbff4aa68b3be6a8e70e571513e88b17` over its merge base `05bdbfe16309204145b2e7e1260610dcf29bdbab` (`buster14a/buster`, part of `#6506`), following the pre-implementation `FILE_SCOPE` census in [`wavefront-6506-filescope-census-2026-12-26`](../wavefront-6506-filescope-census-2026-12-26).

- **Host:** AMD Ryzen 7 9700X 8-Core Processor (`benchpress`, pinned to CPU 2, SMT sibling offline, CI Clang 23.1.4).
- **Object byte-identity (`wf_gates --only build,objcheck --arch znver5 --parent-cc ... --parent-opt ...`):** 1,837/1,837 objects at `-O0` (`buster-wf-cc`) and 1,837/1,837 objects at `-O2` (`buster-wf-opt`) are byte-for-byte identical between `05bdbfe16` and `f59c356ad` (all 8 corpora + `shapes`, `values`, `values_c17`, `luac`).
- **Gates:** Full `wf_gates` (`--except opt,san` and `--only build,opt,san` on `znver5`, plus `--only build,ctest --arch v3 --linker clang` verifying the AVX2 `v3` ISA check) passed on `f59c356ad`.

## 1. Official 8×8 `wf_bench --sweep`: `buster-wf-cc` (`cef22aa1f9fd8142`)

`buster-wf-cc`, head `f59c356ad` over its base `05bdbfe16` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `cef22aa1f9fd8142`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds unless marked. Short runs bound the full ratio below 1.0075 and within 0.50 percentage points of the estimate. Controls and spreads use the observed rounds only.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 1.0034 (15 rounds) | 1.0004 (15 rounds) | 0.9993 (15 rounds) | 1.0070 | 1.0008 (15 rounds) | 0.9992 (15 rounds) | 1.0016 (15 rounds) | 1.0018 (15 rounds) | **1.0017** | 1.0070 | 1.0005 | 0.44% |
| shell | 1.0002 (17 rounds) | 0.9979 (17 rounds) | 1.0010 (17 rounds) | 1.0014 (15 rounds) | 0.9987 (17 rounds) | 0.9992 (17 rounds) | 1.0018 (19 rounds) | 1.0004 (17 rounds) | **1.0001** | 1.0018 | 1.0023 | 0.52% |
| lua33 | 0.9984 (15 rounds) | 0.9954 (17 rounds) | 0.9898 (15 rounds) | 0.9917 (15 rounds) | 0.9987 (15 rounds) | 0.9934 (17 rounds) | 0.9893 (15 rounds) | 0.9967 (15 rounds) | **0.9942** | 0.9987 | 0.9992 | 0.94% |
| musl1336 | 0.9881 (15 rounds) | 0.9914 (15 rounds) | 0.9932 (15 rounds) | 0.9947 (15 rounds) | 0.9949 (15 rounds) | 0.9922 (15 rounds) | 0.9945 (15 rounds) | 0.9936 (15 rounds) | **0.9928** | 0.9949 | 1.0000 | 0.91% |
| ctest220 | 0.9913 (17 rounds) | 1.0079 | 0.9958 (17 rounds) | 0.9982 (19 rounds) | 0.9997 (21 rounds) | 0.9984 (19 rounds) | 1.0005 (15 rounds) | 0.9903 (23 rounds) | **0.9978** | 1.0079 | 1.0061 | 2.85% |
| raddbg | 0.9901 (15 rounds) | 0.9921 (15 rounds) | 0.9947 (15 rounds) | 0.9940 (15 rounds) | 0.9961 (17 rounds) | 0.9970 (17 rounds) | 0.9963 (15 rounds) | 0.9951 (15 rounds) | **0.9944** | 0.9970 | 1.0005 | 1.11% |
| radbin | 0.9914 (21 rounds) | 0.9891 (23 rounds) | 0.9908 (21 rounds) | 0.9971 (23 rounds) | 0.9931 (21 rounds) | 0.9892 (21 rounds) | 0.9946 (23 rounds) | 0.9942 (21 rounds) | **0.9925** | 0.9971 | 0.9993 | 0.70% |
| lnk | 0.9890 (21 rounds) | 0.9928 (19 rounds) | 0.9903 (19 rounds) | 0.9959 (21 rounds) | 0.9966 (21 rounds) | 0.9936 (21 rounds) | 0.9875 (21 rounds) | 0.9966 (21 rounds) | **0.9928** | 0.9966 | 0.9999 | 2.32% |

Within the 1% gate: the slowest placement reads `1.0079` (exit `0`, zero retests). Files: [`cc/`](cc/).

## 2. Official 8×8 `wf_bench --sweep`: `buster-wf-opt -O2` (`e363237277d9faaf`)

`buster-wf-opt -O2`, head `f59c356ad` over its base `05bdbfe16` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `e363237277d9faaf`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds unless marked. Short runs bound the full ratio below 1.0075 and within 0.50 percentage points of the estimate. Controls and spreads use the observed rounds only.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 1.0013 (15 rounds) | 1.0040 (17 rounds) | 1.0002 (15 rounds) | 0.9989 (15 rounds) | 1.0013 (17 rounds) | 0.9982 (15 rounds) | 0.9964 (15 rounds) | 0.9985 (15 rounds) | **0.9999** | 1.0040 | 1.0014 | 0.98% |
| shell | 0.9998 (17 rounds) | 1.0006 (15 rounds) | 0.9978 (15 rounds) | 0.9989 (15 rounds) | 1.0007 (19 rounds) | 0.9981 (15 rounds) | 0.9985 (17 rounds) | 0.9973 (15 rounds) | **0.9990** | 1.0007 | 1.0010 | 0.80% |
| lua33 | 0.9986 (15 rounds) | 0.9986 (15 rounds) | 1.0010 (13 rounds) | 1.0027 (15 rounds) | 0.9988 (17 rounds) | 0.9929 (15 rounds) | 0.9968 (15 rounds) | 1.0018 (15 rounds) | **0.9989** | 1.0027 | 1.0024 | 1.73% |
| musl1336 | 0.9989 (17 rounds) | 1.0007 (15 rounds) | 1.0009 (15 rounds) | 1.0083 | 1.0021 (19 rounds) | 1.0017 (first 1.0101) | 0.9968 (17 rounds) | 1.0069 (23 rounds) | **1.0020** | 1.0083 | 0.9997 | 1.16% |
| ctest220 | 0.9946 (17 rounds) | 1.0016 (17 rounds) | 0.9976 (19 rounds) | 1.0044 (21 rounds) | 0.9923 (19 rounds) | 0.9830 (19 rounds) | 1.0015 (19 rounds) | 1.0033 (17 rounds) | **0.9973** | 1.0044 | 0.9990 | 0.90% |
| raddbg | 1.0010 (17 rounds) | 1.0004 (15 rounds) | 0.9983 (13 rounds) | 0.9988 (17 rounds) | 0.9955 (15 rounds) | 0.9991 (17 rounds) | 1.0018 (15 rounds) | 0.9987 (13 rounds) | **0.9992** | 1.0018 | 1.0010 | 0.58% |
| radbin | 0.9981 (15 rounds) | 1.0017 (15 rounds) | 0.9989 (17 rounds) | 0.9981 (19 rounds) | 0.9990 (15 rounds) | 0.9998 (19 rounds) | 0.9964 (19 rounds) | 0.9988 (17 rounds) | **0.9988** | 1.0017 | 0.9995 | 0.65% |
| lnk | 1.0005 (15 rounds) | 1.0008 (15 rounds) | 1.0030 (15 rounds) | 0.9954 (15 rounds) | 0.9975 (15 rounds) | 1.0011 (15 rounds) | 0.9977 (15 rounds) | 0.9956 (15 rounds) | **0.9990** | 1.0030 | 0.9998 | 0.49% |

Timed again with twice the copies: `musl1336` at `p2640` read `1.0017` (`main again` `1.0024`, spread `1.08%`).
Within the 1% gate: the slowest placement reads `1.0083` (exit `0`). Files: [`opt/`](opt/).

## 3. Non-multiplexed `--perf-stages 5` (`FILE_SCOPE` stage) and Peak RSS (`ru_maxrss`)

Collected on CPU 2 (`100.00%` counter running share on every stage; full log in [`perf_stages/perf_stages_and_rss.txt`](perf_stages/perf_stages_and_rss.txt)):

| unit | `FILE_SCOPE` cycles (base → head) | Δ cycles | `FILE_SCOPE` insns (base → head) | `FILE_SCOPE` L1D loads | `FILE_SCOPE` `BE_STAL` | `cc` peak RSS Δ | `opt` peak RSS Δ |
| --- | --- | --- | --- | --- | --- | --- | --- |
| `radbin` | `4.696 M → 4.230 M` | **-9.92%** (`-466 K`) | `16.140 M → 14.647 M` (`-1.49 M`) | `6.436 M → 5.890 M` | `9.217 M → 7.307 M` (`-20.7%`) | **`-8,340 KiB`** | **`-6,460 KiB`** |
| `lnk` | `4.844 M → 4.498 M` | **-7.14%** (`-346 K`) | `16.128 M → 14.640 M` (`-1.49 M`) | `6.500 M → 5.960 M` | `8.788 M → 7.073 M` (`-19.5%`) | `+152 KiB` | `+156 KiB` |
| `raddbg` | `18.478 M → 18.015 M` | **-2.51%** (`-463 K`) | `77.220 M → 75.743 M` (`-1.48 M`) | `25.827 M → 25.275 M` | `38.866 M → 37.283 M` (`-4.1%`) | **`-1,888 KiB`** | `-92 KiB` |
| `shell` | `0.876 M → 0.860 M` | **-1.83%** (`-16 K`) | `2.261 M → 2.259 M` | `0.987 M → 0.976 M` | `1.127 M → 1.041 M` (`-7.6%`) | `+152 KiB` | `-696 KiB` |
| `sqlite3` | `2.220 M → 2.221 M` | `+0.05%` (flat) | `6.110 M → 6.122 M` | `2.526 M → 2.505 M` | `2.932 M → 2.783 M` (`-5.1%`) | `-576 KiB` | `-404 KiB` |

## 4. Falsified alternative (dropped before PR)

An exploratory arm (`S2B`) that deferred parameter parsing on plain `static` function definitions in unity units cut `FILE_SCOPE` slightly on `radbin`/`lnk`, but regressed `FUNC_BODY` heavily (`raddbg` `+2.75%` total, `FUNC_BODY` `+1.36 M` cycles / `+15.7 K` bmiss; `lnk` `+1.9%` total; net regression even on `radbin`) because called static functions double-parsed their parameter lists at call-site materialization and deferred emission and flushed extra tiles. It was discarded.
