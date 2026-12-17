# Wavefront #5322: `wf_pp_intern_baked_zmm56` OOB fix, 18-variant `T1L` A/B study & 3-placement 7-corpus verification (9700X)

- **Issue:** [buster14a/buster#5322](https://github.com/buster14a/buster/issues/5322) (Part of [#4961](https://github.com/buster14a/buster/issues/4961))
- **Step 0 census receipt:** [wavefront-5322-t1l-census-2026-12-17](../wavefront-5322-t1l-census-2026-12-17/README.md) (`365a1fc1c`)
- **Base commit (`buster`):** `b0c958c5` (Rounds 1–3 exploratory A/B on `972214c8`; Round 4, all 9 verification gates, 1,374-unit `.o` byte-identity, and final 3-placement 7-corpus benchmarks on `b0c958c5`)
- **Head commit (`buster` branch `wf-5322-t1l-oob-fix`):** `4622ab30926227cc6d5755dde566e093ffbfb0f4`
- **Host:** `benchpress` — AMD Ryzen 7 9700X (Zen 5, AVX-512), pinned to CPU 2 (SMT sibling CPU 10 offline), every build/test/benchmark held under per-run `~/buster-fast-bench/exclusive.sh`
- **Compiler:** Official Clang 23.1.4 (`efdd1dbd089b99bfcfcde7b8eb1236163f2e88df5a981cca4f783ec9cb5e0378`)

## 1. Summary & Decision Verdict

1. **Phase A (Shipped): Live 128-byte out-of-bounds read fix in `wf_pp_intern_baked_zmm56` (`src/buster/compiler/c_wavefront_pp.c:316`):**
   - `eng->t1_long` holds `t1l_size = t1l_mask + 1` entries (`2,048` default / `8,192` unity) and is indexed as `hash & eng->t1l_mask` across all `c_wavefront_intern.c` sites (`460, 467, 1589, 1675, 2770, 2787, 2828`), yet `wf_pp_intern_baked_zmm56` computed `sl0 = (hash & eng->t1l_mask) << 1` and loaded `el0` and `el0 + 1`.
   - Across all 7 corpora, **1,900 / 3,781 (`50.25%`)** calls read 128 bytes past `eng->t1_long` and stock hit rate was **0 / 3,781 (`0.00%`)** vs **2,662 / 3,781 (`70.4%`)** fixed.
   - Added an ASan-only trailing poisoned guard (`BUSTER_WF_HAS_ASAN`, 0 bytes in Release) of `t1l_bytes` right after `eng->t1_long` in `c_wavefront.c` (unpoisoned in `wf_engine_destroy`), plus the `tests/wavefront/values/t1l_pp.c` regression fixture (`t1l_pp_guard.h`, `t1l_pp_main.c`), wired into `tests/wavefront/values/check.sh` (value parity + 65 tile targets `16..80`) and `tools/wavefront/wf_gates.c` step `9g` under ASan+UBSan.
   - **Negative ASan proof (`gates/01_asan_negative_proof.txt`):** Compiling `t1l_pp.c` with `b0c958c5` + ONLY the ASan trailing redzone (before the `c_wavefront_pp.c:316` fix) crashes immediately (`exit=1`):
     ```text
     ERROR: AddressSanitizer: use-after-poison on address 0x7b53d0e6cd00
         #0 in wf_pp_intern_baked_zmm56 c_wavefront_pp.c:321:66
     ```
     With the fix applied, all 9 `wf_gates` (including `san` across 10 value fixtures + 7 corpora) pass cleanly.
2. **Phase C (18 variants across 4 A/B rounds -> Keep stock `wf_intern_batch_t1l` untouched):**
   - Step 0 established `T1L` (`25–56 B`) is `~2.98 M` cold cycles on `raddbg_main.c` (meeting the `>= 2.0 M` gate), while **81.6% of `#5320`'s Zydis `INTERN` lookups (`+4.58 M` cold / `+4.39 M` warm cycles) sit in `T1M` (`9–24 B`)** and were cross-linked to `#5220`/`#5215`.
   - Across 4 rounds testing 18 `wf_intern_batch_t1l` variants on Zen 5 (4/8-entry MRU repeat caches, 2-way `T1L`, pure 1-pass OOO with and without `preserve_most`, 4-wide ZMM software-pipelined 1-pass, 8-entry L1 ring, 4-wide VAESENC `MINI=16/24` with/without `m_key512`, and compact 1-wide `MINI=24/32` + `miss_mask` + `BUSTER_WF_PRESERVE_FE_COLD` Loop 3 re-probe), **no `wf_intern_batch_t1l` rewrite beat `v0_oob_fix` across 3 code placements**:
     - **MRU 4/8 repeat caches (`v1`–`v6`):** Regressed `INTERN` by **`+1.55 M` to `+4.33 M` cycles** (`+11 K–56 K` branch mispredicts + ZMM spills vs stock's 100% branch-free 4× unrolled Loop 2).
     - **2-way `T1L` (`v4`, `v5`, `r5`):** Eliminates only `649` misses on `raddbg` (`0.54%` of lookups) at the cost of checking a 2nd 64 B cache line on every lookup (`+1.21 M` insns, `+11.7 K` L1D misses, `+0.53 M` cold cyc vs `r2`).
     - **1-pass OOO eliminating `m_key512` (`r6`, `p1`, `p2`, `p3`):** `p1_1pass_pm` cut `-2.28 M` insns and `-33.5 K` L1D misses, but removing the Loop 1 -> Loop 2 prefetch decoupling exposed 512 KiB `t1_long`'s L2 latency (`+2.43 M` `BE_STAL`, `+0.33 M` `INTERN` cyc, `+1.12 M` cold cyc vs `v0_oob_fix`). Adding 4-ahead in-ZMM prefetch (`p2`) caused ZMM spills (`4,165 B` code); 8-entry ring (`p3`) regressed `INTERN` to `21.01 M` cyc.
     - **Compact 1-wide `MINI=24/32` + `miss_mask` + `preserve_most` Loop 3 re-probe (`s1`, `s2`, 3-placement R4 on `b0c958c5`):** `s2_mini32_1w_pm` trimmed `-0.14 M` warm `INTERN` cycles (`20.553 M -> 20.413 M`, `-223 K` insns, `-9 K` L1D misses), yet across 3 placements `v0_oob_fix` matched or beat `s2` on cold `raddbg` (mean `0.9973` vs `0.9985`), `lnk` (med `0.9965` vs `0.9981`), and `sqlite3` (med `0.9974` vs `0.9985`).
   - Shipping `v0_oob_fix` alone avoids adding complexity to `wf_intern_batch_t1l` (already within `0.14 M` cycles / `<0.09%` of total compile of the Zen 5 floor) while delivering real instruction, L1D, L2, and wall-time wins on all 3 RAD corpora (`raddbg`, `radbin`, `lnk`).

## 2. Final 3-Placement (`WF_PAD_BYTES = 0, 1040, 2096`) 7-Corpus Results (`b0c958c5` vs `4622ab30`)

### 2a. Cold after-itself `wf_bench --pair --cpu 2 --repeat 2` (`reps=15`; `musl1336` `reps=11`)

| Corpus | `pad=0` (base -> head, ratio) | `pad=1040` (base -> head, ratio) | `pad=2096` (base -> head, ratio) | 3-placement median ratio |
|---|---:|---:|---:|---:|
| **`raddbg_main.c`** | `34.520 -> 34.577 ms` (`1.0016`) | `34.581 -> 34.448 ms` (`0.9962`) | `34.532 -> 34.436 ms` (`0.9972`) | **`0.9972`** (`-0.28%`, 2/3 faster) |
| **`radbin_main.c`** | `9.590 -> 9.573 ms` (`0.9983`) | `9.585 -> 9.564 ms` (`0.9978`) | `9.583 -> 9.552 ms` (`0.9968`) | **`0.9978`** (`-0.22%`, 3/3 faster) |
| **`lnk.c`** | `12.089 -> 12.081 ms` (`0.9993`) | `12.099 -> 12.042 ms` (`0.9953`) | `12.117 -> 12.077 ms` (`0.9967`) | **`0.9967`** (`-0.33%`, 3/3 faster) |
| **`sqlite3.c`** | `8.368 -> 8.375 ms` (`1.0009`) | `8.355 -> 8.349 ms` (`0.9993`) | `8.339 -> 8.349 ms` (`1.0012`) | **`1.0009`** (parity) |
| **`shell.c`** | `3.173 -> 3.170 ms` (`0.9991`) | `3.155 -> 3.158 ms` (`1.0011`) | `3.154 -> 3.153 ms` (`0.9996`) | **`0.9996`** (parity) |
| **`Lua 33u`** | `8.108 -> 8.135 ms` (`1.0034`) | `8.099 -> 8.132 ms` (`1.0041`) | `8.084 -> 8.056 ms` (`0.9966`) | **`1.0034`** (parity) |
| **`musl 1,336u`** | `25.997 -> 26.033 ms` (`1.0014`) | `25.930 -> 25.902 ms` (`0.9989`) | `25.796 -> 25.858 ms` (`1.0024`) | **`1.0014`** (parity) |

### 2b. Warm after-itself `wf_bench --pair --cpu 2 --reps 7 --repeat 2` (`buster-wf --bench-warm 5`)

| Corpus | `pad=0` | `pad=1040` | `pad=2096` | 3-placement median ratio |
|---|---:|---:|---:|---:|
| `raddbg_main.c` | `186.406 -> 186.558 ms` (`1.0008`) | `187.111 -> 187.054 ms` (`0.9997`) | `186.082 -> 185.873 ms` (`0.9989`) | **`0.9997`** |
| `radbin_main.c` | `53.713 -> 53.781 ms` (`1.0013`) | `53.878 -> 53.914 ms` (`1.0007`) | `53.705 -> 53.819 ms` (`1.0021`) | **`1.0013`** |
| `lnk.c` | `68.689 -> 68.733 ms` (`1.0006`) | `68.843 -> 68.734 ms` (`0.9984`) | `68.479 -> 68.420 ms` (`0.9991`) | **`0.9991`** |
| `sqlite3.c` | `48.521 -> 48.563 ms` (`1.0009`) | `48.621 -> 48.533 ms` (`0.9982`) | `48.387 -> 48.433 ms` (`1.0009`) | **`1.0009`** |
| `shell.c` | `17.017 -> 17.012 ms` (`0.9997`) | `17.055 -> 17.076 ms` (`1.0012`) | `17.011 -> 16.968 ms` (`0.9975`) | **`0.9997`** |

### 2c. Non-multiplexed `--perf-stages 5` on `raddbg_main.c` across all 3 placements

| Placement | Stage | Base cyc (M) | Head cyc (M) | Delta cyc (M) | Base -> Head insns (M) | Base -> Head L1D miss (K) |
|---:|---|---:|---:|---:|---:|---:|
| `pad=0` | `PP` | `22.451` | `22.430` | **`-0.021`** | `72.489 -> 72.336` (`-0.153`) | `810.88 -> 806.56` (`-4.32`) |
| `pad=1040` | `PP` | `22.514` | `22.234` | **`-0.280`** | `72.489 -> 72.336` (`-0.153`) | `812.74 -> 804.98` (`-7.76`) |
| `pad=2096` | `PP` | `22.498` | `22.370` | **`-0.128`** | `72.489 -> 72.336` (`-0.153`) | `812.59 -> 804.37` (`-8.22`) |
| `pad=0` | `INTERN` | `20.495` | `20.534` | `+0.039` | `66.751 -> 66.751` (`0`) | `913.71 -> 920.69` |
| `pad=1040` | `INTERN` | `20.694` | `20.476` | **`-0.218`** | `66.751 -> 66.751` (`0`) | `923.15 -> 917.25` |
| `pad=2096` | `INTERN` | `20.543` | `20.434` | **`-0.109`** | `66.751 -> 66.751` (`0`) | `925.88 -> 909.20` |

### 2d. Cold non-multiplexed `perf stat -r 5` (2 separate 4-event passes, `running=100%`)

| Corpus | Pad | Base -> Head `cycles:u` | Delta insns | Delta branches | Base -> Head L1D miss | Base -> Head L2 miss (`ic_dc_miss_in_l2`) |
|---|---:|---:|---:|---:|---:|---:|
| `raddbg` | `0` | `161.83 M -> 161.94 M` | **`-188.3 K`** | **`-27.2 K`** | `4,405.3 K -> 4,405.0 K` (`-0.3 K`) | `860.7 K -> 855.1 K` (**`-5.5 K`**) |
| `raddbg` | `1040` | `161.75 M -> 161.20 M` | **`-188.3 K`** | **`-27.2 K`** | `4,414.9 K -> 4,398.4 K` (**`-16.5 K`**) | `873.4 K -> 857.0 K` (**`-16.4 K`**) |
| `raddbg` | `2096` | `163.40 M -> 162.04 M` | **`-188.3 K`** | **`-27.2 K`** | `4,408.8 K -> 4,410.3 K` (`+1.4 K`) | `867.0 K -> 863.3 K` (**`-3.7 K`**) |
| `radbin` | `0` | `44.65 M -> 44.57 M` | **`-119.9 K`** | **`-17.3 K`** | `1,110.1 K -> 1,097.4 K` (**`-12.7 K`**) | `272.7 K -> 267.2 K` (**`-5.5 K`**) |
| `radbin` | `1040` | `44.22 M -> 44.03 M` | **`-119.9 K`** | **`-17.3 K`** | `1,100.9 K -> 1,097.2 K` (**`-3.7 K`**) | `271.0 K -> 266.9 K` (**`-4.1 K`**) |
| `radbin` | `2096` | `44.68 M -> 44.43 M` | **`-119.9 K`** | **`-17.3 K`** | `1,099.4 K -> 1,098.2 K` (**`-1.3 K`**) | `269.0 K -> 267.7 K` (**`-1.4 K`**) |
| `lnk` | `0` | `58.32 M -> 58.40 M` | **`-73.2 K`** | **`-10.6 K`** | `1,381.1 K -> 1,372.5 K` (**`-8.6 K`**) | `329.3 K -> 343.2 K` (`+14.0 K`) |
| `lnk` | `1040` | `57.81 M -> 56.96 M` | **`-73.2 K`** | **`-10.6 K`** | `1,376.2 K -> 1,369.3 K` (**`-6.9 K`**) | `340.7 K -> 339.9 K` (**`-0.7 K`**) |
| `lnk` | `2096` | `57.70 M -> 56.77 M` | **`-73.2 K`** | **`-10.6 K`** | `1,373.3 K -> 1,369.2 K` (**`-4.0 K`**) | `342.5 K -> 340.6 K` (**`-1.9 K`**) |

## 3. Verification Gates (`gates/`)

- `single_return check`: `0 functions break the rule` (`gates/00_tools_sr.log`).
- ASan negative proof: `NEG_ASAN_EXIT=1` (`AddressSanitizer: use-after-poison` at `c_wavefront_pp.c:321:66` in `wf_pp_intern_baked_zmm56`, `gates/01_asan_negative_proof.txt`).
- `wf_gates`: **9/9 PASS** (`build`, `self` with 10 value fixtures + 390 tile builds, `tile`, `ctest` 220/220, `sqlite` sys0+cli14, `lua` 33u x 3 link orders x 5 scripts, `musl` 1,336/1,336, `rad` 5/5 + 8/8 tests, `san` ASan+UBSan across `--test`, SQLite14, Lua 33u, RAD `raddbg_main`, musl 1,336u, c-testsuite 220u, value fixtures 10u).
- `./build.sh --config Release` + `./build.sh check-call-graph --config Release`: PASS (`17 translation units, 10661 functions, 59077 calls, 0 cycles, 15 allowed, 0 split variables`).
- **7-corpus `.o` byte-identity (`gates/04_bitid_7corpora.log`):** **1,374 / 1,374 units 100% SHA-256 identical** to `b0c958c5`:
  - `raddbg_main.c`: `65af410e413f55ff4632a7168e5b211babaed6902fa8c530aa4ba468d38f6c24` (`9,613,256 B`)
  - `radbin_main.c`: `d561e7a80107aaa1fff8039c20c6e4bf9c983ee021ef540112a8b28fe19d79c0` (`1,652,032 B`)
  - `lnk.c`: `0fa3958ff7eafa0f68053cde270da990bb85c28165c547a3d536bb2f43604695` (`2,439,752 B`)
  - `sqlite3.c`: `1b69db751b10492eb9095f652c317edc72f2738db545692ac38410c018eea89c` (`2,118,824 B`)
  - `shell.c`: `9c9166df81ef0a91d2ab1c6e7179267c00f6061e1108d3bdd6ae05c941409fff` (`743,064 B`)
  - `Lua`: `33/33` byte-identical
  - `musl`: `1,336/1,336` byte-identical

## 4. Layout

- `final_bench/`: 3-placement cold/warm `wf_bench --pair`, `--perf-stages`, `perf stat` L1D/L2, and `nm_placements.txt`
- `gates/`: `single_return`, ASan negative proof, 9/9 `wf_gates` logs, `build.sh check-call-graph`, 1,374-unit SHA-256 receipt
- `ab_r1/`, `ab_r2/`, `ab_r3/`, `ab_r4/`: all 4 exploratory Phase C rounds (18 `T1L` variants)
- `scripts/`: exact generator and benchmark scripts used on `benchpress`
