# Wavefront `#5349`: Dense 2 MiB Memory Front for Small, Medium, and Batch Tiers (2026-12-27 / 2026-12-28)

Measurement record for [buster#5349](https://github.com/buster14a/buster/issues/5349) ([PR #6583](https://github.com/buster14a/buster/pull/6583)), building directly on [buster#6519's completed handoff](../wavefront-6519-member-buckets-2026-12-27/) and [#5673's whole-core kernel census](https://github.com/buster14a/buster/issues/5673).

- **Host**: AMD Ryzen 7 9700X 8-Core Processor (`benchpress`, Linux, CPU 2 pinned, `/sys/kernel/mm/transparent_hugepage/enabled = [always]`, `defrag = [madvise]`, exclusive lock `~/buster-fast-bench/exclusive.sh`).
- **Integrated PR head (exact-head qualification)**: `38fa374885a807824060707788827d5558e3b545` (tree `e06b2a04cf32561c62763957dcfc00efca2e2f6c`) over base `39a4d4c446a359cbac5834d936443cc18f957530` (tree `d48e1218fbbdc53bc620973ba89c81ec0fdb51d5`, post-#6564/#6506/#6533/#6603 M5 unwind). Both official 8-pad qualification sweeps (`buster-cc` 8-corpus and `buster-opt -O2` 5-corpus) ran directly on `38fa37488` with zero placement shims (`sweep-cc-38fa3748/`, `sweep-opt5-38fa3748/`).
- **Initial standalone qualification & PMU/4-pad census**: `42f64eb45c766b2b3f0fba34a2b9b69ed81080b2` (tree `43c1b75579308f3e7893eb46a1281394d8c598b0`) over `5160460ab17416493582f3a9b00ae73c2e239dc5` (tree `0f9199d029259374cc48bd3c98d416347e99dc1a`, `sweep-cc/`, `sweep-opt5/`); the 4-pad fresh-0C / dense-header / whole-core PMU census below was measured on its parent `cb91b8f5a19057ef37af36db645d8118810fea65` (tree `d06e062c41fde839d20d3d5c44efc5ac559b9ada`).
- **Constraints**: Strict `0C` — strictly single-threaded, cold fresh process per single-unit run, full C17 conformance, bit-for-bit identical `.o` outputs across every arm and workload, zero cache reuse, zero parallelism, and zero workloads regressing over `1%`.

## Integrated Exact-Head 8-Corpus 8-Pad `wf_bench --sweep` (`buster-cc`, `38fa37488` vs `39a4d4c44`, manifest `eea6e40d747b2d1b`)

**Verdict: PASS — Within the 1% gate: the slowest placement reads `1.0036`** (see [sweep-cc-38fa3748/report.txt](sweep-cc-38fa3748/report.txt), [sweep-cc-38fa3748/manifest](sweep-cc-38fa3748/manifest), and `sweep-cc-38fa3748/raw/`):

| Corpus | `p0` | `p528` | `p1056` | `p1584` | `p2112` | `p2640` | `p3168` | `p3696` | **Mean** | Slowest | `main-again` | Main spread |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| `sqlite3` | 1.0004 | 0.9994 | 0.9976 | 1.0011 | 1.0011 | 1.0016 | 1.0017 | 1.0032 | **1.0008** | 1.0032 | 1.0013 | 1.82% |
| `shell` | 1.0021 | 1.0036 | 0.9967 | 0.9978 | 0.9968 | 1.0016 | 0.9995 | 1.0010 | **0.9999** | 1.0036 | 1.0023 | 0.75% |
| `lua33` | 0.9856 | 0.9952 | 0.9734 | 0.9825 | 0.9769 | 0.9877 | 0.9844 | 0.9844 | **0.9838** | 0.9952 | 1.0017 | 0.61% |
| `musl1336` | 0.9849 | 0.9951 | 0.9834 | 0.9815 | 0.9843 | 0.9903 | 0.9891 | 0.9886 | **0.9872** | 0.9951 | 0.9991 | 0.50% |
| `ctest220` | 0.9859 | 0.9883 | 0.9860 | 0.9857 | 0.9823 | 0.9896 | 0.9864 | 0.9845 | **0.9861** | 0.9896 | 1.0071 | 1.71% |
| `raddbg` | 0.9993 | 0.9980 | 0.9970 | 1.0008 | 0.9945 | 0.9996 | 0.9970 | 1.0009 | **0.9984** | 1.0009 | 1.0011 | 0.79% |
| `radbin` | 0.9945 | 0.9977 | 0.9946 | 0.9921 | 0.9959 | 1.0001 | 0.9982 | 0.9951 | **0.9960** | 1.0001 | 1.0004 | 1.08% |
| `lnk` | 0.9973 | 1.0017 | 0.9984 | 0.9954 | 1.0002 | 0.9982 | 0.9987 | 0.9968 | **0.9984** | 1.0017 | 1.0009 | 0.68% |

## Integrated Exact-Head 5-Corpus 8-Pad `wf_bench --sweep` (`buster-opt -O2`, `38fa37488` vs `39a4d4c44`, manifest `8fed8ccd50ca963e`)

**Verdict: PASS — Within the 1% gate: the slowest placement reads `1.0028`** (see [sweep-opt5-38fa3748/report.txt](sweep-opt5-38fa3748/report.txt), [sweep-opt5-38fa3748/manifest](sweep-opt5-38fa3748/manifest), and `sweep-opt5-38fa3748/raw/`):

| Corpus | `p0` | `p528` | `p1056` | `p1584` | `p2112` | `p2640` | `p3168` | `p3696` | **Mean** | Slowest | `main-again` | Main spread |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| `sqlite3` | 0.9981 | 0.9989 | 0.9968 | 0.9971 | 1.0009 | 0.9997 | 0.9979 | 0.9979 | **0.9984** | 1.0009 | 0.9994 | 0.51% |
| `shell` | 0.9991 | 1.0012 | 0.9974 | 1.0028 | 1.0023 | 0.9985 | 0.9984 | 0.9973 | **0.9996** | 1.0028 | 0.9981 | 0.82% |
| `lua33` | 0.9889 | 0.9910 | 0.9924 | 0.9890 | 0.9916 | 0.9882 | 0.9862 | 0.9896 | **0.9896** | 0.9924 | 1.0004 | 0.61% |
| `musl1336` | 0.9860 | 0.9984 | 0.9978 | 0.9940 | 0.9822 | 0.9808 | 0.9834 | 0.9959 | **0.9898** | 0.9984 | 0.9992 | 0.89% |
| `ctest220` | 0.9973 | 0.9961 | 0.9937 | 0.9937 | 0.9867 | 0.9908 | 0.9908 | 0.9962 | **0.9931** | 0.9973 | 0.9997 | 2.09% |

## Bottom-Up Zen 5 Whole-Core Accounting (`cw_5349.sh`, pad 0, `5160460ab` -> `cb91b8f5a`)

All rows below are **measured** on the 9700X (`perf stat` + `perf record` call-graph bucketing, 1 process per compile for single units and 1 process per batch for native batches). Values are thousands of cycles (`kc/run`) and page faults (`flt/run`) per invocation; baseline `exit0` (200 runs, static empty process) measures `109.6 kc` (`user 5.2, kern 104.4, flt 3.4 | execve 44.3, fault 10.5, exit:mm 5.5`), setting the irreducible Linux process floor.

| Workload | Tier / Mode | Total kc (base -> head, Δ%) | User kc (Δ%, uinsn Δ%) | Kernel kc (Δ%) | Faults/run (Δ) | Key Kernel Bucket Deltas (kc/run) |
|---|---|---:|---:|---:|---:|---|
| `intx` | `SMALL` fresh (100u) | `390.9 -> 350.0` (**-10.48%**) | `51.8 -> 51.7` (`-0.14%`, `+3.19%`) | `339.1 -> 298.3` (**-12.06%**) | `79.0 -> 77.0` (`-2.0`) | `fault -8`, `exit:mm -9`, `mmap -5`, `madv -4` |
| `hello` | `MEDIUM` fresh (50u) | `1,519.8 -> 1,374.4` (**-9.56%**) | `605.6 -> 594.4` (`-1.85%`, `+0.21%`) | `914.2 -> 780.0` (**-14.68%**) | `112.7 -> 75.7` (`-37.0`) | `madv -70`, `fault -46`, `exit:mm -21`, `execve -11` |
| `lvm.c` | `MED_DENSE` fresh (15u) | `9,941.4 -> 9,357.4` (**-5.87%**) | `7,674.0 -> 7,512.5` (`-2.10%`, `+0.01%`) | `2,267.4 -> 1,844.9` (**-18.63%**) | `383.0 -> 111.8` (`-271.2`) | `fault -326`, `madv -52`, `exit:mm -46`, `execve -19` |
| `dense_hdr` | `MEDIUM` 189 KiB hdr (15u) | `1,693.6 -> 1,553.0` (**-8.30%**) | `823.4 -> 784.2` (`-4.77%`, `+0.54%`) | `870.2 -> 768.8` (**-11.65%**) | `291.3 -> 218.1` (`-73.2`) | `exit:mm -30`, `pmadv -21`, `execve -15`, `madv -11` |
| `dense_msat` | `MEDIUM` 42K fields (15u) | `31,571.8 -> 31,666.1` (`+0.30%`) | `27,815.0 -> 27,960.9` (`+0.52%`, `+0.50%`) | `3,756.7 -> 3,705.3` (`-1.37%`) | `1,871.3 -> 1,827.7` (`-43.6`) | `madv -44`, `pmadv -34`, `exit:mm -25` |
| `lua_batch` | `BATCH` 33u (5r) | `42,293.0 -> 41,569.9` (**-1.71%**) | `38,233.8 -> 38,023.0` (`-0.55%`, `+0.23%`) | `4,059.3 -> 3,546.9` (**-12.62%**) | `525.6 -> 298.6` (`-227.0`) | `fault -338`, `madv -63`, `exit:mm -57`, `execve -39` |
| `ctest_batch` | `BATCH` 220u (10r) | `13,662.9 -> 13,470.4` (**-1.41%**) | `9,640.6 -> 9,601.2` (`-0.41%`, `+0.22%`) | `4,022.3 -> 3,869.2` (**-3.80%**) | `353.1 -> 291.0` (`-62.1`) | `fault -219`, `exit:mm -45`, `execve -44`, `mmap -17` |
| `musl_batch` | `BATCH` 1,336u (3r) | `140,448.3 -> 139,037.2` (**-1.00%**) | `112,853.6 -> 112,153.0` (`-0.62%`, `+0.29%`) | `27,594.7 -> 26,884.2` (**-2.57%**) | `714.0 -> 426.3` (`-287.7`) | `fault -673`, `mmap -125`, `exit:mm -68` |

See [whole_core_final.tsv](whole_core_final.tsv) and [kernel_buckets_final.tsv](kernel_buckets_final.tsv) (and raw PMU logs in `cw-base-final/` and `cw-head-final/`).

## Isolated Lever Screening (`S1a`, `S2`) and Architectural Findings

Before bundling or running broad sweeps, each lever was isolated on Lua (`lvm.c`, `lua_fresh`), dense headers (`dense_msat`, `dense_hdr`), tiny/medium units (`intx`, `hello`, `ctest_fresh`), and native batches across pads `0` and `528` (see [levers.tsv](levers.tsv) and `raw-screen/`):

| Lever | Mechanism | Isolated 2-pad Δ (`pad0 / pad528`) | Decision & Root Cause |
|---|---|---|---|
| `L1` | Skip `hot_slab` on `SMALL_UNIT`, pack compact tables into 256 KiB 4 KiB `small_s` | `intx -6.24% / -5.83%`, `ctest_fresh -3.47% / -3.00%` | **KEPT** — saves `hot_slab` `mmap`/`madvise` and page faults with 0 KiB RSS growth |
| `L1H` | Put `SMALL_UNIT` on a 2 MiB THP | `ctest_fresh -8.71% / -8.93%`, **`intx +3.92% / +4.75%` (+850 KiB RSS)** | **REJECTED** — clearing one 2 MiB THP (~78 kc) exceeds ~34 4 KiB faults (~60 kc) on tiny units |
| `L2` | Compact growable `members` (1K sets), `l2_idents` (512 sets), `label_off` (4K), `t1_long` (512) | `hello -4.59% / -5.01%`, `lua_fresh -2.42% / -1.80%`, **`dense_msat +1.69% / +1.90%`** | **KEPT AFTER FIX** — hoisting `wf_member_grow_cold` out of `wf_member_hash_insert_cold` (which inflated it from 82 to 128 insns with 6 callee-saved spills) + backing grown `members` with a 2 MiB THP eliminated the `dense_msat` loss (`+0.08%` median, `-194` faults) |
| `L2B` | Raised `MEDIUM`/`MED_DENSE` caps inside freed THP room + `MD` `work_slab` packing (keeping untouched `lazy_saved_locals` on `slab`) | `lvm -5.92% / -4.75%`, `dense_hdr -5.16% / -5.33%`, `lua_fresh -5.94% / -5.44%` | **KEPT** — eliminates `ident`/`macro`/`pp_*` growth copies and faults on Lua and dense headers |
| `L3` -> `WfStaticFront` | Move 151 KiB `WfDepBuf` out of `WfEngine` (`558.9 -> 407.9 KiB`, lazy alloc) + share 2 MiB THP across `WfEngine`, compact tables, and headers | `hello -10.47% / -10.24%`, `dense_hdr -8.44% / -8.09%`, `lua_fresh -6.77% / -6.41%` | **KEPT AS `WfStaticFront`** — dynamic `WfEngine**` allocation broke LLVM IPSCCP RIP-relative `&eng` constants (`+0.5%` to `+1.7%` user insns). Static 2 MiB-aligned `WfStaticFront` restores 10,483 RIP-relative references, with `wf_cc_nohuge_bss` scanning `auxv` (`AT_PHDR`/`AT_PHNUM`) to mark `.bss` `MADV_NOHUGEPAGE` before first write on `THP=always` hosts |
| `L4` | Dense THP-backed bump-allocated `WfHdrReplayPool` + compact growable sub-arrays + lazy `dep_files` | `lua_batch -1.13% / -0.95%`, `ctest_batch -0.78% / -0.38%`, `musl_batch -0.74% / -0.33%` | **KEPT** — replaces 14 separate 4 KiB demand-paged mappings with 1 THP (`-187` to `-453` faults, `-0.3` to `-1.2 MiB` RSS) |

## Final-Head 4-Pad Fresh-0C, Dense-Header, and Native-Batch Verification (`cb91b8f5a` vs `5160460ab`)

Measured with `screen5349` on CPU 2 across 4 code placements (`p0, p528, p1584, p3168`), 4 balanced Latin-square + mirror rounds, 2 private `/dev/shm` copies per arm, and full-byte `.o` parity verified on every workload (see [final_4pad.tsv](final_4pad.tsv) and `raw-final/`):

| Workload | Base med (ms) | Head med (ms) | `p0` | `p528` | `p1584` | `p3168` | **4-pad median** | Faults Δ (`p0`) | Peak RSS (`p0`) |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| `musl_fresh` (1,336 cold) | 339.002 | 300.136 | -11.81% | -11.26% | -11.00% | -11.46% | **-11.36%** (`1.129×`) | `-108,289` (-43.2%) | `11984K -> 11980K` |
| `hello` (32 cold) | 4.290 | 3.826 | -9.80% | -10.16% | -15.98% | -11.18% | **-10.67%** | `-1,440` (-46.8%) | `3768K -> 3460K` |
| `ctest_fresh` (220 cold) | 34.328 | 31.186 | -9.87% | -9.96% | -8.57% | -9.36% | **-9.61%** | `-6,428` (-20.9%) | `6020K -> 5720K` |
| `dense_hdr` (189 KiB hdr, 10 cold) | 2.278 | 2.080 | -9.50% | -9.44% | -8.60% | -7.59% | **-9.02%** | `-632` (-24.7%) | `4284K -> 4104K` |
| `intx` (32 cold) | 2.113 | 1.949 | -9.56% | -8.05% | -7.99% | -5.82% | **-8.02%** | `-64` (-2.5%) | `1868K -> 1868K` |
| `lua_fresh` (33 cold) | 27.134 | 25.281 | -6.88% | -6.85% | -6.83% | -6.81% | **-6.84%** | `-5,275` (-49.5%) | `7088K -> 6076K` |
| `lvm.c` (5 cold) | 7.098 | 6.657 | -5.88% | -6.78% | -6.08% | -6.42% | **-6.25%** | `-1,104` (-54.7%) | `7088K -> 6076K` |
| `dense_msat` (42K fields, 2 cold) | 11.336 | 11.348 | +0.12% | +0.05% | +0.39% | -0.13% | **+0.08%** | `-194` (-5.0%) | `10936K -> 12628K` |
| `musl_batch` (1,336u) | 25.230 | 24.733 | -1.60% | -1.37% | -2.20% | -2.17% | **-1.89%** | `-284` (-39.0%) | `32648K -> 31404K` |
| `lua_batch` (33u) | 15.095 | 14.846 | -1.38% | -1.21% | -2.02% | -1.73% | **-1.55%** | `-453` (-44.1%) | `15296K -> 14384K` |
| `ctest_batch` (220u) | 7.269 | 7.201 | -1.69% | -0.73% | -0.92% | -1.29% | **-1.10%** | `-187` (-17.7%) | `14756K -> 14480K` |

Comparison with [#6519's combined `cf` arm](../wavefront-6519-member-buckets-2026-12-27/):
- `musl_fresh`: **-11.36%** (`-108,289` faults) vs `#6519`'s `-5.0%` (`-47,708` faults) — more than `2×` the speedup and fault reduction.
- `lua_fresh`: **-6.84%** (`-5,275` faults) vs `#6519`'s `-0.34%` regression.
- `ctest_fresh`: **-9.61%** vs `#6519`'s `-5.05%`.
- `dense_msat`: **+0.08%** (`-194` faults) vs `#6519`'s `-1.5%` regression (`+197` faults).
- Native batches: **-1.10% to -1.89%** vs `#6519`'s `-0.19%` regression.

## Official 8-Corpus 8-Pad `wf_bench --sweep` (`buster-cc`, `42f64eb45` vs `5160460ab`, manifest `967e4e8caac4b3cd`)

**Verdict: PASS — Within the 1% gate: the slowest placement reads `1.0032`** (see [sweep-cc/report.txt](sweep-cc/report.txt), [sweep-cc/manifest](sweep-cc/manifest), and `sweep-cc/raw/`):

| Corpus | `p0` | `p528` | `p1056` | `p1584` | `p2112` | `p2640` | `p3168` | `p3696` | **Mean** | Slowest | `main-again` | Main spread |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| `sqlite3` | 0.9983 | 0.9998 | 1.0019 | 0.9995 | 0.9990 | 1.0021 | 1.0027 | 1.0032 | **1.0008** | 1.0032 | 0.9991 | 1.66% |
| `shell` | 1.0014 | 0.9950 | 1.0001 | 0.9993 | 0.9974 | 1.0006 | 0.9982 | 1.0012 | **0.9992** | 1.0014 | 1.0010 | 1.22% |
| `lua33` | 0.9856 | 0.9784 | 0.9866 | 0.9817 | 0.9771 | 0.9843 | 0.9780 | 0.9819 | **0.9817** | 0.9866 | 1.0007 | 0.60% |
| `musl1336` | 0.9863 | 0.9805 | 0.9864 | 0.9819 | 0.9841 | 0.9878 | 0.9791 | 0.9883 | **0.9843** | 0.9883 | 0.9981 | 0.97% |
| `ctest220` | 0.9857 | 0.9844 | 0.9876 | 0.9903 | 0.9859 | 0.9921 | 0.9867 | 0.9837 | **0.9870** | 0.9921 | 1.0074 | 2.31% |
| `raddbg` | 0.9992 | 1.0009 | 0.9924 | 1.0018 | 0.9996 | 1.0007 | 0.9995 | 1.0028 | **0.9996** | 1.0028 | 0.9973 | 2.55% |
| `radbin` | 0.9955 | 0.9965 | 0.9951 | 0.9964 | 0.9953 | 0.9963 | 0.9955 | 0.9944 | **0.9956** | 0.9965 | 1.0008 | 1.52% |
| `lnk` | 0.9923 | 0.9918 | 0.9960 | 0.9961 | 0.9968 | 0.9976 | 0.9977 | 0.9949 | **0.9954** | 0.9977 | 0.9983 | 1.65% |

## Official 5-Corpus 8-Pad `wf_bench --sweep` (`buster-opt -O2`, `42f64eb45` vs `5160460ab`, manifest `12d8a67ee87b9d8a`)

**Verdict: PASS — Within the 1% gate: the slowest placement reads `1.0061`** (see [sweep-opt5/report.txt](sweep-opt5/report.txt), [sweep-opt5/manifest](sweep-opt5/manifest), and `sweep-opt5/raw/`):

| Corpus | `p0` | `p528` | `p1056` | `p1584` | `p2112` | `p2640` | `p3168` | `p3696` | **Mean** | Slowest | `main-again` | Main spread | `p0` Faults Δ | `p0` RSS Δ |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| `sqlite3` | 1.0038 | 1.0003 | 1.0029 | 0.9998 | 0.9991 | 1.0009 | 0.9992 | 0.9969 | **1.0004** | 1.0038 | 1.0002 | 0.35% | `+1` | `+128 KiB` |
| `shell` | 1.0020 | 0.9988 | 1.0061 | 1.0052 | 0.9997 | 0.9995 | 0.9975 | 0.9990 | **1.0010** | 1.0061 | 0.9995 | 0.73% | `+2` | `+128 KiB` |
| `lua33` | 0.9861 | 0.9889 | 0.9937 | 0.9867 | 0.9870 | 0.9896 | 0.9897 | 0.9901 | **0.9890** | 0.9937 | 1.0020 | 1.51% | `-229` | `-840 KiB` |
| `musl1336` | 0.9943 | 0.9881 | 1.0046 | 1.0031 | 0.9884 | 1.0025 | 0.9919 | 0.9998 | **0.9966** | 1.0046 | 1.0001 | 1.33% | `-278` | `-1,282 KiB` |
| `ctest220` | 0.9912 | 0.9858 | 0.9986 | 0.9946 | 0.9925 | 0.9953 | 0.9971 | 0.9970 | **0.9940** | 0.9986 | 1.0019 | 1.47% | `-64` | `-264 KiB` |

### `buster-opt` Root Cause Resolved in `42f64eb45`

An initial `buster-opt -O2` sweep on `cb91b8f5a` failed the 1% gate at `p3696` on `musl1336` (`1.0120`, `+237` faults, `+2,920 KiB` RSS) and `ctest220` (`1.0120`, `-65` faults, `+1,720 KiB` RSS) despite `buster-cc` passing cleanly (`1.0056`). Comparing `benchpress` (`THP=always`) against `[madvise]` RSS deltas and `strace -e mmap,madvise` isolated three concrete causes fixed in `42f64eb45`:
1. **`WfInitNotes` (`64.25 MiB`, `src/buster/compiler/lower.c:wf_init_note`) omitted `MADV_NOHUGEPAGE`**: because our 2 MiB-aligned `WfHdrReplayPool` (`194 MiB`) left the top-down `mmap` boundary 2 MiB-aligned in `buster-opt` (where `pre_pool`'s `5 MiB` mapping is not interposed), `WfInitNotes` landed at `2 MiB - 256 KiB`, placing `at[0]` (`+256 KiB`) dead on a 2 MiB boundary and triggering a `+2,048 KiB` THP promotion on the first designated initializer note.
2. **Missing `eng.batch_large` in `src/buster/app/opt.c`**: unlike `app/cc.c`, `buster-opt` never set `eng.batch_large = in_count >= BUSTER_WF_BATCH_MIN_UNITS`, so `musl1336` initialized `WfHdrReplayPool` with `lg=0` caps and spilled `2.15 MiB` (`+236` 4 KiB faults) past the 4 MiB THP window via 6 bump-arena reallocations.
3. **`wf_encode_flush` ZMM spill bloat (`src/buster/compiler/encode.c`)**: hoisting the `eng->label_count > eng->label_off_cap` check into `wf_encode_flush`'s prologue restored `const` qualifiers inside the 16-wide AVX-512 loop, recovering `330 B` (`3955 -> 3625 B`) and turning `radbin` (`0.9956`, 8/8 faster) and `lnk` (`0.9954`, 8/8 faster) into wins in `buster-cc` as well.

