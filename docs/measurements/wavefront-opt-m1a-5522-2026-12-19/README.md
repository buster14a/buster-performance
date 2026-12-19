# Wavefront Optimizing Path M1a (`#5522` / `Opt-1`): 9700X Packaging, `-O0` Neutrality & `WfOptUnitStore` Capture Measurements

- **Issues:** [buster#5522](https://github.com/buster14a/buster/issues/5522) (`Opt-1`, part of [buster#5520](https://github.com/buster14a/buster/issues/5520); `#4961` coordination)
- **Host:** `benchpress` — AMD Ryzen 7 9700X (Zen 5, pinned CPU 2, SMT sibling offline, under `exclusive.sh`)
- **Toolchain:** Pinned CI Clang 23.1.4 (`-O3 -march=znver5 -fno-strict-aliasing`)
- **Base revision:** `buster@4e277e0ed`
- **Date:** 2026-12-19

---

## 1. `Opt-1.1` Packaging Bake-Off (Base vs Options A, B, C)

Evaluated all three `#5522` packaging mechanisms at 3 code placements (`pad = 0, 512, 1024 B`, `wf_bench --pair` on CPU 2) plus `perf stat` (`raw/opt11_packaging/opt11_o0.txt`, `opt11_opt.txt`):

| Variant | Mechanism | `buster-wf-cc` size | `.text.wf_hot_be` / `warm_be` / `hot_enc` | `-O0` `sqlite3.c` 3p ratio (after-self) | `-O0` `int x;` 3p ratio (after-self) | `-O0` `sqlite3.c` `instructions:u` delta | `--wf-opt` `lstrlib.c` `p0` med | Verdict |
| --- | --- | ---: | --- | ---: | ---: | ---: | ---: | --- |
| **Base (`4e277e0ed`)** | Unmodified `-O0` | `2,107,360 B` | `10,458 / 17,896 / 3,509 B` | `1.0000×` (`8.620 ms`) | `1.0000×` (`0.060 ms`) | `0` (`100,528,640`) | — | Baseline |
| **Option A (`buster-wf-opt`)** | Separate static `buster-wf-opt`, cold `execve` from `buster-wf-cc --wf-opt` | `2,107,448 B` (`+88 B`) | **`+0 / +0 / +0 B`** | **`1.0009×` / `0.9991×` / `1.0031×`** (3p med `1.0009×`) | **`0.9858×` / `1.0000×` / `0.972×`** | `+1,004` (`+0.001%`) | **`0.988 ms`** (direct `0.989 ms`) | **WINNER** |
| **Option B (2nd unity `.o`)** | Second unity `.o` linked into `buster-wf-cc` | `3,068,456 B` (`+961 KB`) | `+0 / +0 / +0 B` (`+64 B` `warm_fe`) | `0.9941×` / `0.9984×` / **`1.0209×`** (`p1024` regression!) | **`1.0440×` / `1.0171×` / `1.039×`** (`+2` faults) | `+1,300` | `0.994 ms` | Rejected |
| **Option C (factored FE)** | Shared non-static Stages 0–3.5 `.o` | `2,508,528 B` (`+401 KB`) | **`+0 / +75 / +11 B` (FAILS `+0 B`)** | `0.9982×` / `0.9985×` / `0.9996×` | `1.0239×` / `0.9907×` / `1.005×` | **`+770,024` (`+0.77%`)** | `0.989 ms` | Rejected |

- **Empirical winner: Option A (`buster-wf-opt`)**. Direct `buster-wf-opt` matches `-O0` startup (`0.060 ms`, `64` faults, `176.7 K cycles:k`); `buster-wf-cc --wf-opt` `execve` adds only `+19 µs` (`+109 K cycles:k`, `+8` faults) on `int x;` and `+15–19 µs` (`+0.2%`) on `sqlite3.c`.

---

## 2. `Opt-1.1` Final `-O0` Invariance Verification (HEAD vs Base `4e277e0ed`)

Measured on the final `Opt-1` branch against `origin/main` (`4e277e0ed`) (`raw/opt11_o0_neutrality/`):

1. **Bit-for-bit identical `-O0` objects:** **`1,596 / 1,596` (`100%`)** (`raw/opt11_o0_neutrality/identical.txt`):
   - `sqlite3.c + shell.c`: `2/2`
   - `lua33`: `33/33`
   - `musl1336`: `1,336/1,336`
   - `rad` (5 unity builds): `5/5`
   - `c-testsuite`: `220/220`
2. **`#5486` section-size invariance (`raw/opt11_o0_neutrality/sections.txt`):** **`+0 B`** across all 7 `.text.wf_*` sections:
   - `.text.wf_hot_be`: `10,458 B` (`<= 10,500 B`, `+0 B`)
   - `.text.wf_warm_be`: `17,896 B` (`<= 18,000 B`, `+0 B`)
   - `.text.wf_hot_be + .text.wf_warm_be`: `28,354 B` (`<= 28,672 B`, `+0 B`)
   - `.text.wf_hot_enc`: `3,509 B` (`+0 B`)
   - `.text.wf_hot_fe`: `20,829 B` (`+0 B`), `.text.wf_warm_fe`: `237,541 B` (`+0 B`), `.text.wf_cold`: `13,623 B` (`+0 B`), `.text.wf_cold_tail`: `198 B` (`+0 B`)
   - `buster-wf-cc` static binary: `2,107,296 B -> 2,107,376 B` (`+80 B`); `buster-wf-opt`: `2,146,456 B`.
3. **3-placement paired `-O0` wall neutrality (`wf_bench --pair`, CPU 2, `raw/opt11_o0_neutrality/pair_*.txt`):**

| Benchmark | `p0` ratio (after-self / other) | `p512` ratio (after-self / other) | `p1024` ratio (after-self / other) | 3p median ratio |
| --- | --- | --- | --- | --- |
| `sqlite3.c` (15 rounds × 2) | `0.9999×` (`8.608` vs `8.608 ms`) / `1.0005×` | `0.9982×` (`8.625` vs `8.640 ms`) / `0.9961×` | `1.0004×` (`8.608` vs `8.604 ms`) / `0.9997×` | **`0.9999×` (`-0.01%`)** |
| `int x;` (25 rounds × 2) | `0.9876×` (`0.062` vs `0.063 ms`) / `1.0005×` | `0.9929×` (`0.062` vs `0.062 ms`) / `0.9834×` | `0.9823×` (`0.061` vs `0.062 ms`) / `0.9960×` | **`0.9876×`** |

4. **Exact `-O0` retired instruction delta (`perf stat`, CPU 2, `raw/opt11_o0_neutrality/perf_o0.txt`):**
   - `sqlite3.c` (`11` runs): `100,530,212 -> 100,530,310` (**`+98` instructions = `+0.000097%`**), `291` vs `291` page faults (`+0`).
   - `int x;` (`25` runs): `11,251 -> 11,278` (**`+27` instructions**), `65` vs `65` page faults (`+0`).

---

## 3. `Opt-1.2` + `Opt-1.3` Persistent Capture (`WfOptUnitStore`) & C17 Side Tables on 9700X

All 5 real corpora (`sqlite3.c`, `raddbg_main.c`, `lua33`, `musl1336`, `c-testsuite 220/220`) compile cleanly under `buster-wf-opt -O2` (`raw/opt12_capture/`).

### Corpus Capture Sizes (`--opt-capture-stats`)

| Corpus | Captured Fns (`deferred`) | Body Tokens | Bind Log | Canonical Types | `FnSigs` | Extra Attrs | Emitted Fallback Fns (`refs`) | Packed Tok Bytes | Total Capture Bytes |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| `sqlite3.c` | `2,569` (`26`) | `548,640` | `9,564` | `7,531` | `6,381` | `2` | `2,544` (`9,723`) | `2.95 MB` | `3.90 MB` |
| `raddbg_main.c` | `8,690` (`5,437`) | `1,819,507` | `39,570` | `24,285` | `17,212` | `5,222` | `2,470` (`14,007`) | `9.83 MB` | `12.99 MB` |

### 9700X Hardware Counters, L2DC, THP Faults & Peak RSS (`raw/opt12_capture/perf_opt12.txt`)

| Corpus | Arm | Wall med | `cycles:u` | `cycles:k` | `instructions:u` | `IPC` | `L2DC` misses (`dc_acc - dc_hit`) | `page-faults` (`perf`) | `thp_fault_alloc` (1 run) | Peak RSS |
| --- | --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| `sqlite3.c` | `buster-wf-cc -O0` | `8.672 ms` | `44.18 M` | `2.90 M` | `100.53 M` | `2.28` | `133.7 K` | `291` | `5` | `22,908 KB` |
| `sqlite3.c` | `buster-wf-opt -O0` | `8.585 ms` | `44.14 M` | `2.92 M` | `100.94 M` | `2.29` | `133.9 K` | `287` | `5` | `22,748 KB` |
| `sqlite3.c` | **`buster-wf-opt -O2`** | **`10.191 ms`** | **`50.97 M`** (`+6.79 M`) | **`4.86 M`** (`+1.96 M`) | **`115.67 M`** (`+15.14 M`) | `2.27` | **`155.1 K`** (`+21.4 K`) | `778` (`+487`) | `8` (`+3`) | `30,464 KB` (`+7.4 MB`) |
| `raddbg_main.c` | `buster-wf-cc -O0` | `31.915 ms` | `148.46 M` | `21.34 M` | `446.33 M` | `3.01` | `639.1 K` | `1,089` | `17` | `73,968 KB` |
| `raddbg_main.c` | `buster-wf-opt -O0` | `32.271 ms` | `149.60 M` | `23.62 M` | `452.72 M` | `3.03` | `656.1 K` | `1,088` | `19` | `78,052 KB` |
| `raddbg_main.c` | **`buster-wf-opt -O2`** | **`36.592 ms`** | **`169.27 M`** (`+20.81 M`) | **`26.62 M`** (`+5.28 M`) | **`494.62 M`** (`+48.29 M`) | `2.92` | **`705.0 K`** (`+65.9 K`) | `2,635` (`+1,546`) | `18` (`+1`) | `80,784 KB` (`+6.7 MB`) |
| `lua33` (33u) | `cc -O0` (pooled / nopool) | `7.662 / 7.516 ms` | `38.45 / 38.09 M` | `3.51 / 3.39 M` | `92.64 / 91.98 M` | `2.41` | `225.0 / 220.7 K` | `472 / 448` | `6 / 6` | `15,560 / 15,536 KB` |
| `lua33` (33u) | **`buster-wf-opt -O2`** | **`9.861 ms`** | **`50.58 M`** (`+12.49 M` vs nopool) | **`4.03 M`** (`+0.64 M`) | **`127.50 M`** | `2.52` | **`262.9 K`** (`+42.2 K`) | `608` (`+160`) | `7` (`+1`) | `18,016 KB` (`+2.4 MB`) |
| `musl1336` (1,336u) | `cc -O0` (pooled / nopool) | `23.823 / 26.922 ms` | `105.82 / 130.50 M` | `27.08 / 19.31 M` | `283.11 / 431.04 M` | `2.68 / 3.30` | `992.9 / 752.8 K` | `666 / 650` | `13 / 6` | `30,880 / 16,460 KB` |
| `musl1336` (1,336u) | **`buster-wf-opt -O2`** | **`47.841 ms`** | **`246.73 M`** (`+116.24 M` vs nopool) | **`20.32 M`** (`+1.02 M`) | **`876.10 M`** | `3.55` | **`1,011.8 K`** (`+259 K`) | `795` (`+145`) | `7` (`+1`) | `18,652 KB` (`+2.1 MB` vs nopool) |

*(Notes: `buster-wf-opt -O2` disables the `-O0` preamble pool in M1a because `WfPreSnap` does not yet snapshot `WfOptUnitStore`, so batch deltas are reported against `--no-preamble-pool` alongside the default pooled `-O0` reference. For `musl1336`, `cycles:u`/`cycles:k`/`instructions:u` come from `raw/opt12_capture/perf_musl1336_exact.txt` covering all 1,336 units, because `wf_bench`'s internal `--perf-reps` truncates argv at 256 entries.)*

### Bottom-Up Zen 5 Cycle Attribution on `sqlite3.c` (`raw/opt12_capture/perf_report_sqlite_final.txt`)

Decomposing the `+6.79 M` total `cycles:u` (`50.97 M - 44.18 M`) on `sqlite3.c` (`548,640` body tokens):

1. **Pure `Opt-1.2` persistent capture (`WfOptUnitStore`):** **`~0.56 M` `cycles:u`** (`1.02` cyc/body-tok; `memmove` delta `~0.70%` = `0.36 M` + descriptor/param capture `~0.20 M`).
2. **Pure `Opt-1.3` C17 side-table parsing (`qualifiers`, `TBAA`, `fn_sigs`, `attrs`, `struct fields`):** **`~3.66 M` `cycles:u`** (`6.67` cyc/body-tok):
   - `wf_opt_parse_declarator_with_spec`: `1.99%` (`1.01 M`)
   - `wf_opt_parse_param_list_flat`: `1.74%` (`0.89 M`)
   - `wf_opt_parse_decl_spec`: `1.35%` (`0.69 M`)
   - `wf_opt_intern_type`: `0.90%` (`0.46 M`)
   - `wf_opt_record_file_decl_cold`: `0.87%` (`0.44 M`)
   - `wf_opt_record_struct_fields_cold` (inlined in `wf_parse_struct_body_cold`): `~0.34%` (`0.17 M`)
3. **Combined persistent `Opt-1.2 + Opt-1.3` cost (paid in `B1` / `M2+`):** **`~4.22 M` `cycles:u`** (`7.69` cyc/body-tok) — calibrating right at `#5520`'s provisional `4.00 M` `-O2` capture+side-tables row (`+0.22 M` = `+0.04 ms`), and leaving **`20.20 M` `cycles:u`** (`36.8` cyc/body-tok) inside `B1`'s `24.42 M` ceiling (`45.0` cyc/body-tok). For `-O1` (provisional `2.50 M` row), full C17 side tables currently run identically at `-O1` and `-O2`; if `-O1` needs to reclaim `~1.7 M` cycles in `M2`, skipping struct-field / non-definition prototype side-table parsing when `!cfg.strict_aliasing` is directly available.
4. **Temporary Opt-1 `-O0` fallback replay overhead (eliminated in `M2` when Sweep 1 lowers directly from `WfOptUnitStore`):** **`~2.57 M` `cycles:u`** (`wf_opt_lower_captured_fallback_fn` `0.35 M` + 2nd `wf_structure_tile`/`wf_restore_spelled_ints_range` `~1.2 M` + per-fn `wf_flush_and_patch_tile` `~0.3 M` + cold-L2 delayed `-O0` lowering `~0.7 M`).

---

## 4. Full 9-Gate `wf_gates` Verification (`raw/wf_gates_final.log`)

`wf_gates` passed **all 9 gates in `20.95 s`** on the 9700X (`build` including `buster-wf-opt` + `wf_cc_glibc.allow` + `wf_opt_test` + `wf_opt_test_san`, `self` including 9/9 `wf_opt_test` groups + `--wf-opt` sibling dispatch & 5 Fallback Compatibility Contract negative refusals, `tile`, `ctest 220/220`, `sqlite 0/14`, `lua 33u x 3 x 5`, `musl 1,336u`, `rad 5/5 + 8/8`, and `san` ASan+UBSan+LSan including `wf_opt_test_san`).
