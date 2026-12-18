# Wavefront `#5394` — ISO C17 §6.2.2 ¶4–5 Prior-`static` Linkage Inheritance (2026-12-18)

Implementation verification and 9700X paired A/B record for [buster14a/buster#5394](https://github.com/buster14a/buster/issues/5394) (Part of [#4961](https://github.com/buster14a/buster/issues/4961)), following the reachability census in `buster-performance@328070d1a` ([`wavefront-5213-5229-reachability-census-2026-12-17`](../wavefront-5213-5229-reachability-census-2026-12-17)).

## Summary of Change

- Reserves upper `WfBind` bits `56` (`BUSTER_WF_FUNC_STATIC_BIT`) and `57` (`BUSTER_WF_FUNC_INLINE_BIT`) on `WF_SYM_FUNC` entries beside existing bit `55` (`BUSTER_WF_FUNC_GP_VAR_BIT`, avoiding the bit-55 collision noted in the issue draft), with zero new tables and automatic reuse of `WfPrePool` and `wf_engine_reset_warm` bind tracking.
- Guards both unmasked `(prev_b >> 49) != 0u` checks in `c_wavefront_lower.c` with `wf_bind_fn_p64_mask(prev_b) != 0u` so upper linkage bits never falsely trigger `already_final`.
- Propagates prior `static` and `static inline` linkage into `decl_flags` and `WfBind` across file-scope prototype, lazy-inline deferral (`#5209`), general definition, prototype materialization, deferred emission, and `wf_finish_func_sym_cold` paths without tainting `extern __attribute__((gnu_inline))` definitions.
- Preserves existing `WF_SYM_FUNC` bindings across block-scope function prototypes, preserves prior `STB_LOCAL` on file-scope `extern` object initializers (C17 §6.2.2 ¶4), captures `keep_fn_ids` in preamble records when non-empty, and fixes a K&R function header tile-split bug in `wf_find_tile_safe_limit_cold` surfaced by `--tile-target 16`.
- Adds `tests/wavefront/values/static_linkage.{c,_main.c,_hdr.h}`, unity inherited-static tests in `unity_b.c`, `nm` symbol-binding cross-checks vs Clang, and a 4-TU warm/header-replay/preamble-pool isolation suite in `tests/wavefront/values/check.sh`.

## Provenance & Hygiene

- **A/B & symbol-crosscheck base (`origin/main`):** `f3498a7673dc8d6cd7928842a5639d5c74a23538` (head tree `be4c9f60abfa3fdda9f3e2926d99fe570a0f8079`).
- **Rebased PR base (`origin/main` after `#5304` + `#5398`):** `ba8c36d4f167d7f7ea2f0d1c92c25276a403a843` (`0215da10e583111908b0e10ee6763bea3cf389fa`).
- **Host:** `benchpress` (AMD Ryzen 7 9700X, kernel `6.18.50-2-lts`, CPU 2 pinned, `cpu10=0` no SMT sibling online, `performance` governor), Clang 23.1.4 (`7a941dfb2877a0b8cf30323fefa85ad019e0b0f5`), `-O3 -march=znver5 -fno-strict-aliasing -Wall -Wextra -Werror`.
- **Serialization:** Every build, gate, cross-check, A/B placement, and `--perf-stages` capture ran under per-command `exclusive.sh` (`BUSTER_9700X_HELD=1`), with pre/post `ps` + `/proc/loadavg` logged inside each timed hold (`0` sibling contention, `100.00%` running share on every `perf` capture).

## Correctness, Symbol-Binding Cross-Check & Link-and-Run

- **All `9/9` `wf_gates` PASS** on `f3498a767` (`raw/gates/gates_f3498a767.log`) and on rebased `ba8c36d4f` (`raw/gates/gates_rebased.log`): `build`, `self` (incl. `static_linkage` + 4-TU warm/header-replay/preamble isolation + 65 tile targets `16..80`), `tile`, `ctest` (220/220), `sqlite` (sys0 + cli14 byte-equal), `lua` (33u x 3 orders x 5 scripts byte-equal), `musl` (1,336/1,336 + run set), `rad` (5/5 unity + `raddbg-assets` + 8/8 official RAD tests byte-equal vs Clang), `san` (ASan+UBSan + `BUSTER_WF_CHECK_LABELS=1` across all 17 value fixtures, SQLite14, Lua 33u, RAD `raddbg_main`, musl 1,336u, c-testsuite 220u).
- `./build.sh --config Release`, `./build.sh check-call-graph --config Release` (`10` TUs, `6152` functions, `0` cycles, `14` allowed, `0` split variables), `./build/compiler test-call-graph` (`38/38`), `single_return check` (`0` violations), `style check` (`0` failures), `dco audit` (`1` signed, `0` findings): **ALL PASS**.
- **Non-RAD exact `.o` parity:** `1,371/1,371` objects (`sqlite3` 1, `shell` 1, `lua33` 33, `musl1336` 1,336) byte-identical to `base` (`raw/crosscheck/link_run.log`).
- **Link-and-run (`ld.lld` and `buster-ld`):** `sqlite3+shell` (`42|real`), `lua33` (`5050`), `radbin --rdi` (`4468` B identical), `raddbg --bin --rdi` (`4444` B identical), `lnk /BREPRO` Windows PE link (`2560` B identical) all link and run identically with both linkers (`raw/crosscheck/link_run.log`).

### 7-Corpus `.text` Size & `STB_LOCAL` Symbol-Binding Cross-Check vs Clang 23.1.4 (`raw/crosscheck/symbol_text_delta.txt`)

`0` external-symbol binding mismatches against Clang 23.1.4 across all 7 corpora (`SYMBOL_BINDING_CROSSCHECK_100PCT_CLEAN`).

| Corpus | Base `.text` (B) | Head `.text` (B) | Delta (B) | Delta (%) | Base G/L | Head G/L | G→L | Dropped | Clang Mismatch |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| `sqlite3` | `1,555,061` | `1,555,061` | `+0` | `+0.00%` | `274/2328` | `274/2328` | `0` | `0` | `0` |
| `shell` | `441,437` | `441,437` | `+0` | `+0.00%` | `50/496` | `50/496` | `0` | `0` | `0` |
| `lua33` | `406,580` | `406,580` | `+0` | `+0.00%` | `339/749` | `339/749` | `0` | `0` | `0` |
| `musl1336` | `1,198,584` | `1,198,584` | `+0` | `+0.00%` | `1621/1303` | `1621/1303` | `0` | `0` | `0` |
| **`radbin`** | `1,270,807` | `1,066,486` | **`-204,321`** | **`-16.08%`** | `47/615` | **`6/604`** | `17` | `52` | **`0`** |
| **`lnk`** | `1,885,176` | `1,720,545` | **`-164,631`** | **`-8.73%`** | `76/1644` | **`24/1646`** | `27` | `50` | **`0`** |
| **`raddbg`** | `5,291,517` | `5,251,716` | **`-39,801`** | **`-0.75%`** | `185/2330` | **`105/2360`** | `38` | `50` | **`0`** |

## 3-Placement Paired Cold A/B (`wf_bench --cpu 2 --reps 15 --repeat 2 --pair`)

Placements: `WF_PAD_BYTES={0, 1040, 2096}` (`raw/ab/nm/*.nm`, `.text.wf_hot_be` pinned at `0x4a1000`, frontend shifted `+0` / `+1040` / `+2096` B). Primary gate is **after itself** ratio (`head / base`; `< 1.0000` is faster).

| Corpus | `p0` self | `p1040` self | `p2096` self | `med3` ratio | `med3` speedup | `med3` after-other | Base med (ms) | Head med (ms) | Faults B→H |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| **`radbin`** | `0.9601` | `0.9640` | `0.9602` | **`0.9602`** | **`+4.14%` (3/3)** | `0.9622` | `9.525` | `9.155` | `385 → 382` |
| **`lnk`** | `0.9768` | `0.9778` | `0.9765` | **`0.9768`** | **`+2.38%` (3/3)** | `0.9777` | `11.999` | `11.723` | `406 → 404` |
| **`raddbg`** | `0.9997` | `1.0006` | `0.9970` | `0.9997` | `+0.03%` | `1.0005` | `34.414` | `34.362` | `1383 → 1382` |
| `sqlite3` | `1.0036` | `1.0002` | `0.9995` | `1.0002` | `-0.02%` | `1.0018` | `8.502` | `8.510` | `351 → 351` |
| `shell` | `1.0043` | `1.0010` | `1.0000` | `1.0010` | `-0.10%` | `1.0010` | `3.159` | `3.164` | `200 → 199` |
| `lua33` | `1.0039` | `1.0051` | `0.9929` | `1.0039` | `-0.39%` | `1.0028` | `7.788` | `7.815` | `437 → 437` |
| `musl1336` | `0.9991` | `1.0002` | `0.9889` | `0.9991` | `+0.09%` | `0.9992` | `25.445` | `25.360` | `685 → 685` |

## Warm `--perf-stages 5` Hardware Counters (`raw/ab/stages/*.txt`)

Every capture ran with `running=100.00%` and `min_running=100.00%`. Untouched frontend control stage (`LEX`) has identical instruction counts (`B == H` to `0.001M`) on all 5 single-TU corpora.

| Corpus | Funcs B→H | Mops B→H | Ref ms B→H | Cycles (M) B→H (Δ%) | Insns (M) B→H (Δ%) | Δ `FUNC_BODY` | Δ `ENCODE` | Δ `FILE_SCOPE` | `LEX` insns B/H |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| **`radbin`** | `662 → 610` | `236,060 → 194,837` | `8.138 → 7.783` | `43.97 → 42.25` (**`-3.93%`**) | `132.63 → 121.48` (**`-8.41%`**) | `-1.883M` | `-0.146M` | `+0.141M` | `21.22 / 21.22M` |
| **`lnk`** | `1720 → 1670` | `355,729 → 323,330` | `10.346 → 10.160` | `56.49 → 55.15` (**`-2.38%`**) | `157.53 → 148.64` (**`-5.64%`**) | `-1.254M` | `-0.121M` | `+0.199M` | `22.77 / 22.77M` |
| **`raddbg`** | `2515 → 2465` | `941,291 → 932,868` | `28.839 → 28.706` | `154.57 → 154.11` (`-0.30%`) | `495.53 → 494.73` (`-0.16%`) | `-0.313M` | `-0.094M` | `-0.075M` | `66.62 / 66.62M` |
| `sqlite3` | `2602 → 2602` | `307,613 → 307,613` | `8.185 → 8.180` | `43.25 → 43.29` (`+0.09%`) | `99.50 → 99.75` (`+0.25%`) | `-0.044M` | `+0.000M` | `+0.050M` | `19.33 / 19.33M` |
| `shell` | `546 → 546` | `86,107 → 86,107` | `2.775 → 2.758` | `14.62 → 14.44` (`-1.22%`) | `35.20 → 35.27` (`+0.19%`) | `-0.089M` | `-0.003M` | `+0.003M` | `9.79 / 9.79M` |

## Directory Contents

- `README.md`: This summary.
- `provenance.txt`: Host, kernel, Clang 23.1.4, base/head SHAs, and built binary SHA-256 digests.
- `summary/ab_and_stages_summary.txt`: Parsed 3-placement paired A/B and `--perf-stages` summary tables.
- `scripts/{run_crosscheck.sh,run_link_and_parity.sh,run_ab.sh,summarize_ab.py}`: Reproducible benchmark and verification scripts.
- `raw/gates/{gates_f3498a767.log,gates_rebased.log}`: Full `9/9` `wf_gates` + `build.sh Release` + `check-call-graph` + `test-call-graph` logs.
- `raw/crosscheck/{symbol_text_delta.txt,link_run.log}`: 7-corpus `.text` / `STB_LOCAL` cross-check vs Clang 23.1.4, 1,371/1,371 non-RAD byte-parity, and `ld.lld` + `buster-ld` link-and-run logs.
- `raw/ab/{raw/*.log,raw/*.raw,nm/*.nm,stages/*.txt}`: All 21 paired `wf_bench` logs and raw sample traces, 6 placement symbol maps, and 10 `--perf-stages` hardware counter captures.
- `SHA256SUMS`: SHA-256 manifest of every file in this record.

---
Agent session: 76dce14c-a4e9-46f2-bf64-3efac6c28704 (Google Antigravity conversation ID; no share URL is exposed)
Model: Google Antigravity (exact model identifier not exposed to the session)
