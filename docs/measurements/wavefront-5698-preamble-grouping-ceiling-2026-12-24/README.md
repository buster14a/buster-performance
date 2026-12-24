# Wavefront `#5698` Follow-Up: Preamble-Grouping Ceiling Test on `musl1336` (Zen 5 / 9700X)

- **Issue:** [buster14a/buster#5698](https://github.com/buster14a/buster/issues/5698) follow-up (Part of `#4961`; follows [`wavefront-5698-musl1336-l1i-census-2026-12-24`](../wavefront-5698-musl1336-l1i-census-2026-12-24))
- **Commit measured:** `buster14a/buster@5e70e5afd11199e783d9a1f18c151d4cb95a2654` (clean `git archive`; **0 production edits**)
- **Host:** `benchpress` (AMD Ryzen 7 9700X, Zen 5, Linux `6.18.50-2-lts`, `taskset -c 2`, `cpu10` offline, `performance` governor, Clang `23.1.4`, single 38 s `exclusive.sh` hold `10:26:46Z..10:27:24Z`, binaries built into `/dev/shm` with zero disk writeback, 0 busy processes / 0 slow settles)
- **Measurement integrity:**
  - Exact `.o` SHA-256 parity (`orig` vs `grp_lex` vs `grp_bucket`): **`1,336 / 1,336`** (`sha256=2519b40b1456221f...`, [`raw/parity_summary.txt`](raw/parity_summary.txt)).
  - Same untouched stock `buster-wf-cc` binary across all arms (`sha256` in [`raw/binaries.sha256`](raw/binaries.sha256)).
  - Paired symmetric ABBA wall time (`wf_bench --pair --repeat 2 --copies N`) + non-multiplexed 4-PMC `perf stat -j -r 5` (`100.00%` running share across all passes).

---

## Executive Summary

1. **First-seen bucket grouping (`grp_bucket`, preserving first-sight order and pulling later exact-preamble matches forward) delivers a clean `-1.98%` wall-time / `-2.30%` `cycles:u` gross win on `musl1336`:**
   - Paired ABBA wall time (`orig1, bkt1, bkt2, orig2`, `--copies 2`, 11 rounds): `orig` `25.162 ms` (`orig1 25.147`, `orig2 25.177`, A/A control `1.0012×`, copy spread `0.27%`) -> `bkt` **`24.664 ms`** (`bkt1 24.694`, `bkt2 24.634`), ratio **`0.9802×` (`-1.98%`, `-0.50 ms`)**.
   - 4-PMC counters (`perf stat -j -r 5`, `100.00%` running share): **`-2.60 M` `cycles:u` (`-2.30%`)**, `-2.54 M` `instructions:u` (`-0.90%`), **`-0.81 M` L1D load misses (`-11.56%`)**, **`-32.3 K` branch misses (`-3.09%`)**, **`-67.3 K` `ic_cache_fill_sys` (`-9.84%`)**, `-567 K` `op_cache_miss` (`-2.48%`), `+0.18 M` `cycles:k`.
   - Preamble pool: `sticky` hits jumped **`410 -> 629` (`+219`, `+53.4%`)**, converting 46% of the 477 non-sticky `restored` units into sticky resets (`~11.9 K` cycles saved per converted unit).
2. **Lexicographic sort (`grp_lex`) REGRESSES `+9.3%` wall (`+12.69 M` `cycles:u`, `+32.11 M` `instructions:u`) despite MORE sticky hits (`663`):**
   - `wf_pre_block_scan(NULL, NULL, ...)` returns `canon=""` for the **192 musl units** starting with `#define _GNU_SOURCE` / `#define _BSD_SOURCE` (which require `#5216`'s leading-`#define` hoisting in `wf_pre_block_scan_ex(eng, pool, ...)`).
   - Sorting lexicographically placed all 192 `_GNU_SOURCE`/`_BSD_SOURCE` units at `idx 0..191` ahead of standard-macro units, disrupting compositional header-replay (`hdr_compose`) warmup (`captured` instructions jumped `59.0 M -> 79.4 M`, `opendir.c` `+1.73 M`, `__init_tls.c` `+3.08 M` insns). Any grouping must preserve first-seen order (`grp_bucket`), never sort globally by preamble text.
3. **Pre-pass cost & realistic net ceiling:**
   - **Separate I/O pre-pass** (`open + read + close` all 1,336 `.c` files + `wf_pre_block_scan` + sort): **`1.410 ms` (`~7.5 M` cycles)** -> **net regression (`+0.91 ms` / `+3.6%` slower)**.
   - **Zero-duplicate-I/O in-memory pre-pass** (read all 1,336 `.c` files once into a `1.57 MB` batch buffer, scan once, cache `WfPreBounds` so `wf_compile_unit_pooled` skips re-scanning): measured `wf_pre_block_scan + qsort` = `1.058 M` `cycles:u` (`0.176 ms`), of which `~0.8 M` replaces the existing per-unit scan -> `~0.1–0.6 M` net overhead.
   - **Honest net ceiling on `musl1336`:** **`~2.0 M` net cycles** as tested (`grp_bucket`), rising to **`~2.5–3.5 M` (`~1.8–2.5%` of cold total, `~0.4–0.6 ms`)** if the 192 `#define`-hoisted units are also bucketed in first-seen order; **`0.00 M` on single-TU `0C`** (`sqlite3.c`, `raddbg_main.c`) and unordered batch mode only (manifest `#5307` requires manifest-order failure semantics).
4. **Effect on `#5698` stage-windowing:**
   - Preamble grouping leaves `ic_cache_fill_l2` practically unchanged (`6,719 K -> 6,694 K`, `-0.38%`), confirming its `-2.60 M` win is L1D/reset/bmiss/L3-IC, not L1I eviction.
   - Grouping extends consecutive same-preamble runs from `41.3%` (`552/1,336`, median `2`, max `41`) to `58.4%` (`780/1,336` in `lex`, median `3`, max `117`), raising stage-windowing's eligible share slightly, but total combined batch-only ceiling remains small (`~3–5 M` net cycles on `musl1336`, `0.00 M` on single-TU `0C`).

---

## 1. Paired ABBA Wall-Time Results (`wf_bench --pair`, [`raw/pair/`](raw/pair/))

| Experiment | `orig1` (ms) | Candidate 1 (ms) | Candidate 2 (ms) | `orig2` (ms) | Symmetric ABBA Ratio | `orig1` copy spread |
|---|---:|---:|---:|---:|---:|---:|
| `orig` vs `grp_lex` (`--copies 4`, 15 rounds) | 25.179 | 27.525 (`1.0932×`) | 27.512 (`1.0927×`) | 25.185 (`1.0002×`) | **`1.0928×` (`+9.28%`)** | 0.68% |
| `orig` vs `grp_bucket` (`--copies 2`, 11 rounds) | 25.147 | 24.694 (`0.9820×`) | 24.634 (`0.9796×`) | 25.177 (`1.0012×`) | **`0.9802×` (`-1.98%`)** | 0.27% |

---

## 2. Non-Multiplexed 4-PMC Hardware Counters (`perf stat -j -r 5`, `100.00%` running share)

| Event | `orig` | `grp_lex` (`Δ`, `%`) | `grp_bucket` (`Δ`, `%`) |
|---|---:|---:|---:|
| **`cycles:u`** | `113.33 M` | `126.02 M` (`+12.69 M`, `+11.20%`) | **`110.73 M` (`-2.60 M`, `-2.30%`)** |
| `cycles:k` | `25.85 M` | `26.65 M` (`+0.80 M`, `+3.10%`) | `26.02 M` (`+0.18 M`, `+0.69%`) |
| `instructions:u` | `283.46 M` | `315.57 M` (`+32.11 M`, `+11.33%`) | **`280.91 M` (`-2.54 M`, `-0.90%`)** |
| `branch-misses:u` | `1,045.4 K` | `1,207.2 K` (`+161.8 K`, `+15.48%`) | **`1,013.1 K` (`-32.3 K`, `-3.09%`)** |
| `L1-dcache-load-misses:u` | `7.03 M` | `6.43 M` (`-0.60 M`, `-8.53%`) | **`6.22 M` (`-0.81 M`, `-11.56%`)** |
| `L1-icache-load-misses:u` (`0x81`) | `1,465.1 K` | `1,557.5 K` (`+92.3 K`, `+6.30%`) | `1,444.1 K` (`-21.1 K`, `-1.44%`) |
| `ic_tag_hit_miss.instruction_cache_miss:u` | `14,868.2 K` | `16,004.8 K` (`+1,136.6 K`, `+7.64%`) | `14,670.2 K` (`-198.0 K`, `-1.33%`) |
| `ic_cache_fill_l2:u` | `6,719.1 K` | `7,122.9 K` (`+403.8 K`, `+6.01%`) | `6,693.8 K` (`-25.3 K`, `-0.38%`) |
| `ic_cache_fill_sys:u` | `683.8 K` | `759.3 K` (`+75.5 K`, `+11.04%`) | **`616.5 K` (`-67.3 K`, `-9.84%`)** |
| `op_cache_hit_miss.op_cache_miss:u` | `22,829.1 K` | `24,397.4 K` (`+1,568.3 K`, `+6.87%`) | **`22,262.3 K` (`-566.9 K`, `-2.48%`)** |
| `fe_no_ops:u` (`0x1000001a0`) | `412.36 M` | `453.65 M` (`+41.29 M`, `+10.01%`) | **`402.89 M` (`-9.47 M`, `-2.30%`)** |
| `minor-faults` | `754` | `760` (`+6`) | `759` (`+5`) |
| Preamble `sticky` / `restored` / `captured` | `410` / `1,091` / `204` | `663` / `1,105` / `197` | **`629` / `1,100` / `206`** |

---

## 3. Pre-Pass Cost & Preamble Key Breakdown

- **In-memory `wf_pre_block_scan + qsort` (`(21 - 1) / 20` reps via `pre_key_dump --bench-scan`):** **`1.058 M` `cycles:u`**, `3.160 M` `instructions:u`, `0.176 ms/rep` (0 `minor-faults`, 0 `cycles:k`).
- **Full I/O + scan + sort (`pre_key_dump --bench-io-scan`, 5 reps):** **`1.410 ms/rep`** (`1,567,360 B` total padded source across 1,336 files).
- **Exact key distribution (`wf_pre_block_scan(NULL, NULL, ...)`):** `1,144` non-empty keys (`444` unique: `318` singletons, `52` pairs, `74` groups `>= 3` with max `118` units for `#include "libm.h"`), plus `192` `#define`-prefixed units requiring hoisting.

---
Agent session: 027cf9ea-8ba9-44aa-b34d-ed85b4c9edaf (Google Antigravity conversation ID; no share URL is exposed)
Model: Google Antigravity (exact model identifier not exposed to the session)
