# Wavefront `#5698` Step 0 Census: Per-Unit L1I Misses on `musl1336` & Stage-Window Feasibility (Zen 5 / 9700X)

- **Issue:** [buster14a/buster#5698](https://github.com/buster14a/buster/issues/5698) (Part of `#4961`)
- **Commit measured:** `buster14a/buster@b1cd5177b4efd3f8c879055c8e9cbb566bf7f6d6` (clean `git archive`; **0 production edits**)
- **Host:** `benchpress` (AMD Ryzen 7 9700X, Zen 5, Linux `6.18.50-2-lts`, `taskset -c 2`, `cpu10` offline, `performance` governor, Clang `23.1.4`, two short `exclusive.sh` holds: build + 4 s census hold, 0 busy processes, 0 slow settles)
- **Measurement integrity:**
  - Exact `.o` SHA-256 parity (`stock` vs `buster-wf-cc-unit` vs `buster-wf-cc-stages`): **`1,336 / 1,336`** (`sha256=2519b40b1456221f...`, [`raw/parity_summary.txt`](raw/parity_summary.txt)).
  - `.text` size identity between stock `buster-wf-cc` and `buster-wf-cc-unit` (`BUSTER_WF_ENABLE_TRACE=0`): **`0x1ae0ad` B** (`1,761,453` B) exact match.
  - Non-multiplexed 4-PMC passes: **`100.00%` running share** across all 30 `perf stat -j` files, all 1,336 unit rows (`TRACE=0`), and all 13,360 unit × stage rows (`TRACE=1`).
  - Cross-pass determinism: `max |insns(pass1) - insns(pass2)| = 1` instruction across all 1,336 units.
  - `#5789` physical-frame control: stock `buster-wf-cc` measured across 3 distinct file copies (`orig`, `c1`, `c2`) on both `sqlite3.c` and `musl1336`, using **both** `#5698`'s written legacy event (`L1-icache-load-misses:u` = raw `0x81`) and Zen 5's documented IC events (`ic_tag_hit_miss.instruction_cache_miss:u`, `ic_cache_fill_l2:u`, `ic_cache_fill_sys:u`, `l2_cache_req_stat.ic_access_in_l2:u`, `op_cache_hit_miss.op_cache_miss:u`).

---

## Executive Summary & Kill-Criterion Verdict

1. **Step 0 Verdict — HOLDS (Kill criterion does NOT fire):**
   - On `#5698`'s written event (`L1-icache-load-misses:u` / `0x81`, current `main` `b1cd5177`), fitting `misses = a + b × instructions` over all 1,336 units gives:
     - **Clean unit-boundary probe (`TRACE=0`, production engine code, zero mid-unit syscalls):** **`a = 327.0 ± 18.8` misses/unit**, `b = 3.762 / 1k insns` (vs `sqlite3.c` `3.393 / 1k`), `R² = 0.8236`, **`a × 1,336 = 436.8 K`** = **`82.5%` of current `main`'s `529.5 K` excess** (**`84.2%`** of `#5698`'s `519 K`). Kill threshold was `a < 194` (`< 50%`); `a = 327.0` clears it by **`+7.1 SE` (`1.69×`)**.
     - **Per-stage probe (`TRACE=1`, `--perf-stages` active as `#5698` wrote):** **`a = 379.2 ± 22.0`**, `b = 4.308 / 1k`, `R² = 0.8274`, **`a × 1,336 = 506.6 K`** (**`95.7%`** of current `main`'s excess). Note: `--perf-stages`'s `119,654` mid-unit `read()` syscalls inflate `0x81` by `+20.6%` and `ic_cache_fill_l2` by `+27.9%`; the clean `TRACE=0` probe (`+1.3%..+3.4%` vs stock) is authoritative.
   - **Confirmed on every documented Zen 5 IC & Op-Cache event (free of `#5789`'s `0x81` frame-colour artifact, `TRACE=0`):**
     - `ic_cache_fill_l2:u` (64 B IC refills from L2): **`a = 1,921.6 ± 82.3` fills/unit** (`a × 1,336 = 2,567.3 K` = **`81.4%`** of `3,154.4 K` excess; even robust Huber `a = 1,568.5` = `66.4%` and Theil-Sen `a = 1,241.3` = `52.6%` clear 50%).
     - `ic_cache_fill_l2 + ic_cache_fill_sys`: **`a = 1,985.3 ± 92.2`** (**`74.1%`** of `3,577.4 K` excess).
     - `l2_cache_req_stat.ic_access_in_l2:u`: **`a = 1,994.4 ± 91.7`** (**`74.5%`** of `3,576.6 K` excess).
     - `ic_tag_hit_miss.instruction_cache_miss:u`: **`a = 2,655.6 ± 177.7`** (**`64.6%`** of `5,489.8 K` excess).
     - `op_cache_hit_miss.op_cache_miss:u`: **`a = 4,252.5 ± 279.8`** (`b = 61.85 / 1k` vs `sqlite3.c` `59.84 / 1k`; `a × 1,336 = 5,681.3 K` = **`103.9%`** of `5,468.0 K` excess).
   - **Direct physical proof (`repeat-20×` control):** Compiling musl's tiniest 1-function, 18-token file (`src/stdlib/abs.c`, `8,679` insns, `sticky`, 20th consecutive identical repeat, `13` branch misses, `0` L2 IC misses) still causes **`828` L2 64 B IC fills (`53.0 KiB > 32 KiB L1I`)**, `1,030` IC tag misses, `102` `0x81` misses, and `1,262` Op-Cache misses on every unit. Even a minimal unit walks through > 32 KiB of distinct stage text and evicts L1I once per unit.
2. **Honest Bottom-Up Zen 5 Cycle Ceiling (`R² = 0.9916`):**
   - Multiple regression across all 1,336 units (`TRACE=0`):
     `cycles_u = -2,233 + 0.2120 * insns + 32.86 * bmiss + 2.17 * ic_fill_l2 + 13.32 * ic_fill_sys` (`R² = 0.9916`; `fe_no_ops` `R² = 0.9962`).
   - Because Zen 5's OoO + L2 IC prefetcher hides most L2 refill latency, each 64 B L2 IC fill costs **`2.17 cycles`** marginal (`13.32 cycles` for L3/system fills; `12.92 cycles` per legacy `0x81` event).
   - **Hard upper bound (eliminating 100% of the per-unit intercept across all stages at zero added cost):** `2.567 M × 2.17` (`5.57 M`) + `0.085 M × 13.32` (`1.13 M`) = **`5.6–6.7 M` user cycles** OLS (`3.7–4.6 M` Huber) out of `112.8 M` `cycles:u` (`139.0 M` cold total including `26.2 M` `cycles:k`).
   - **Realistic net ceiling for a small-unit 2/3-wave stage window (`<= 4,096` tokens, `90.3%` of units, `71.3%` of `ic_fill_l2`):** removing 40–65% of cross-stage L1I eviction (`~2.2–3.7 M` cyc) minus L2 token-stream buffering cost (`~0.6–1.5 M` cyc) nets **`~1.0–2.5 M` cycles (`0.9–2.2%` of `musl1336` `cycles:u`, `0.7–1.8%` of cold total, `0.00 M` on single-TU `0C`)**.
3. **Adjacent Observation (outside `#5698` scope):** In `musl1336`, `477` units hit an already-captured preamble non-consecutively (`restored` paid `17,006` mean cycles in `OTHER` vs `4,479` for `sticky` — a `~6.0 M` cycle gap, larger than the net stage-windowing ceiling). And `C5` code-size reduction shrinks both single-TU `0C` (`sqlite3.c`, `raddbg_main.c`) and batch corpora simultaneously.

---

## 1. Current `main` (`b1cd5177`) Stock `buster-wf-cc` Baseline & `#5789` 3-Copy Audit

Measured with `taskset -c 2 perf stat -j -r 5` (`<= 4` HW PMCs per pass, `100.00%` running share on every line; raw JSONs in [`raw/stat/`](raw/stat/)). `c1` and `c2` are fresh `cp --reflink=never` copies in `/dev/shm`.

| Corpus / File | `cyc:u` (M) | `cyc:k` (M) | `insns:u` (M) | IPC | `0x81` (K) | `0x81`/1k | `icTagM` (K) | `icTag`/1k | `icL2` (K) | `icL2`/1k | `icSys` (K) | `opCM` (K) | `feNoOp` (M) |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| `sqlite3` / `orig` | 45.535 | 3.642 | 102.578 | 2.25 | **389.8** | 3.80 | 3,333.1 | 32.49 | 1,242.9 | 12.12 | 101.6 | 6,143.3 | 169.75 |
| `sqlite3` / `c1` | 45.776 | 3.642 | 102.578 | 2.24 | 326.9 | 3.19 | 3,372.7 | 32.88 | 1,266.5 | 12.35 | 95.8 | 6,127.0 | 168.25 |
| `sqlite3` / `c2` | 45.870 | 3.654 | 102.578 | 2.24 | 327.4 | 3.19 | 3,399.2 | 33.14 | 1,268.9 | 12.37 | 106.1 | 6,144.1 | 168.92 |
| `musl1336` / `orig` | 112.518 | 26.327 | 283.536 | 2.52 | 1,481.9 | 5.23 | 14,752.2 | 52.03 | 6,629.2 | 23.38 | 674.0 | 22,397.1 | 411.48 |
| `musl1336` / `c1` | 113.257 | 25.950 | 283.538 | 2.50 | 1,463.6 | 5.16 | 14,848.9 | 52.37 | 6,700.2 | 23.63 | 667.6 | 22,489.7 | 412.67 |
| `musl1336` / `c2` | 112.720 | 26.264 | 283.538 | 2.52 | 1,529.1 | 5.39 | 14,799.7 | 52.20 | 6,577.4 | 23.20 | 766.2 | 22,417.0 | 414.80 |
| `musl` / `unit_plain` | 114.439 | — | 283.859 | 2.48 | 1,478.6 | 5.21 | 15,160.0 | 53.41 | 6,787.5 | 23.91 | 668.0 | 23,095.1 | 418.85 |
| `musl` / `stages_plain` | 113.849 | — | 285.027 | 2.50 | 1,451.2 | 5.09 | 15,156.0 | 53.17 | 6,874.6 | 24.12 | 627.5 | 22,880.1 | 412.60 |

Note `#5789` confirmation: `0x81` on `sqlite3` jumps from `327 K` (`c1`/`c2`) to `390 K` (`orig`, `+19%`) across copies of the exact same binary, whereas `ic_tag_hit_miss.instruction_cache_miss` and `ic_cache_fill_l2` stay within `±1.0%`. Using the 3-copy means gives current `main`'s excess over `sqlite3.c`'s rate:

| Metric | `sqlite3` / 1k insns | `musl1336` / 1k insns | Ratio | `musl1336` total (K) | Excess over `sqlite3` rate (K) | 50% kill threshold (`a`/unit) |
|---|---:|---:|---:|---:|---:|---:|
| `L1-icache-load-misses:u` (`0x81`, legacy) | 3.393 | 5.260 | **1.55×** | 1,491.5 | **529.5** | **198.2** (`#5698`: `194`) |
| `ic_tag_hit_miss.instruction_cache_miss:u` | 32.837 | 52.199 | **1.59×** | 14,800.3 | **5,489.8** | **2,054.6** |
| `ic_cache_fill_l2:u` (64 B from L2) | 12.278 | 23.403 | **1.91×** | 6,635.6 | **3,154.4** | **1,180.5** |
| `ic_cache_fill_sys:u` (64 B from L3/sys) | 0.986 | 2.478 | **2.51×** | 702.6 | **423.0** | **158.3** |
| `ic_cache_fill_l2 + ic_cache_fill_sys` | 13.264 | 25.881 | **1.95×** | 7,338.2 | **3,577.4** | **1,338.8** |
| `l2_cache_req_stat.ic_access_in_l2:u` | 13.301 | 25.915 | **1.95×** | 7,347.8 | **3,576.6** | **1,338.6** |
| `op_cache_hit_miss.op_cache_miss:u` | 59.839 | 79.124 | **1.32×** | 22,434.6 | **5,468.0** | **2,046.4** |

---

## 2. Instrumentation Overhead Audit (`TRACE=0` vs `TRACE=1` `--perf-stages` vs Stock)

| Metric | Stock `orig` | `TRACE=0` sum (`init`+1,336u) | `TRACE=0 / stock` | `TRACE=1` sum (`init`+1,336u) | `TRACE=1 / stock` |
|---|---:|---:|---:|---:|---:|
| `l1i_0x81_u` | 1,481,903 | 1,500,751 | **`1.0127`** | 1,786,885 | **`1.2058`** (`+20.6%`) |
| `ic_tag_miss_u` | 14,752,201 | 15,251,397 | **`1.0338`** | 17,827,704 | **`1.2085`** (`+20.9%`) |
| `ic_fill_l2_u` | 6,629,241 | 6,849,190 | **`1.0332`** | 8,479,509 | **`1.2791`** (`+27.9%`) |
| `ic_fill_sys_u` | 673,962 | 690,419 | **`1.0244`** | 622,957 | `0.9243` |
| `op_cache_miss_u` | 22,397,094 | 23,170,908 | **`1.0345`** | 28,656,424 | **`1.2795`** (`+28.0%`) |
| `cycles_u` | 112,518,300 | 116,349,423 | **`1.0340`** | 127,242,782 | **`1.1309`** (`+13.1%`) |

`buster-wf-cc-unit` (`TRACE=0`, one raw `read()` syscall at each unit boundary) preserves stock `buster-wf-cc`'s counters within `+1.3%..+3.4%`. By contrast, `buster-wf-cc-stages` (`TRACE=1`, `--perf-stages`) executes **`119,654` mid-unit `read()` syscalls** (~89.6/unit), which evict user code from L1I/Op-Cache and inflate `0x81` by `+20.6%` and `ic_cache_fill_l2` by `+27.9%`. Both sets of fits are reported below; `TRACE=0` is primary.

---

## 3. Primary Step 0 Fits: `misses = a + b × instructions` over all 1,336 musl Units

Per-unit medians of 3 cold runs (`min_running = 100.00%`; batch-sum CV = `0.15%` for `ic_tag_miss`, `0.20%` for `ic_fill_l2`, `1.50%` for `0x81`). Unit `insns:u` (`TRACE=0`): min `3,430`, p10 `18,006`, median `109,464`, mean `211,587`, p90 `559,556`, max `5,660,595`.

### 3.1 Clean Production Engine (`TRACE=0`, unit-boundary reads, [`out/musl1336_per_unit_trace0.tsv`](out/musl1336_per_unit_trace0.tsv))

| Metric | OLS `a` / unit | `± SE(a)` | OLS `b` (/1k) | `sqlite3` (/1k) | `R²` | `a × 1,336` (K) | `% total` | `% excess` | Huber `a` (`% ex`) | Theil-Sen `a` (`% ex`) | Kill check (`>= 50%`) |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---|
| **`l1i_0x81_u` (`#5698`)** | **`327.0`** | `18.8` | `3.762` | `3.393` | `0.8236` | **`436.8`** | `29.1%` | **`82.5%`** | `216.0` (`54.5%`) | `136.3` (`34.4%`) | **HOLDS** (`84.2%` of 519K) |
| **`ic_fill_l2_u`** | **`1,921.6`** | `82.3` | `15.144` | `12.278` | `0.7981` | **`2,567.3`** | `37.5%` | **`81.4%`** | `1,568.5` (`66.4%`) | `1,241.3` (`52.6%`) | **HOLDS** (OLS+Huber+TS) |
| **`ic_fill_total_u`** | **`1,985.3`** | `92.2` | `17.284` | `13.264` | `0.8042` | **`2,652.4`** | `35.2%` | **`74.1%`** | `1,554.1` (`58.0%`) | `1,223.8` (`45.7%`) | **HOLDS** |
| **`l2_ic_access_u`** | **`1,994.4`** | `91.7` | `17.168` | `13.301` | `0.8036` | **`2,664.6`** | `35.4%` | **`74.5%`** | `1,551.8` (`58.0%`) | `1,231.8` (`46.0%`) | **HOLDS** |
| **`ic_tag_miss_u`** | **`2,655.6`** | `177.7` | `41.375` | `32.837` | `0.8636` | **`3,547.9`** | `23.3%` | **`64.6%`** | `1,948.9` (`47.4%`) | `1,419.3` (`34.5%`) | **HOLDS** |
| **`op_cache_miss_u`** | **`4,252.5`** | `279.8` | `61.850` | `59.839` | `0.8509` | **`5,681.3`** | `24.5%` | **`103.9%`** | `2,909.7` (`71.1%`) | `2,169.1` (`53.0%`) | **HOLDS** (OLS+Huber+TS) |
| `ic_fill_sys_u` | `63.7` | `14.9` | `2.140` | `0.986` | `0.7055` | `85.1` | `12.3%` | `20.1%` | `-4.1` | `-14.5` | Slope-dominated (L2 cap.) |
| `cycles_u` | `390.1` | `995.0` | `409.455` | `445.782` | `0.9519` | `521.1` | `0.4%` | — | `2,568.8` | `1,780.2` | See §6 (`R²=0.9916`) |
| `bmiss_u` | `-73.1` | `19.9` | `4.139` | `6.276` | `0.8347` | `-97.6` | `-9.1%` | — | `-1.2` | `10.7` | Purely proportional |

### 3.2 `--perf-stages` Active (`TRACE=1`) and `--no-preamble-pool` (`TRACE=0`) Controls

| Configuration | `l1i_0x81_u` `a ± SE` (`b/1k`, `% ex`) | `ic_fill_l2_u` `a ± SE` (`b/1k`, `% ex`) | `ic_tag_miss_u` `a ± SE` (`b/1k`, `% ex`) | `op_cache_miss_u` `a ± SE` (`b/1k`, `% ex`) |
|---|---|---|---|---|
| `TRACE=1` (`--perf-stages`) | **`379.2 ± 22.0`** (`4.308`, **`95.7%`**) | **`2,163.2 ± 97.4`** (`18.811`, **`91.6%`**) | **`3,205.3 ± 196.2`** (`45.570`, **`78.0%`**) | **`4,938.5 ± 327.6`** (`74.229`, **`120.7%`**) |
| `TRACE=0` `--no-preamble-pool` | **`259.2 ± 21.5`** (`3.504`, **`65.4%`**) | **`1,517.1 ± 95.2`** (`13.968`, **`64.3%`**) | `1,376.8 ± 210.1` (`38.947`, `33.5%`) | `1,570.0 ± 323.2` (`59.044`, `38.4%`) |

---

## 4. Size Deciles, Concavity, Preamble Stratification & Repeat-20× Physical Proof (`TRACE=0`)

### 4.1 Size Deciles (1,336 units sorted by `insns:u`)

| Decile | `insns` med | `0x81` med | `0x81`/1k | `icTagM`/1k | `icL2` med | `icL2`/1k | `opCM`/1k | `bmiss`/1k | `cyc/insn` (IPC) | `sticky%` | `restored%` |
|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| 1 | 13,616 | 177.0 | **13.03** | **138.22** | 1,318 | **96.52** | **191.30** | 4.49 | 0.508 (1.97) | 94.7% | 3.0% |
| 2 | 24,285 | 258.5 | 10.97 | 113.92 | 1,759 | 72.41 | 169.71 | 4.52 | 0.485 (2.06) | 59.0% | 39.6% |
| 3 | 43,597 | 376.0 | 8.98 | 89.72 | 2,197 | 51.74 | 139.51 | 4.25 | 0.470 (2.13) | 39.1% | 53.4% |
| 4 | 68,218 | 499.5 | 7.45 | 74.09 | 2,658 | 40.13 | 118.93 | 3.85 | 0.447 (2.24) | 31.3% | 56.0% |
| 5 | 95,032 | 645.0 | 6.88 | 67.41 | 3,323 | 35.06 | 106.14 | 3.51 | 0.425 (2.35) | 24.6% | 46.3% |
| 6 | 123,431 | 809.0 | 6.73 | 66.63 | 3,839 | 33.39 | 101.48 | 3.89 | 0.433 (2.31) | 18.8% | 33.1% |
| 7 | 164,930 | 996.0 | 6.20 | 60.62 | 4,769 | 29.28 | 92.93 | 3.77 | 0.424 (2.36) | 10.4% | 29.1% |
| 8 | 230,434 | 1,393.0 | 5.85 | 58.16 | 6,124 | 26.63 | 88.00 | 3.68 | 0.413 (2.42) | 15.0% | 28.6% |
| 9 | 390,902 | 2,005.5 | 4.94 | 49.77 | 8,118 | 20.89 | 74.98 | 3.49 | 0.393 (2.54) | 9.0% | 32.1% |
| 10 | 716,036 | 3,408.5 | **4.24** | **44.56** | 13,930 | **17.15** | **67.30** | 3.92 | 0.404 (2.48) | 5.2% | 35.8% |

Every L1I metric falls monotonically across size deciles (`ic_fill_l2/1k`: **5.63×** from `96.5` to `17.2`; `0x81/1k`: **3.07×** from `13.0` to `4.2`), and `IPC` rises from `1.97` to `2.54`. Because larger units touch more cold helpers once per stage before steady-state loops dominate, the curve is sublinear (`log-log` exponent `alpha = 0.573` for `ic_fill_l2`, `0.721` for `0x81`): excluding top 1% (`n=1,322`) gives `a = 238.5` (`0x81`) / `1,718.5` (`ic_fill_l2`); excluding top 5% (`n=1,269`) gives `237.2` / `1,753.1`; bottom 50% (`insns <= 109 K`) gives `118.0` / `1,091.8`.

### 4.2 Preamble-Mode Stratification (`TRACE=0`, `preamble_stats.txt`: `restored=1091 sticky=410 captured=204 refused=2 first_sight=530 no_block=8`)

| Mode | `n` | `insns` med | Total `cyc:u` (M) | `0x81` `a` (`b`/1k) | `icL2` `a` (`b`/1k) | `icL2` / 1k |
|---|---:|---:|---:|---:|---:|---:|
| `restored` | 477 | 96,240 | 40.38 | `219.9` (`4.39`) | `1,471.0` (`16.70`) | 23.96 |
| `sticky` | 410 | 30,645 | 13.71 | `195.1` (`4.63`) | `1,529.8` (`19.95`) | **39.14** |
| `first_sight` | 236 | 227,628 | 39.06 | `643.9` (`3.20`) | `3,045.7` (`13.58`) | 21.28 |
| `captured` | 204 | 193,456 | 22.77 | `282.1` (`3.86`) | `1,924.6` (`14.48`) | 21.12 |
| `no_block` | 8 | 26,696 | 0.29 | `115.5` (`2.81`) | `682.6` (`12.70`) | 18.69 |

### 4.3 Repeat-20× Identical-Unit Control (`TRACE=0`)

Compiling the same unit 20 times in a row eliminates inter-unit code-path diversity, L2 misses (`icSys ≈ 0`), and TAGE branch-predictor coldness (`bmiss` drops 95%+ by `rep[10..19]`):

| Unit | Context | Mode | `toks` | `insns` | `cyc:u` | `bmiss` | `0x81` (`/1k`) | `icTagM` | `icL2` (`/1k`, KiB) | `icSys` |
|---|---|---|---:|---:|---:|---:|---:|---:|---:|---:|
| `abs.c` | `rep[19]` (20th repeat) | `sticky` | 18 | 8,679 | 3,381 | **13** | **102** (11.8) | 1,030 | **828** (95.4, **53.0 KiB**) | **0** |
| `abs.c` | in `musl1336` | `restored` | 18 | 18,057 | 11,073 | 109 | 242 (13.4) | 2,530 | 1,435 (79.5, 91.8 KiB) | 111 |
| `fgets.c` | `rep[19]` (20th repeat) | `sticky` | 258 | 92,835 | 22,516 | **16** | **427** (4.60) | 4,181 | **2,503** (27.0, **160.2 KiB**) | **0** |
| `fgets.c` | in `musl1336` | `sticky` | 805 | 125,787 | 58,189 | 704 | 997 (7.93) | 9,287 | 4,355 (34.6, 278.7 KiB) | 552 |
| `vfprintf.c` | `rep[19]` (20th repeat) | `sticky` | 5,730 | 1,267,100 | 276,884 | **189** | **3,065** (2.42) | 31,721 | **12,971** (10.2, 830 KiB) | 139 |
| `vfprintf.c` | in `musl1336` | `restored` | 12,774 | 1,646,762 | 786,720 | 11,113 | 9,347 (5.68) | 99,172 | 39,855 (24.2, 2.55 MiB) | 5,137 |

Even `abs.c` (`rep[19]`, `8,679` insns, `13` branch misses, `0` L2 misses) fetches **`53.0 KiB` of code lines from L2 (> 32 KiB L1I)** every single unit.

---

## 5. Per-Stage Breakdown (`TRACE=1`, [`out/musl1336_per_stage_summary.tsv`](out/musl1336_per_stage_summary.tsv))

Note: `TRACE=1` totals include `+20.6%` (`0x81`) / `+27.9%` (`ic_fill_l2`) instrumentation inflation from `119,654` stage-switch `read()` syscalls. `own_a` fits each stage on its own stage instructions; `add_a` fits each stage on total unit instructions so `sum(add_a) = a_unit` identically.

| Stage | `cyc` (M) | `ins` (M) | `icL2` (K) | `own a_l2` (KiB) | `own b_l2`/1k (`sqlite3`/1k) | `add a_l2` (`%`) | `add a_0x81` (`%`) | `sticky` med `icL2` (KiB) |
|---|---:|---:|---:|---:|---:|---:|---:|---:|
| `READ` | 0.42 | 0.43 | 72.5 | 26.3 (1.7 K) | 86.05 (178.2) | 51.1 (2.4%) | 3.8 (1.0%) | 47.0 (3.0 K) |
| `LEX` | 23.47 | 56.23 | 1,856.1 | 566.6 (36.3 K) | 19.55 (17.34) | -68.6 (-3.2%) | -19.0 (-5.1%) | 83.0 (5.3 K) |
| `INTERN` | 10.65 | 24.21 | 407.4 | 211.2 (13.5 K) | 5.17 (6.88) | 45.0 (2.1%) | 9.5 (2.5%) | 80.0 (5.1 K) |
| `PP` | 22.42 | 45.63 | 1,442.2 | 402.7 (25.8 K) | 19.81 (15.88) | 250.0 (11.6%) | 59.7 (16.0%) | 161.5 (10.3 K) |
| `STRUCT` | 2.27 | 6.61 | 97.6 | 69.7 (4.5 K) | 0.67 (0.62) | 64.5 (3.0%) | 11.0 (3.0%) | 57.0 (3.6 K) |
| `FILE_SCOPE` | 17.07 | 50.72 | 909.8 | 455.8 (29.2 K) | 5.93 (11.90) | 339.0 (15.7%) | 40.7 (10.9%) | 255.0 (16.3 K) |
| `FUNC_BODY` | 24.83 | 55.24 | 2,124.5 | 646.4 (41.4 K) | 22.83 (16.19) | **642.9 (29.8%)** | **108.4 (29.0%)** | **814.5 (52.1 K)** |
| `ENCODE` | 2.22 | 5.67 | 102.9 | 71.4 (4.6 K) | 1.33 (0.77) | 70.8 (3.3%) | 9.6 (2.6%) | 62.0 (4.0 K) |
| `ELF_WRITE` | 2.72 | 4.21 | 309.6 | 193.4 (12.4 K) | 12.17 (0.50) | 220.6 (10.2%) | 24.8 (6.6%) | 199.0 (12.7 K) |
| `OTHER` | 21.22 | 48.14 | 1,148.5 | 447.6 (28.6 K) | 11.44 (33.47) | **545.5 (25.2%)** | **124.7 (33.4%)** | **464.5 (29.7 K)** |
| **SUM** | **127.27** | **297.09** | **8,471.0** | **3,091.1** | — | **2,160.8 (100%)** | **373.2 (100%)** | — |

Grouped additive shares of the per-unit `ic_fill_l2` / `0x81` intercept:
- **Lowering (`STRUCT + FILE_SCOPE + FUNC_BODY`):** **48.4%** `icL2` / **42.9%** `0x81` (`44.16 M` cyc)
- **Other (warm/sticky reset + preamble pool + driver glue):** **25.2%** `icL2` / **33.4%** `0x81` (`21.22 M` cyc)
- **Backend (`ENCODE + ELF_WRITE`):** **13.5%** `icL2` / **9.2%** `0x81` (`4.94 M` cyc)
- **Front-end (`READ + LEX + INTERN + PP`):** **12.8%** `icL2` / **14.5%** `0x81` (`56.95 M` cyc; `LEX` has a large `own a_l2 = 566.6` when active, offset in `add_a` because small `sticky` units skip header lexing)

---

## 6. Bottom-Up Zen 5 Cycle Pricing (`TRACE=0`, n = 1,336)

Fitting `cycles_u` and `fe_no_ops_u` jointly across all 1,336 units separates instruction execution, branch mispredicts, L2 IC refills, and L3/system IC refills:

```text
cycles_u  = -2,233.4 + 0.2120 * insns + 32.86 * bmiss +  2.17 * ic_fill_l2 + 13.32 * ic_fill_sys   (R^2 = 0.99155)
cycles_u  = -1,198.3 + 0.2115 * insns + 36.08 * bmiss + 12.92 * l1i_0x81                           (R^2 = 0.98994)
fe_no_ops = -9,241.4 + 0.1114 * insns + 169.15 * bmiss + 23.97 * ic_fill_l2 + 79.96 * ic_fill_sys  (R^2 = 0.99621)
```

| Term | Measured Zen 5 Marginal Cost | Intercept Pool (`a × 1,336`) | Implied Cycle Ceiling (OLS) | Implied Cycle Ceiling (Huber) |
|---|---:|---:|---:|---:|
| `ic_fill_l2_u` | `2.17 cyc/fill` | `2,567.3 K` fills (`Huber 2,095.5 K`) | **`5.57 M` cyc** | **`4.55 M` cyc** |
| `ic_fill_sys_u` | `13.32 cyc/fill` | `85.1 K` fills (`Huber ~0`) | **`1.13 M` cyc** | `~0.00 M` cyc |
| **Combined L1I intercept ceiling** | — | — | **`5.6–6.7 M` cyc** (`5.0–5.9%` `cyc:u`) | **`~4.5 M` cyc** (`4.0%` `cyc:u`) |
| Cross-check via `l1i_0x81_u` | `12.92 cyc/miss` | `436.8 K` misses (`Huber 288.6 K`) | **`5.64 M` cyc** (`5.0%` `cyc:u`) | **`3.73 M` cyc** (`3.3%` `cyc:u`) |

---

## 7. "If It Holds": Stage-Window Design, Realistic Net Ceiling & Gates

### 7.1 Target Eligibility & Buffer Footprint (Measured on `musl1336`)

- **90.3% of units (`1,206 / 1,336`)** have `<= 4,096` preprocessed tokens (`71.3%` of total `ic_fill_l2`, `72.4 M` of `116.3 M` `cycles:u`), median `159` tokens; **91.6% (`1,224 / 1,336`)** have `<= 512` mops (`<= 8 KiB` `WfMop`).
- **82.8% (`1,106 / 1,336`)** have `<= 2,048` tokens with mean `343` tokens (`~1.7 KiB/unit` in packed `kind[1B] + data[4B]`).

### 7.2 Proposed 2-Wave Small-Unit Window Architecture (Batch Mode Only)

1. **Eligibility & Zero Single-TU Impact:** Active only when `eng->batch_mode` is true (`in_count > 1u` or manifest `job_count > 1u`); single-unit compiles execute the exact existing code path (`+0 B` in `.text.wf_hot_*`, cold dispatcher off the hot path).
2. **Window Formation (`W <= 16` consecutive same-preamble small units):**
   - **Wave 1 (Front-End: `READ + sticky-pre + LEX + INTERN + PP + STRUCT`):** For a run of consecutive units matching the active sticky preamble entry (no `#pragma`, no post-preamble macro mutation of preamble, no failure, preprocessed token count `<= 4,096`), run preprocessing to completion and compact each unit's preprocessed token stream `(kind[1B], data[4B], tok_len[2B], src_pos)` into a pre-allocated L2-resident window slab (`<= 384 KiB` for `W = 16`, `MADV_NOHUGEPAGE` on small batches). Because `batch_ident_persist` already keeps `ident_table`, `str_pool`, `i64_pool`, and `f64_pool` append-only across units, token `data` IDs remain valid across the whole window. Macros and `#include`s are fully resolved during Wave 1; only the sticky macro rollback runs between units inside Wave 1.
   - **Wave 2 (Lowering + Encode + ELF Write: `FILE_SCOPE + FUNC_BODY + ENCODE + ELF_WRITE`):** Starting from the shared preamble's semantic HWM (`syms`, `structs`, `tags`, `fn_sigs`, `inl_defs`, `binds`), lower each unit in the window from its buffered token stream, emit its `.o` file, and run sticky semantic-only rollback (`undo_binds`, `undo_syms`, `undo_tags`, `undo_ty_extras`, `undo_structs`, `undo_fn_sigs`, `undo_asms`) between units — keeping `FUNC_BODY` + `FILE_SCOPE` warm in L1I/Op-Cache across the window without `LEX`/`PP` eviction.
   - **Optional Wave 3 split (`ENCODE + ELF_WRITE`):** Only if Wave 2 alone still shows `ELF_WRITE` (`~13 KiB`) evicting `FUNC_BODY`; buffering `W = 16` units' `mops[]` + `.data`/relocs takes `~200–350 KiB` (still in 1 MiB L2), adding `<= 0.7–1.0 M` cycles ceiling.
   - **Immediate Flush & Fallback:** Any unit with a different preamble, `> 4,096` tokens, `#pragma` / `_Pragma` / dynamic `#line`, depfile-tracking edge case, or compile error flushes the pending window in original order first and compiles via the untouched single-unit path — guaranteeing exact error ordering and manifest abort semantics (`#5307`).
3. **Honest Net Cycle Budget & Priority Comparison:**
   - **Gross cross-stage L1I eviction removable by Wave 1 / Wave 2:** `~40–65%` of the `2.57 M` `ic_fill_l2` intercept (`~1.0–1.7 M` fills × `2.17 cyc` = **`2.2–3.7 M` cycles**).
   - **Minus L2 buffering overhead** (storing and re-reading preprocessed tokens + per-unit metadata for windowed units): **`-0.6 to -1.5 M` cycles**.
   - **Realistic net gain on `musl1336`:** **`~1.0–2.5 M` user cycles (`0.9–2.2%` of `112.8 M` `cycles:u`, `0.7–1.8%` of `139.0 M` cold total)**, and **`0.00 M` on single-TU `0C`** (`sqlite3.c`, `raddbg_main.c`).
   - **Limitation in current musl order:** Consecutive same-preamble runs (`len >= 2`) currently cover `552 / 1,336` units (`41.3%`, median run length `2`, max `41`). Reaching the upper half of that `1.0–2.5 M` range requires grouping same-preamble units together first (which by itself also recovers `~6 M` cycles of `OTHER` warm-reset/snapshot-restore overhead across the `477` non-sticky `restored` units).
   - **Single-core `0C` priority note:** Because stage-windowing is batch-only (`0.00 M` on `sqlite3.c`/`raddbg_main.c`), its `~1.0–2.5 M` net ceiling sits strictly behind all-corpus single-core `0C` code-size work (`C5` / `.text.wf_warm_fe` + `.text.unlikely.`) and single-core `FUNC_BODY`/`LEX`/`PP` ceilings.
4. **Required Gates (if scheduled for implementation):**
   - **Correctness:** Byte-identical `.o` SHA-256 parity across `musl1336` (`1,336/1,336`), `lua33` (`33/33`), `ctest220` (`220/220`), `sqlite3.c`, `raddbg_main.c`; full `wf_gates` (`all`, ASan/UBSan, MSan, TSan), manifest failure/ordering tests, and depfile (`-MD`/`-MMD`) parity.
   - **Performance (9700X, `wf_bench --sweep` / 8 placements × `--copies 4`):**
     - `musl1336` cold `cycles:u` reduced by `>= 1.5%` (`>= 1.7 M` cycles) with consistent sign across all placements and documented Zen 5 `ic_cache_fill_l2:u` reduced by `>= 10%` (`>= 660 K` fills).
     - `lua33` and `ctest220` `<= 1.005×` (no regression on small batches).
     - Single-TU `0C` controls (`sqlite3.c`, `shell.c`, `raddbg_main.c`, `radbin`, `lnk`): `<= 1.005×` across all 8 placements and `+0 B` in `.text.wf_hot_*`.

---

## Files

- [`provenance.txt`](provenance.txt) — host, kernel, Clang 23.1.4, flags, binary SHA-256s, ELF `.text` parity, running-share audit, PMC encodings.
- [`SHA256SUMS`](SHA256SUMS) — SHA-256 manifest of every file in this record.
- [`out/summary.txt`](out/summary.txt) — full analyzer report.
- [`out/musl1336_per_unit_trace0.tsv`](out/musl1336_per_unit_trace0.tsv) — all 1,336 musl units, median of 3 cold runs, `TRACE=0` (clean production engine).
- [`out/musl1336_per_unit_trace1.tsv`](out/musl1336_per_unit_trace1.tsv) — all 1,336 musl units, median of 3 cold runs, `TRACE=1` (`--perf-stages`).
- [`out/musl1336_per_unit_nopre.tsv`](out/musl1336_per_unit_nopre.tsv) — all 1,336 musl units, `--no-preamble-pool` control.
- [`out/musl1336_per_stage_summary.tsv`](out/musl1336_per_stage_summary.tsv) — per-stage totals, own-stage OLS, and exact additive unit-intercept decomposition (`TRACE=1`).
- [`raw/stat/`](raw/stat/) — all 30 stock/plain `perf stat -j` files (`100.00%` running share).
- [`raw/unit/`](raw/unit/) — `rep20_{tiny,med,large}_p{1,2,3}.tsv` and `sqlite_p{1,2,3}_r{1,2,3}.tsv`.
- [`raw/host_state.txt`](raw/host_state.txt), [`raw/preamble_stats.txt`](raw/preamble_stats.txt), [`raw/parity_summary.txt`](raw/parity_summary.txt), [`raw/binaries.sha256`](raw/binaries.sha256), [`raw/musl1336.list`](raw/musl1336.list).
- [`scripts/`](scripts/) — `wf_census_5698.c`, `build_5698.sh`, `run_census_5698.sh`, `analyze_5698.py`.

---
Agent session: 027cf9ea-8ba9-44aa-b34d-ed85b4c9edaf (Google Antigravity conversation ID; no share URL is exposed)
Model: Google Antigravity (exact model identifier not exposed to the session)
