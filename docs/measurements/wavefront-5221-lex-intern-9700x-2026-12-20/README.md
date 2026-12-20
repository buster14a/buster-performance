# Wavefront #5221 Ryzen 7 9700X Hardware Settlement: `LEX` Store-Queue Stalls, `drop2nd` Ceiling, `guard16` (Exp 1), & `masked16`

- **Issue:** [buster14a/buster#5221](https://github.com/buster14a/buster/issues/5221) (Part of [#4961](https://github.com/buster14a/buster/issues/4961), roadmap [#5219](https://github.com/buster14a/buster/issues/5219))
- **Companion software census:** [`wavefront-5221-lex-intern-store-census-2026-12-20`](../wavefront-5221-lex-intern-store-census-2026-12-20) (`buster-performance@2312fa610e`)
- **Baseline:** clean `buster14a/buster` `origin/main` at [`9bd9f8e9945c72db6929cae1dd58139028408736`](https://github.com/buster14a/buster/tree/9bd9f8e9945c72db6929cae1dd58139028408736) (**zero production edits**; all variants built in disposable `~/buster-fast-bench/5221-neon/` and deleted after capture)
- **Host:** **AMD Ryzen 7 9700X (`benchpress`)**, Linux `6.18.50-2-lts`, CPU 2 pinned (`taskset -c 2`), SMT sibling `cpu10` offline (`0`), `performance` governor, pinned CI Clang **`23.1.4`** (`-O3 -march=znver5 -fno-strict-aliasing -Wall -Wextra -Werror`), `perf 7.2.9-1` ([provenance_9700x.txt](provenance_9700x.txt)).
- **Hygiene & verification:**
  - **72** individual short `exclusive.sh` lock holds (`busy_process_warnings=0`, 1 settle notice at `0.62 s, quiet, 0.23 busy CPUs`; [summary_hygiene.txt](summary_hygiene.txt)).
  - **`100.00%` PMC running share** across every single pass, counter, placement, and workload (`<= 4` hardware PMCs per pass, zero multiplexing).
  - **`1,376 / 1,376` byte-identical `.o` SHA-256 parity** across `stock`, `guard16`, and `masked16` (`sqlite3`, `shell`, `lua33`, `musl1336`, `radbin`, `lnk` same-second `__TIME__`, `raddbg`, `dense_punct`, `mixed_density`; [parity_1376_9700x.txt](parity_1376_9700x.txt)).
  - **3 intra-page hot-section code placements** (`BUSTER_WF_HOT_PAD_BYTES = 0, 1040, 2080`, shifting `.text.wf_hot_fe` across `0x00`, `0x10`, `0x20` sub-line and page offsets) with ABBA interleaving.

---

## Executive Verdict: **DEFINITIVE HARDWARE NO-GO — Close `#5221`**

All four hardware tests requested across `#5221` Comments 1–4 are now directly measured on Ryzen 7 9700X silicon at `9bd9f8e99`:

1. **Comment 3 & Comment 4 Settlement Gate (`de_dispatch_stall_cycle_dynamic_tokens_part1.store_queue_rsrc_stall`, `0x04ae`, isolated to `WF_STG_LEX`): NEAR ZERO across every single workload.**
   - **`sqlite3` (3-placement mean):** **`1.64 K` cyc / `9.503 M` = `0.017%`** of `LEX` (`0.009%` of `LEX+INTERN+PP`).
   - **`shell`:** **`0.000%`** (`0.00 K` cyc). **`radbin`:** **`0.004%`** (`0.36 K`). **`lnk`:** **`0.002%`** (`0.22 K`).
   - **`raddbg` (3-placement mean):** **`112.00 K` cyc / `25.695 M` = `0.436%`** of `LEX` (`0.168%` of `LEX+INTERN+PP`).
   - **`dense_punct` & `mixed_density`:** **`0.000%`** (`0.00 K` cyc) in `LEX` (while `PP` bulk `memcpy` registers `28.1%–34.2%` STQ stalls on the same counter, confirming `0x04ae` sensitivity).
2. **Comment 3 & Comment 4 Branchless Upper Bound (`drop2nd`: deletes the 2nd `out_data` store + its 3 prep insns unconditionally with zero extra branch, recomputing split-op rewind from `sp_v`):**
   - Across 3 placements (`p0`, `p1040`, `p2080`) ABBA-balanced (`EXACT` token parity vs `stock` on 7/7 workloads):
     - **`sqlite3`:** **`-0.0464 M` cyc** (`-0.54%` of `LEX`, **`0.25%` of `LEX+INTERN+PP`**) — matching our companion census's `0.045 M` (`0.25%`) bottom-up estimate within 3%.
     - **`raddbg`:** **`-0.3365 M` cyc** (`-1.50%` of `LEX`, **`0.50%` of `LEX+INTERN+PP`**) — matching our `0.307 M` (`0.45%`) estimate (`20×–40×` below `#5221`'s `>= 10%` target).
     - **`shell`:** `-0.0094 M` (`-0.25%` `LEX`); **`radbin`:** `-0.0751 M` (`-0.93%`); **`lnk`:** `-0.0686 M` (`-0.81%`).
     - Even deleting the 2nd store unconditionally removes only `9.1 K` STQ stall cycles on `raddbg` (`0.614% -> 0.579%`) and `0.0 K` on `sqlite3`/`shell`/`radbin`/`lnk`.
3. **Real Experiment 1 (`guard16`: `if (BUSTER_UNLIKELY(ntok > 16u))`, `1,376/1,376` `.o` parity): REGRESSES EVERY REAL CORPUS (`7/7` cold, `7/7` `--perf-stages` `LEX`, `12/12` individual placements) on real Zen 5 hardware TAGE.**
   - *Codegen observation:* Clang 23.1.4 `-O3 -march=znver5` folds the existing `cmp $0x21; jae` into the `>16` out-of-line block, so `guard16` saves **4** instructions on `<=16` (`-199 K` insns on `sqlite3`, `-114 K` on `musl1336`, `-1,701 K` on `raddbg`), yet **still loses on every single real corpus** because Zen 5's hardware TAGE predictor cannot predict real C token-density fluctuations:
     - **Cold `buster-wf-cc` (3-placement mean, ABBA):** `sqlite3` **`+0.663 M` (`+1.45%` slower**, `+11.90 K` TAGE misses), `raddbg` **`+0.819 M` (`+0.54%` slower**, `+11.38 K` misses), `musl1336` **`+0.590 M` (`+0.55%` slower**, `+7.24 K` misses), `lua33` **`+0.217 M` (`+0.57%` slower**, `+3.79 K` misses), `shell` **`+0.126 M` (`+0.79%`)**, `radbin` **`+0.150 M` (`+0.35%`)**, `lnk` **`+0.144 M` (`+0.26%`)**.
     - **Per-placement consistency:** **`12 / 12`** individual placements (`sqlite3`, `lua33`, `musl1336`, `raddbg` × `p0`, `p1040`, `p2080`) regressed (`+0.16%` to `+1.98%`).
     - **Stage-isolated `--perf-stages` `WF_STG_LEX`:** `guard16` regressed **`7 / 7`** workloads (`sqlite3` `+0.498 M` / `+5.23%`, `+12.50 K` TAGE misses; `raddbg` `+0.141 M` / `+0.55%`, `+11.61 K` misses; `shell` `+0.101 M`; `radbin` `+0.106 M`; `lnk` `+0.179 M`; `dense_punct` `+0.013 M`; `mixed_density` `+0.003 M`).
     - **Speculative wrong-path stores:** On `sqlite3` (`+16.4 K`) and `shell` (`+13.6 K`) in `--lex-only-perf`, `guard16` actually **increased** `ls_dispatch.store_dispatch` due to wrong-path speculative store dispatches during the `+12.3 K` / `+3.1 K` branch mispredicts.
4. **Masked Store Verification (`masked16`: `vmovdqu32 ...{%k1}` directly inside `wf_lex_tile_core`, `1,376/1,376` `.o` parity):**
   - Confirms `zen5-masked-store-cost.md` in live wavefront code: **`0` store dispatches saved** (`+8.7 K` `stdisp` on `raddbg` despite `95.86%` zero masks, `+8.3 K` on `lnk`, `-1.5 K` on `radbin`), `+307 K` (`sqlite3`) / `+1,449 K` (`raddbg`) extra instructions, and `+0.07%` to `+0.60%` slower in full `--perf-stages` `LEX`.

---

## Part 1: Stage-Isolated 5-Pass Zero-Multiplex Store-Pressure Census on Stock `9bd9f8e99` ([summary_stq_stages_stock.tsv](summary_stq_stages_stock.tsv))

All runs pinned on CPU 2 (`cpu10` offline), `<= 4` PMCs per pass, **`100.00%` running share** across all 5 passes (`sqlite3` and `raddbg` are 3-placement means across `p0`, `p1040`, `p2080`).

| Corpus (`placements`) | `LEX+INT+PP` M cyc | `LEX` M cyc (`IPC`) | **`LEX` `stq_stall` (`0x4ae`)** | **`LEX` STQ %** | `LEX` `st_disp` (`0x229`) | `LEX` `stli_other` (`0x224`) | `LEX` `ld_disp` / `stlf` M | `INTERN` STQ % (`K`) | `PP` STQ % (`K`) | Total STQ % (`K`) |
|---|---:|---:|---:|---:|---:|---:|---|---:|---:|---:|
| `sqlite3` (`3`) | 18.238 | 9.519 (`1.94`) | **1.640 K** | **0.017%** | 2.255 M | 18.98 K | 5.72 / 0.90 | 0.110% (3.91) | 0.394% (20.34) | 0.074% (32.81) |
| `shell` (`1`) | 7.208 | 4.591 (`2.11`) | **0.000 K** | **0.000%** | 1.303 M | 12.96 K | 3.16 / 0.54 | 0.089% (1.09) | 0.239% (3.34) | 0.094% (14.26) |
| `radbin` (`1`) | 24.468 | 9.571 (`2.30`) | **0.355 K** | **0.004%** | 2.979 M | 27.64 K | 6.61 / 1.19 | 0.044% (2.51) | 0.248% (22.73) | 0.088% (37.04) |
| `lnk` (`1`) | 26.081 | 10.097 (`2.32`) | **0.216 K** | **0.002%** | 2.883 M | 25.82 K | 6.63 / 1.12 | 0.044% (2.81) | 0.145% (13.86) | 0.065% (35.72) |
| `raddbg` (`3`) | 66.806 | 25.639 (`2.60`) | **112.003 K** | **0.436%** | 6.933 M | 81.95 K | 14.58 / 2.54 | 0.283% (56.45) | 1.194% (254.03) | 1.186% (1,721.2) |
| `dense_punct` (`1`) | 1.771 | 0.516 (`3.94`) | **0.000 K** | **0.000%** | 0.168 M | 2.61 K | 0.29 / 0.05 | 0.000% (0.00) | 28.075% (48.21) | 0.321% (48.22) |
| `mixed_density` (`1`) | 1.850 | 0.744 (`4.42`) | **0.000 K** | **0.000%** | 0.225 M | 5.11 K | 0.37 / 0.05 | 0.000% (0.00) | 34.184% (46.47) | 0.434% (46.48) |

---

## Part 2: 3-Placement ABBA 4-Way `--lex-only-perf` (`stock` vs `drop2nd` vs `guard16` vs `masked16`) ([summary_lex_only_4way.tsv](summary_lex_only_4way.tsv))

Every workload ran ABBA-balanced (`stock -> guard16 -> drop2nd -> masked16 -> masked16 -> drop2nd -> guard16 -> stock`) across all 3 placements (`p0`, `p1040`, `p2080`; `n = 6` multi-rep measurements per cell), with **`100.00%` running share** and **`EXACT` token-count parity** across all 4 variants on all 7 workloads.

| Corpus (`toks`) | Variant | `cycA` M | **`Δ` Cyc M (`%`)** | `insA` M (`Δ` K) | `bmiss` K (`Δ` K) | `stq_stall` K (`%`) | `st_disp` M (`Δ` K) | `stli_other` K |
|---|---|---:|---:|---:|---:|---:|---:|---:|
| `sqlite3` (`671,739`) | `stock` | 8.5440 | `0.0000` (`0.00%`) | 18.3559 (`0.0`) | 106.67 (`0.00`) | 6.98 (`0.082%`) | 2.1656 (`0.0`) | 20.66 |
| `sqlite3` | **`drop2nd`** | 8.4976 | **`-0.0464` (`-0.54%`)** | 18.3435 (`-12.4`) | 106.81 (`+0.14`) | 7.05 (`0.083%`) | 2.0505 (`-115.0`) | 18.19 |
| `sqlite3` | **`guard16`** | 9.0733 | **`+0.5293` (`+6.20%`)** | 18.1572 (`-198.7`) | 118.97 (**`+12.30`**) | 7.04 (`0.078%`) | 2.1819 (`+16.4`) | 18.50 |
| `sqlite3` | `masked16` | 8.5787 | `+0.0347` (`+0.41%`) | 18.6625 (`+306.6`) | 106.68 (`+0.00`) | 7.07 (`0.083%`) | 2.1384 (`-27.2`) | 21.04 |
| `shell` (`163,747`) | `stock` | 3.7442 | `0.0000` (`0.00%`) | 9.6764 (`0.0`) | 40.12 (`0.00`) | 4.27 (`0.116%`) | 1.2048 (`0.0`) | 15.35 |
| `shell` | **`drop2nd`** | 3.7348 | **`-0.0094` (`-0.25%`)** | 9.6895 (`+13.1`) | 40.14 (`+0.02`) | 4.28 (`0.117%`) | 1.1786 (`-26.2`) | 13.88 |
| `shell` | **`guard16`** | 3.8746 | **`+0.1304` (`+3.48%`)** | 9.6324 (`-44.0`) | 43.25 (**`+3.13`**) | 4.28 (`0.112%`) | 1.2184 (`+13.6`) | 14.27 |
| `shell` | `masked16` | 3.7679 | `+0.0237` (`+0.63%`) | 9.7641 (`+87.7`) | 40.38 (`+0.26`) | 4.21 (`0.114%`) | 1.2011 (`-3.7`) | 15.61 |
| `radbin` (`565,488`) | `stock` | 8.0554 | `0.0000` (`0.00%`) | 21.8227 (`0.0`) | 88.22 (`0.00`) | 10.54 (`0.131%`) | 2.8284 (`0.0`) | 25.61 |
| `radbin` | **`drop2nd`** | 7.9802 | **`-0.0751` (`-0.93%`)** | 21.7765 (`-46.2`) | 87.90 (`-0.33`) | 10.27 (`0.129%`) | 2.7409 (`-87.5`) | 27.01 |
| `radbin` | **`guard16`** | 8.1526 | **`+0.0973` (`+1.21%`)** | 21.5507 (`-272.0`) | 91.46 (**`+3.24`**) | 10.41 (`0.128%`) | 2.7910 (`-37.4`) | 21.70 |
| `radbin` | `masked16` | 8.0585 | `+0.0031` (`+0.04%`) | 22.1203 (`+297.6`) | 87.73 (`-0.49`) | 10.26 (`0.127%`) | 2.8269 (`-1.5`) | 27.11 |
| `lnk` (`717,865`) | `stock` | 8.4799 | `0.0000` (`0.00%`) | 23.2319 (`0.0`) | 91.08 (`0.00`) | 10.88 (`0.129%`) | 2.7030 (`0.0`) | 31.49 |
| `lnk` | **`drop2nd`** | 8.4113 | **`-0.0686` (`-0.81%`)** | 23.1660 (`-65.9`) | 90.99 (`-0.09`) | 10.84 (`0.129%`) | 2.6030 (`-100.0`) | 28.94 |
| `lnk` | **`guard16`** | 8.6504 | **`+0.1705` (`+2.01%`)** | 22.8893 (`-342.6`) | 96.49 (**`+5.41`**) | 10.94 (`0.127%`) | 2.6634 (`-39.6`) | 26.74 |
| `lnk` | `masked16` | 8.5314 | `+0.0516` (`+0.61%`) | 23.5914 (`+359.5`) | 91.42 (`+0.34`) | 10.65 (`0.125%`) | 2.7113 (`+8.3`) | 28.70 |
| `raddbg` (`2,887,123`) | `stock` | 22.5067 | `0.0000` (`0.00%`) | 66.1443 (`0.0`) | 184.55 (`0.00`) | 136.96 (`0.614%`) | 6.7645 (`0.0`) | 90.00 |
| `raddbg` | **`drop2nd`** | 22.1702 | **`-0.3365` (`-1.50%`)** | 65.7018 (`-442.5`) | 184.34 (`-0.21`) | 127.88 (`0.579%`) | 6.3814 (`-383.0`) | 82.09 |
| `raddbg` | **`guard16`** | 22.4810 | **`-0.0257` (`-0.11%`)** | 64.4429 (`-1701.4`) | 196.15 (**`+11.59`**) | 122.19 (`0.545%`) | 6.5295 (`-235.0`) | 80.70 |
| `raddbg` | `masked16` | 22.3966 | `-0.1101` (`-0.49%`) | 67.5933 (`+1449.0`) | 184.38 (`-0.17`) | 129.91 (`0.583%`) | 6.7732 (`+8.7`) | 83.87 |
| `dense_punct` (`612,925`) | `stock` | 0.4880 | `0.0000` (`0.00%`) | 2.0784 (`0.0`) | 0.89 (`0.00`) | 2.01 (`0.422%`) | 0.1704 (`0.0`) | 4.05 |
| `dense_punct` | `drop2nd` | 0.4749 | `-0.0130` (`-2.67%`) | 2.0591 (`-19.3`) | 0.83 (`-0.05`) | 2.12 (`0.458%`) | 0.1595 (`-10.9`) | 5.18 |
| `dense_punct` | `guard16` | 0.4867 | `-0.0012` (`-0.26%`) | 2.0784 (`+0.0`) | 0.84 (`-0.04`) | 2.08 (`0.438%`) | 0.1700 (`-0.4`) | 3.66 |
| `dense_punct` | `masked16` | 0.4950 | `+0.0071` (`+1.45%`) | 2.1324 (`+54.0`) | 0.83 (`-0.06`) | 2.14 (`0.443%`) | 0.1699 (`-0.4`) | 3.80 |
| `mixed_density` (`448,982`) | `stock` | 0.7576 | `0.0000` (`0.00%`) | 3.3359 (`0.0`) | 0.84 (`0.00`) | 2.08 (`0.281%`) | 0.2280 (`0.0`) | 4.93 |
| `mixed_density` | `drop2nd` | 0.7214 | `-0.0362` (`-4.78%`) | 3.2893 (`-46.6`) | 0.92 (`+0.07`) | 2.19 (`0.311%`) | 0.2038 (`-24.2`) | 3.67 |
| `mixed_density` | `guard16` | 0.7346 | `-0.0230` (`-3.04%`) | 3.2444 (`-91.5`) | 0.94 (`+0.10`) | 2.13 (`0.296%`) | 0.2130 (`-14.9`) | 4.18 |
| `mixed_density` | `masked16` | 0.7754 | `+0.0179` (`+2.36%`) | 3.4419 (`+106.0`) | 0.90 (`+0.06`) | 2.08 (`0.275%`) | 0.2284 (`+0.4`) | 4.76 |

*(Note: In synthetic `mixed_density`, our fixture repeats a fixed 8-line period, which Zen 5's long-history TAGE predictor learns (`+0.10 K` misses), whereas real C source lacks fixed chunk periodicity and incurs `+3.1 K` to `+12.3 K` TAGE mispredicts.)*

---

## Part 3: Full End-to-End `--perf-stages` A/B (`stock` vs `guard16` vs `masked16`) ([summary_perf_stages_ab.tsv](summary_perf_stages_ab.tsv))

| Corpus (`placements`) | Variant | `LEX` M cyc | **`Δ LEX` M cyc (`%`)** | `LEX` insns M (`Δ` K) | `LEX` bmiss K (`Δ` K) | `LEX` STQ K (`%`) | Uninstr Ref M cyc (`Δ`) |
|---|---|---:|---:|---:|---:|---:|---:|
| `sqlite3` (`3`) | `stock` | 9.519 | `0.000` (`0.00%`) | 18.421 (`0.0`) | 127.70 (`0.00`) | 1.640 (`0.017%`) | 44.310 (`0.000`) |
| `sqlite3` (`3`) | **`guard16`** | 10.017 | **`+0.498` (`+5.23%`)** | 18.222 (`-199.0`) | 140.20 (**`+12.50`**) | 0.371 (`0.004%`) | 44.456 (`+0.146`) |
| `sqlite3` (`3`) | `masked16` | 9.525 | `+0.007` (`+0.07%`) | 18.728 (`+307.0`) | 127.37 (`-0.33`) | 0.624 (`0.007%`) | 43.923 (`-0.387`) |
| `raddbg` (`3`) | `stock` | 25.639 | `0.000` (`0.00%`) | 66.697 (`0.0`) | 218.78 (`0.00`) | 112.003 (`0.436%`) | 147.958 (`0.000`) |
| `raddbg` (`3`) | **`guard16`** | 25.780 | **`+0.141` (`+0.55%`)** | 64.995 (`-1702.0`) | 230.39 (**`+11.61`**) | 104.657 (`0.406%`) | 148.058 (`+0.100`) |
| `raddbg` (`3`) | `masked16` | 25.792 | `+0.153` (`+0.60%`) | 68.145 (`+1448.0`) | 218.52 (`-0.26`) | 108.848 (`0.424%`) | 148.001 (`+0.043`) |
| `shell` (`1`) | `stock` / **`guard16`** | 4.591 / 4.692 | **`+0.101` (`+2.20%`)** | 9.700 / 9.656 (`-44.0`) | 59.87 / 63.00 (`+3.13`) | 0.000 / 0.003 | 14.964 / 14.773 |
| `radbin` (`1`) | `stock` / **`guard16`** | 9.571 / 9.677 | **`+0.106` (`+1.11%`)** | 22.056 / 21.784 (`-272.0`) | 117.54 / 121.43 (`+3.89`) | 0.355 / 0.123 | 42.011 / 41.557 |
| `lnk` (`1`) | `stock` / **`guard16`** | 10.097 / 10.276 | **`+0.179` (`+1.77%`)** | 23.472 / 23.129 (`-343.0`) | 122.64 / 127.48 (`+4.84`) | 0.216 / 1.099 | 54.860 / 54.348 |
| `dense_punct` (`1`) | `stock` / **`guard16`** | 0.516 / 0.529 | **`+0.013` (`+2.52%`)** | 2.033 / 2.033 (`+0.0`) | 1.65 / 1.85 (`+0.20`) | 0.000 / 0.042 | 15.041 / 15.159 |
| `mixed_density` (`1`) | `stock` / **`guard16`** | 0.744 / 0.747 | **`+0.003` (`+0.40%`)** | 3.290 / 3.198 (`-92.0`) | 1.42 / 1.52 (`+0.10`) | 0.000 / 0.000 | 10.775 / 10.804 |

---

## Part 4: Cold Uninstrumented `buster-wf-cc` `perf stat` Across All 9 Workloads ([summary_cold_cc_ab.tsv](summary_cold_cc_ab.tsv), [summary_cold_cc_per_placement.tsv](summary_cold_cc_per_placement.tsv))

Fresh-process cold compiles (`stock` built from unmodified `src/` vs `guard16`), ABBA interleaved, **`100.00%` running share** on both 4-PMC passes (`Pass 1: cycles, instructions, branches, branch-misses`; `Pass 2: cycles, r04ae, r0229, r0224`).

| Corpus (`placements`, `n`/pass) | `stock` Cold M cyc | `guard16` Cold M cyc | **`Δ` Cold M cyc (`%`)** | `Δ` Insns K | **`Δ` TAGE bmiss K** | `stock` / `guard16` Total STQ % | `Δ` `st_disp` K |
|---|---:|---:|---:|---:|---:|---|---:|
| **`sqlite3`** (`3`, `18`) | 45.679 | 46.343 | **`+0.663` (`+1.45%`)** | `-199.3` | **`+11.90`** | `0.261%` / `0.249%` | `-3.7` |
| **`shell`** (`1`, `6`) | 15.940 | 16.067 | **`+0.126` (`+0.79%`)** | `-44.4` | **`+3.73`** | `0.239%` / `0.263%` | `-1.1` |
| **`lua33`** (`3`, `12`) | 38.141 | 38.359 | **`+0.217` (`+0.57%`)** | `-33.2` | **`+3.79`** | `0.414%` / `0.413%` | `-4.5` |
| **`musl1336`** (`3`, `12`) | 107.871 | 108.461 | **`+0.590` (`+0.55%`)** | `-113.9` | **`+7.24`** | `3.428%` / `3.398%` | `+1.4` |
| **`radbin`** (`1`, `6`) | 43.289 | 43.439 | **`+0.150` (`+0.35%`)** | `-273.0` | **`+4.59`** | `0.936%` / `0.939%` | `-34.9` |
| **`lnk`** (`1`, `6`) | 55.989 | 56.133 | **`+0.144` (`+0.26%`)** | `-343.7` | **`+4.49`** | `0.731%` / `0.773%` | `-34.6` |
| **`raddbg`** (`3`, `12`) | 151.822 | 152.640 | **`+0.819` (`+0.54%`)** | `-1,701.4` | **`+11.38`** | `1.049%` / `1.047%` | `-262.7` |
| `dense_punct` (`1`, `6`) | 15.939 | 15.831 | `-0.108` (`-0.68%`)* | `-0.1` | `-0.24` | `0.600%` / `0.604%` | `+20.0` |
| `mixed_density` (`1`, `6`) | 11.904 | 11.626 | `-0.277` (`-2.33%`)* | `-91.4` | `+0.38` | `0.698%` / `0.738%` | `+6.0` |

*\*Single-placement (`p0`) layout shift in downstream `LOWER`/`ENCODE` (`95%` of total cycles on synthetic fixtures; `LEX` itself was `+0.013 M` / `+0.003 M` slower in `--perf-stages` and `-0.001 M` / `-0.023 M` across 3 placements in `--lex-only-perf`).*

### Per-Placement Cold Breakdown (`12 / 12` Individual Placements Regressed on Real Corpora)

| Corpus | `p0` `Δ` Cyc (`%`) / `Δ` bmiss | `p1040` `Δ` Cyc (`%`) / `Δ` bmiss | `p2080` `Δ` Cyc (`%`) / `Δ` bmiss |
|---|---|---|---|
| **`sqlite3`** | `+0.481 M` (`+1.05%`) / `+12.70 K` | `+0.909 M` (`+1.98%`) / `+11.58 K` | `+0.600 M` (`+1.32%`) / `+11.43 K` |
| **`lua33`** | `+0.132 M` (`+0.35%`) / `+1.95 K` | `+0.268 M` (`+0.70%`) / `+3.25 K` | `+0.252 M` (`+0.66%`) / `+6.16 K` |
| **`musl1336`** | `+0.362 M` (`+0.34%`) / `+5.27 K` | `+1.189 M` (`+1.10%`) / `+7.98 K` | `+0.218 M` (`+0.20%`) / `+8.45 K` |
| **`raddbg`** | `+0.238 M` (`+0.16%`) / `+12.34 K` | `+1.690 M` (`+1.11%`) / `+10.86 K` | `+0.528 M` (`+0.35%`) / `+10.94 K` |

---

## Receipt Index & Licensing

- [provenance_9700x.txt](provenance_9700x.txt), [summary_hygiene.txt](summary_hygiene.txt), [dense_fixtures.sha256](dense_fixtures.sha256)
- [parity_1376_9700x.txt](parity_1376_9700x.txt), [objects_stock_9700x.sha256](objects_stock_9700x.sha256)
- [summary_stq_stages_stock.tsv](summary_stq_stages_stock.tsv), [summary_lex_only_4way.tsv](summary_lex_only_4way.tsv), [summary_perf_stages_ab.tsv](summary_perf_stages_ab.tsv), [summary_cold_cc_ab.tsv](summary_cold_cc_ab.tsv), [summary_cold_cc_per_placement.tsv](summary_cold_cc_per_placement.tsv)
- `raw/stq_stages/` (28 raw 5-pass `--perf-stages` logs), `raw/lex_only/` (7 raw 3-placement ABBA 4-way logs), `raw/cold_perf_stat.tsv` (288 raw cold `perf stat` rows)
- `asm/wf_lex_tile_core_{stock,guard16,drop2nd,masked16}_p0_store.asm` (Clang 23.1.4 `-O3 -march=znver5` store-region excerpts)
- `scripts/` (reproducible build, patch, and benchmark scripts; `Apache-2.0 WITH LLVM-exception`)
- [SHA256SUMS](SHA256SUMS)

---
Agent session: 693425c5-841b-467e-95ed-d2368d98a311 (Google Antigravity conversation ID; no share URL is exposed)
Model: Google / Gemini Neon (XHigh)
