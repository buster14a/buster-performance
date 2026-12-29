# B2 compile-time item 3 of #5620: 9700X kernel PMU and `-O2` measurements (2026-12-29)

Measured on the Ryzen 7 9700X (`benchpress`, Zen 5) for [buster#5620](https://github.com/buster14a/buster/issues/5620)
(compile-time item 3). All timed builds were compiled with pinned Clang 23.1.4 + LLD using
`BUSTER_HOST_ARCH=znver5 ./build.sh print-host-flags` (`-march=x86-64-v4 -maes -mgfni -mvaes -mavx512vbmi
-mavx512vbmi2 -mavx512vpopcntdq -mavx512bitalg -mavx512vnni -mtune=znver5`), strictly single-threaded (`0C`),
under `~/buster-fast-bench/exclusive.sh` per hold.

## Summary & Decision

| Arm | Change | Decision | Measured effect on Ryzen 7 9700X |
|---|---|---|---|
| **K5** | Reverse 128-bit scan & suffix remap for single-write blocks (`hw_count == 1`) in K-Match | **Accept** | `match` (3-pad median): `sqlite3` **−4.02% cyc** (−6.54% bmiss), `raddbg` **−3.56% cyc** (−5.02% bmiss), `lvm` **−3.22% cyc** |
| **W9** (stock) | Wide-home push solver (`> 64` homes) with `BUSTER_B2_NOINLINE` and branchy `todo` | **Reject** | `live` (`sqlite3`): **+0.05% cyc** at p0, **+2.63% bmiss**, **+4.20% L1I misses**, **+9.18% Op-Cache misses** (6.5 KiB inserted in hot `.text`) |
| **W9O** | W9 moved to `.text.unlikely.` (`BUSTER_B2_OUTLINE`), `BUSTER_B2_NOVEC`, branchless `keep`/`todo`/backedge filter, hoisted first vector | **Accept** | `live` (3-pad median): `raddbg` **−11.88% cyc** (−53.9% L1I, −18.3% L1D fills), `sqlite3` **−0.92% cyc** (−25.9% L1I, −0.53% bmiss), `lvm` **−4.17% cyc** |
| **W9B** | `W9O` with conditional `if (changed != 0u)` around `todo` update | **Reject** | `live` (p0 vs `W9O`): slower on `raddbg` (+0.34% cyc, +5,217 bmiss) and `sqlite3` (+0.21% cyc, +1,952 bmiss); only faster on tiny `lvm` |
| **L** | In-place `b_gen`/`s_gen` liveness rows | **Reject** | `live` (p0): `sqlite3` −0.01% cyc (−0.06% insns), `raddbg` −0.39% (inside copy spread) — noise |
| **X** | Point `WfOptSoAFunc.aux` directly at `fn->aux` (`32*pad -> 16*pad`, drop aux transpose) | **Accept** | On top of `WKO`: B2 `all` (p0) **−3.76% cyc** on `raddbg`, **−0.55%** on `sqlite3`, **−1.00%** on `lvm`; end-to-end `buster-opt -O2` **−0.61%..−0.66%** across all 16/16 copies |
| **WKOX** (`W9O+K5+X`) | Combined landing set on branch `agy/5620-b2-compile-time` | **Land** | B2 `all` (3-pad median): `raddbg` **−8.80% cyc** (−5.55% insns, −6.93% L1D fills), `sqlite3` **−3.36% cyc** (−17.91% L2D misses), `lvm` **−3.93% cyc**; `buster-opt -O2` **−2.3%..−2.6%** (`raddbg`) and **−1.5%..−2.2%** (`sqlite3`) |

All accepted arms produce **byte-exact identical** `.live`, `.vm`, `.mop`, `.enc` outputs across all three
fresh WFIRBIN1 v5 captures and **byte-exact identical** `buster-opt -O2` ELF objects on `sqlite3`, `shell`,
`lvm`, and `raddbg`.

## Baseline & Inputs

- Experiment base commit: `16204456` (branch rebased cleanly onto `87ff319c6`, HEAD `3bd20334a`; no B2 files changed between `16204456` and `87ff319c6`).
- Fresh WFIRBIN1 v5 captures dumped from `16204456` (`census/dumps.sha256`):
  - `raddbg.wfir`: 3,455 / 3,455 functions, 958,438 IR insts, SHA-256 `1acfbc25c14eaff17c2d15c330c00ecc7853702cb1ecbf9bdef897267de1ddd3`
  - `sqlite3.wfir`: 2,544 / 2,544 functions, 266,948 IR insts, SHA-256 `e7b901721bffc113ceedd83d1b6d26d2e67b4a28a297f600ce75cd142a79f3ef`
  - `lvm.wfir`: 32 / 32 functions, 16,475 IR insts, SHA-256 `2dfa6ebc9043027785ccf0c0962041c568ea613db73ddc4c80b1b27c53474bd8`
- Pinned `wavefront-inputs` corpus hashes (`wf_bench --corpora`): `sqlite3` `14a3058d7a4e2831`, `raddbg` `d2f96b15e8485a8f` (`MANIFESTS.sha256` `391e729af6587355050881752558e790299cfe638c7dc7803bd028a8535ebcbd`).

## Work-Count Census

Measured on the three fresh dumps:
- **W9 / W9O wide-home visits** (`home_count > 64`): **122,103 → 19,923 (−83.68%)**
  - `raddbg`: 113,728 → 16,433 (−85.55%), woken home writes identical (6,182)
  - `sqlite3`: 6,786 → 2,645 (−61.02%), woken home writes identical (1,246)
  - `lvm`: 1,589 → 845 (−46.82%), woken home writes identical (568)
- **K5 single-write blocks (`hw_count == 1`) and discovery + remap rows:**
  - `raddbg`: 83.2% single-write blocks; rows 279,336 → 83,684 (−70.04%)
  - `sqlite3`: 80.9% single-write blocks; rows 108,624 → 46,761 (−56.95%)
  - `lvm`: 75.4% single-write blocks; rows 6,050 → 2,623 (−56.64%)

## Kernel PMU Measurements (`pairs.c` on CPU 2, 4 rounds × 2 copies per pad)

Full parsed table in `pmu/summary.txt` (positive `saved` = faster / fewer events in test arm; `aa_b`/`aa_t` are
same-arm copy spreads).

### 1. Single-Stage Arms (`core` group, 3-pad median across pads 0, 512, 1024 except 1-pad screening arms)

| Pair | Kernel | Pads | Corpus | Base cycles | Test cycles | Saved cycles (%) | Saved insns (%) | Saved bmiss (%) |
|---|---|---|---|---:|---:|---:|---:|---:|
| `BASE` vs `K5` | `match` | 0, 512, 1024 | `sqlite3` | 31,956,444 | 30,651,155 | **+1,284,465 (+4.02%)** | +1,777,563 (+2.62%) | +32,253 (+6.54%) |
| `BASE` vs `K5` | `match` | 0, 512, 1024 | `raddbg` | 95,491,390 | 92,072,663 | **+3,403,931 (+3.56%)** | +5,208,217 (+2.26%) | +49,495 (+5.02%) |
| `BASE` vs `K5` | `match` | 0, 512, 1024 | `lvm` | 722,008 | 700,656 | **+23,275 (+3.22%)** | +94,816 (+3.22%) | +33 (+2.05%) |
| `BASE` vs `L` | `live` | 0 | `sqlite3` | 15,635,014 | 15,633,362 | +860 (+0.01%) | +22,475 (+0.06%) | +41 (+0.02%) |
| `BASE` vs `L` | `live` | 0 | `raddbg` | 44,508,323 | 44,334,832 | +173,491 (+0.39%) | +118,103 (+0.10%) | +1,862 (+0.42%) |
| `BASE` vs `W9` | `live` | 0 | `sqlite3` | 15,621,094 | 15,640,260 | −8,106 (−0.05%) | +611,398 (+1.75%) | **−5,669 (−2.63%)** |
| `BASE` vs `W9` | `live` | 0 | `raddbg` | 44,351,541 | 39,140,036 | +5,185,945 (+11.69%) | +17,719,330 (+15.52%) | +4,068 (+0.91%) |
| `BASE` vs `W9O` | `live` | 0, 512, 1024 | `sqlite3` | 15,661,201 | 15,517,990 | **+144,734 (+0.92%)** | +600,747 (+1.72%) | **+1,140 (+0.53%)** |
| `BASE` vs `W9O` | `live` | 0, 512, 1024 | `raddbg` | 44,394,906 | 39,118,143 | **+5,273,860 (+11.88%)** | +17,689,684 (+15.49%) | **+14,969 (+3.34%)** |
| `BASE` vs `W9O` | `live` | 0, 512, 1024 | `lvm` | 386,317 | 369,251 | **+16,104 (+4.17%)** | +106,342 (+6.87%) | +60 (+20.52%) |
| `W9O` vs `W9B` | `live` | 0 | `raddbg` | 38,941,813 | 39,046,664 | −132,112 (−0.34%) | +64,888 (+0.07%) | −5,217 (−1.21%) |
| `W9O` vs `W9B` | `live` | 0 | `sqlite3` | 15,438,764 | 15,482,142 | −32,837 (−0.21%) | +20,483 (+0.06%) | −1,952 (−0.92%) |

**Why `W9O` fixed stock `W9` on `sqlite3` (`census/symbols.txt` + `front` group at pad 512):**
- Stock `W9` used `BUSTER_B2_NOINLINE` (default `.text`), inserting `wf_b2_soa_push_homes` (**6,663 bytes**, `0x2d12e0`) directly inside hot `.text`, shifting hot K-LiveDCE / K-Match code by +6.5 KiB. On `sqlite3`, L1I misses (`r10000188e:u`) regressed **−5,547 (−4.20%)** and Op-Cache misses (`r20000048f:u`) regressed **−54,561 (−9.18%)**, while branchy `if (changed)` / `if (dst == count)` regressed branch misses by **−5,669 (−2.63%)**.
- `W9O` uses `BUSTER_B2_OUTLINE` (`.text.unlikely.`, `0x390770`) + `BUSTER_B2_NOVEC`, shrinking `wf_b2_soa_push_homes` by **35%** (`6,663 -> 4,332` bytes), leaving hot `.text` offsets intact, flipping `sqlite3` L1I misses to **+35,374 saved (+25.92%)** and `raddbg` L1I misses to **+244,584 saved (+53.87%)**, and flipping `sqlite3` branch misses to **+1,140 saved (+0.53%)** and cycles to **+144,734 (+0.92%)** across all three pads (+1.29% p0, +0.70% p512, +0.92% p1024).

### 2. Interaction and Full B2 (`all` = `live + match + ra`)

| Pair | Kernel | Pads | Corpus | Base cycles | Test cycles | Saved cycles (%) | Saved insns (%) | Saved bmiss (%) |
|---|---|---|---|---:|---:|---:|---:|---:|
| `K5` vs `WKO` | `match` | 0 | `raddbg` | 92,177,408 | 87,060,223 | +5,202,082 (+5.64%) | +17,689,683 (+7.86%) | +13,333 (+1.42%) |
| `K5` vs `WKO` | `match` | 0 | `sqlite3` | 30,609,753 | 30,319,266 | +292,875 (+0.96%) | +600,747 (+0.91%) | +3,588 (+0.78%) |
| `BASE` vs `WKO` | `all` | 0, 512, 1024 | `raddbg` | 166,322,654 | 158,293,813 | +7,826,656 (+4.71%) | +22,897,900 (+5.70%) | +60,739 (+3.49%) |
| `BASE` vs `WKO` | `all` | 0, 512, 1024 | `sqlite3` | 58,719,023 | 57,466,385 | +1,396,581 (+2.38%) | +2,378,310 (+1.86%) | +37,844 (+4.19%) |
| `BASE` vs `WKO` | `all` | 0, 512, 1024 | `lvm` | 1,251,194 | 1,215,680 | +34,021 (+2.72%) | +201,158 (+4.03%) | +129 (+6.17%) |
| `WKO` vs `WKOX` | `all` | 0 | `raddbg` | 158,883,936 | 152,917,948 | **+5,977,570 (+3.76%)** | −616,419 (−0.16%) | +737 (+0.04%) |
| `WKO` vs `WKOX` | `all` | 0 | `sqlite3` | 57,293,324 | 56,978,767 | **+314,748 (+0.55%)** | +32,824 (+0.03%) | −2,199 (−0.25%) |
| `WKO` vs `WKOX` | `all` | 0 | `lvm` | 1,216,387 | 1,206,213 | **+12,148 (+1.00%)** | +870 (+0.02%) | +25 (+1.28%) |
| `BASE` vs `WKOX` | `all` | 0, 512, 1024 | `raddbg` | 166,669,335 | 152,599,865 | **+14,664,694 (+8.80%)** | **+22,281,481 (+5.55%)** | **+64,389 (+3.69%)** |
| `BASE` vs `WKOX` | `all` | 0, 512, 1024 | `sqlite3` | 59,111,596 | 57,112,278 | **+1,988,802 (+3.36%)** | **+2,411,134 (+1.88%)** | **+31,788 (+3.51%)** |
| `BASE` vs `WKOX` | `all` | 0, 512, 1024 | `lvm` | 1,258,093 | 1,207,715 | **+49,466 (+3.93%)** | **+202,028 (+4.05%)** | **+179 (+8.57%)** |

**`BASE` vs `WKOX` memory & frontend counters (`all`, `front` at p512, `data` at p1024):**
- `raddbg`: L1D demand fills (`rff43:u`) **+181,190 saved (+6.93%)**, L2D misses (`r864:u`) **+23,939 saved (+4.79%)**, L2D accesses (`rf864:u`) **+91,062 saved (+1.43%)**, L1I misses (`r10000188e:u`) **+47,444 saved (+0.71%)**.
- `sqlite3`: L2D misses (`r864:u`) **+24,503 saved (+17.91%)**, L1D demand fills (`rff43:u`) **+16,780 saved (+2.49%)**, L1I misses (`r10000188e:u`) **+52,951 saved (+1.46%)**.
- `lvm`: L1I misses **+1,973 saved (+3.99%)**, L2D misses **+51 (+0.48%)**.

## End-to-End `buster-opt -O2` Paired Timings (`wf_bench --corpora`, 4 copies × 11 rounds)

Full logs in `opt-o2/pairs-part1.log`, `opt-o2/pairs-part2.log`, and raw samples in `opt-o2/raw/`.

| Pair | Pad | `sqlite3` main → head | `sqlite3` ratio [95% CI] | `raddbg` main → head | `raddbg` ratio [95% CI] |
|---|---:|---:|---:|---:|---:|
| `BASE` vs `X` | 0 | 36.343 → 36.108 ms | 0.9935 [0.9907, 0.9963] | 109.236 → 108.036 ms | 0.9890 [0.9842, 0.9938] |
| `BASE` vs `X` | 528 | 36.132 → 36.106 ms | 0.9993 [0.9970, 1.0016] | 108.211 → 107.846 ms | 0.9966 [0.9948, 0.9985] |
| `WKO` vs `WKOX` | 0 | 35.855 → 35.616 ms | **0.9934** [0.9903, 0.9964] | 106.684 → 106.037 ms | **0.9939** [0.9907, 0.9972] |
| `WKO` vs `WKOX` | 528 | 36.026 → 35.795 ms | **0.9936** [0.9895, 0.9977] | 106.848 → 106.145 ms | **0.9934** [0.9894, 0.9974] |
| `BASE` vs `WKO` | 0 | 36.531 → 35.849 ms | **0.9813** [0.9755, 0.9872] | 109.143 → 106.833 ms | **0.9788** [0.9755, 0.9822] |
| `BASE` vs `WKO` | 528 | 36.220 → 36.015 ms | **0.9943** [0.9891, 0.9996] | 108.105 → 106.684 ms | **0.9869** [0.9837, 0.9900] |
| **`BASE` vs `WKOX`** | **0** | **36.591 → 35.803 ms** | **0.9784** [0.9726, 0.9843] | **109.393 → 106.559 ms** | **0.9741** [0.9699, 0.9784] |
| **`BASE` vs `WKOX`** | **528** | **36.522 → 35.963 ms** | **0.9847** [0.9774, 0.9920] | **109.211 → 106.693 ms** | **0.9769** [0.9659, 0.9881] |

## Verification & Negative Controls

- **4-point byte-exact parity** (`.live`, `.vm`, `.mop`, `.enc` on `raddbg.wfir`, `sqlite3.wfir`, `lvm.wfir`): 100% match across all 13 arms (`BASE`, `K5`, `W9`, `L`, `WK`, `KL`, `WKL`, `W9P`, `W9U`, `W9O`, `WKO`, `W9B`, `X`, `WKOX`).
- **Planted-fault controls (`scripts/planted_faults.sh`):** 8/8 caught (`w9_reads_vs_needed`, `w9_no_inherit`, `w9_inherit_unmasked`, `w9_bad_join_route`, `w9_trunc_tail`, `k5_no_call_bar`, `k5_no_reader_remap`, `k5_no_term_snap`); tightening nested-loop case 5 made `w9_no_inherit` fail deterministically on hand-crafted tests as well as random graphs.
- **ASan + UBSan (`WKOX`):** `--self-test` PASS, `--dump {lvm,sqlite3,raddbg}.wfir --verify` PASS, `--exec --inputs 40` PASS (27,850 functions / 674,199 inputs, 0 mismatches), `--faults` on `lvm.wfir` PASS (11,810/11,846 rejected).
- **End-to-end `-O2` object parity (`BASE`, `WKO`, `X`, `WKOX`):** byte-exact identical ELF objects on `sqlite3` (1,384,648 B, `792238ef43c11c7c`), `shell` (565,264 B, `b08bc9e60b6c6a5d`), `lvm` (48,528 B, `1af9f6d9a50c916d`), and `raddbg` (6,896,520 B, `738cf5effff3b54e`).
- **Joined-head (`5f20a9ca3c` + `#6971` → `f0e8cca90538`) re-verification:** byte-exact `-O2` ELF parity (`x86-64-v3` `buster-opt`) on `sqlite3.c` (`c4f07e81bd71da88`), `shell.c` (`fe0855d6f770599c`), `lvm.c` (`f5558b72616c8277`), and `raddbg_main.c` (`2cf989fe336f0eeb`); Release and ASan+UBSan `wf_opt_b2_test --self-test` and `--exec --inputs 40` (27,856 functions / 674,292 inputs, 0 diffs/crashes/sanitizer findings).

## Formal Post-Review 8-Corpus `buster-opt -O2` Sweep (`wf_bench --sweep`, `6f8cabe0b475f9a9`)

Full report, manifest, revisions, machine file, and raw samples live in `sweep-opt/` (`report.md`, `manifest`, `revisions`, `machine`, `raw/`).

`buster-opt -O2`, head `f0e8cca905381e3d7f98c14076926ee4d6da72a9` (tree `057fc9c39156cda66d9cd29a0e615d5ee095618c`) over its merge base `5f20a9ca3cab589e975789365f0025d2b348b990` (tree `ed3b2865741dfb98eee9dc79e20a92f699c65b6c`) on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `6f8cabe0b475f9a9`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds unless marked. Short runs bound the full ratio below 1.0075 and within 0.50 percentage points of the estimate. Controls and spreads use the observed rounds only.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 0.9932 (17 rounds) | 0.9866 (15 rounds) | 0.9930 (15 rounds) | 0.9910 (15 rounds) | 0.9919 (15 rounds) | 0.9863 (17 rounds) | 0.9861 (17 rounds) | 0.9863 (15 rounds) | **0.9893** | 0.9932 | 0.9997 | 0.67% |
| shell | 0.9898 (15 rounds) | 0.9887 (17 rounds) | 0.9939 (15 rounds) | 0.9915 (15 rounds) | 0.9921 (15 rounds) | 0.9866 (15 rounds) | 0.9927 (19 rounds) | 0.9945 (15 rounds) | **0.9912** | 0.9945 | 0.9995 | 0.43% |
| lua33 | 0.9908 (15 rounds) | 0.9923 (17 rounds) | 0.9987 (15 rounds) | 0.9930 (15 rounds) | 0.9946 (17 rounds) | 0.9961 (15 rounds) | 0.9963 (17 rounds) | 0.9927 (15 rounds) | **0.9943** | 0.9987 | 1.0001 | 0.48% |
| musl1336 | 0.9934 (17 rounds) | 0.9961 (17 rounds) | 0.9980 (17 rounds) | 1.0004 (17 rounds) | 1.0001 (17 rounds) | 0.9975 (17 rounds) | 1.0006 (17 rounds) | 1.0085 | **0.9993** | 1.0085 | 0.9988 | 1.25% |
| ctest220 | 0.9950 (21 rounds) | 0.9946 (21 rounds) | 0.9947 (19 rounds) | 0.9892 (19 rounds) | 0.9957 (19 rounds) | 0.9926 (19 rounds) | 0.9965 (21 rounds) | 0.9955 (19 rounds) | **0.9942** | 0.9965 | 1.0023 | 1.00% |
| raddbg | 0.9794 (15 rounds) | 0.9782 (17 rounds) | 0.9800 (13 rounds) | 0.9783 (15 rounds) | 0.9767 (15 rounds) | 0.9758 (15 rounds) | 0.9799 (17 rounds) | 0.9759 (17 rounds) | **0.9780** | 0.9800 | 1.0004 | 1.03% |
| radbin | 0.9838 (19 rounds) | 0.9944 (21 rounds) | 0.9902 (15 rounds) | 0.9937 (15 rounds) | 0.9927 (15 rounds) | 0.9901 (15 rounds) | 0.9907 (15 rounds) | 0.9902 (17 rounds) | **0.9907** | 0.9944 | 1.0004 | 0.51% |
| lnk | 0.9845 (15 rounds) | 0.9869 (15 rounds) | 0.9923 (15 rounds) | 0.9883 (15 rounds) | 0.9889 (13 rounds) | 0.9837 (17 rounds) | 0.9909 (15 rounds) | 0.9867 (13 rounds) | **0.9878** | 0.9923 | 1.0007 | 0.54% |

- **Verdict:** **Within the 1% gate** (exit 0, 0 retests): slowest placement `1.0085` (`musl1336` at `p3696`, within `1.25%` main copy spread). All 8 corpora are faster on mean (`raddbg` **−2.20%**, `lnk` **−1.22%**, `sqlite3` **−1.07%**, `radbin` **−0.93%**, `shell` **−0.88%**, `ctest220` **−0.58%**, `lua33` **−0.57%**, `musl1336` **−0.07%**), and 7 of 8 corpora are faster at every single placement (60/64 cells `< 1.000`).
- **`buster-cc` (`-O0`) identity proof (`sweep-opt/same-code-cc.txt`):** `build/same-code revisions` confirms `buster-cc` is bit-identical between `5f20a9ca3cab589e975789365f0025d2b348b990` and `f0e8cca905381e3d7f98c14076926ee4d6da72a9` (hash `dd71248d354d586f`, 3,218 functions, 0 moved, 0 changed).

