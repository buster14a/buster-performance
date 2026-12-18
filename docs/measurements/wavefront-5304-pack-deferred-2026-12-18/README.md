# Wavefront `#5304` (`c_5304_ng`) — Implementation Verification & 9700X Paired A/B (2026-12-18)

Implementation verification record for [buster14a/buster#5304](https://github.com/buster14a/buster/issues/5304) (Part of [#4961](https://github.com/buster14a/buster/issues/4961)), implementing the locked `c_5304_ng` specification validated in `buster-performance@593576e4e` (`wavefront-5241-5244-5223-backend-census-2026-12-18`):

- Independent `eng->inl_data_used` (`WfDeferredInline.data_off`) cursor in `lazy_static_fns` / unity mode with 16-dword (64 B) start alignment and a 4-slot (`16 B`) zero tail guard.
- Replace the 64 B per-function `inl_kind` guard with 64 B start alignment + 4 B zero sentinel (`eng->inl_tok_used = toff + tok_count + 4u`), preserving the `+ BUSTER_WF_TILE_PAD` pool-end capacity check on **both** `inl_tok_used` and `inl_data_used` in `wf_inl_store_fits` / `wf_inl_need_toks`.
- Keep `MADV_HUGEPAGE` ON (`wf_unit_resolve_unity_cold` bumps `inl_data_used` to the first 2 MiB boundary while leaving `inl_tok_used` un-bumped).
- Update all lifecycle sites: `wf_grow_inl_cold`, `wf_engine_reset_warm`, `wf_inl_prefetch_body`, `wf_defer_static_inline_cold`, `wf_try_defer_inline_lazy_cold`, `wf_emit_referenced_inlines_cold` (`far_store` + copyback), and preamble save/restore (`WF_PT_INL_DATA` + `BUSTER_WF_PRE_FIELD(..., inl_data_used)`).

## Provenance & Hygiene

- **Base (`origin/main`):** `d4486ac347d3b1f7778e9979cf109b44a8ffc6bd`
- **Host:** `benchpress` (AMD Ryzen 7 9700X, CPU 2 pinned, no SMT sibling online), Clang 23.1.4 (`-O3 -march=znver5 -fno-strict-aliasing -Wall -Wextra -Werror`), every command serialized under per-command `exclusive.sh` (`0` busy/settle warnings).
- **PMC hygiene:** `48/48` events across `12` `perf stat -j -r 7` JSON files (`<= 4` events per capture: `cycles:u,cycles:k,minor-faults,dTLB-load-misses:u`) at **`100.00%` running share** (`event-runtime > 0` for all).
- **Kernel recording hygiene:** `6/6` `perf record -e cycles:k -c 200003` captures with **`PERF_RECORD_THROTTLE=0`**.
- **Correctness & parity:**
  - All `9/9` `wf_gates` PASS (`build`, `self`, `tile`, `ctest` 220/220, `sqlite`, `lua` 33u x 3 orders x 5 scripts, `musl` 1,336u, `rad` 5/5 + 8/8 official tests, `san` ASan+UBSan + `BUSTER_WF_CHECK_LABELS=1`).
  - Extra ASan+UBSan + label-check sweep clean on `radbin_main.c`, `lnk.c`, and a custom boundary unity fixture (2/60/61/64-token bodies, static struct-array initializer inside a deferred body, `((void)(0));` and `(x);` near `}`).
  - `--bench-restore` on Lua 33: `0` object differences across 4 pooled + 2 plain batches.
  - **100% SHA-256 `.o` byte-identity (`1,374/1,374` objects)** across all 7 canonical corpora (`sqlite3` 1, `shell` 1, `lua33` 33, `musl1336` 1,336, `radbin` 1, `raddbg` 1, `lnk` 1 same-second try=1).

## 3-Placement Paired Cold A/B (`wf_bench --cpu 2 --reps 19 --repeat 2 --pair`)

Placements: `WF_PAD_BYTES={0, 1040, 2096}` (`raw/nm/hot_symbols.txt`). Primary gate is **after itself** ratio (`head / base`; `< 1.0000` is faster).

| Corpus | `p0` ratio | `p1040` ratio | `p2096` ratio | `med3` base (ms) | `med3` head (ms) | `med3` speedup (after itself) | `med3` speedup (after other) |
|---|---:|---:|---:|---:|---:|---:|---:|
| **`raddbg`** (unity) | `0.9918` | `0.9879` | `0.9903` | `34.796` | `34.504` | **`+0.98%` (3/3)** | `+0.40%` |
| **`radbin`** (unity) | `0.9824` | `0.9779` | `0.9838` | `9.571` | `9.403` | **`+1.79%` (3/3)** | `-0.23%` |
| **`lnk`** (unity) | `0.9860` | `0.9798` | `0.9860` | `12.049` | `11.880` | **`+1.42%` (3/3)** | `+0.08%` |
| `sqlite3` | `1.0014` | `0.9986` | `0.9977` | `8.513` | `8.493` | `+0.14%` | `-0.01%` |
| `lua33` | `1.0050` | `0.9911` | `1.0003` | `7.848` | `7.810` | `-0.03%` | `-0.13%` |
| `musl1336` | `0.9981` | `0.9893` | `0.9959` | `25.422` | `25.262` | `+0.41%` (3/3) | `+0.55%` |

## Hardware Counters (`perf stat -j -r 7`, `p0`) & `/proc/vmstat` `thp_fault_alloc`

| Corpus | `cycles:u` base -> head (M) | `cycles:k` base -> head (M) | Total `u+k` base -> head (M) | `Δ` total (M cyc) | `thp_fault_alloc` / run | `clear_page_erms` (M cyc) | `minor-faults` |
|---|---:|---:|---:|---:|---:|---:|---:|
| **`raddbg`** | `161.502 -> 159.976` | `27.659 -> 26.680` | `189.161 -> 186.657` | **`-2.505`** | **`24.0 -> 22.0` (`-2`)** | **`8.762 -> 7.660` (`-1.102`)** | `1092 -> 1090` |
| **`radbin`** | `43.766 -> 43.930` | `9.542 -> 8.952` | `53.308 -> 52.883` | **`-0.426`** | **`13.0 -> 12.0` (`-1`)** | **`2.617 -> 2.037` (`-0.580`)** | `293 -> 292` |
| **`lnk`** | `57.203 -> 56.882` | `9.916 -> 9.266` | `67.119 -> 66.148` | **`-0.971`** | **`13.0 -> 12.0` (`-1`)** | `2.212 -> 2.170` (`-0.042`) | `302 -> 300` |
| `sqlite3` | `43.947 -> 44.131` | `3.803 -> 3.829` | `47.750 -> 47.960` | `+0.210` | `5.0 -> 5.0` (`0`) | — | `299 -> 299` |
| `lua33` | `39.166 -> 39.217` | `4.519 -> 4.666` | `43.685 -> 43.883` | `+0.198` | `8.0 -> 8.0` (`0`) | — | `435 -> 435` |
| `musl1336` | `112.490 -> 112.493` | `28.325 -> 28.523` | `140.815 -> 141.016` | `+0.202` | `14.0 -> 14.0` (`0`) | — | `654 -> 654` |

## Directory Contents

- `summary/ab_paired_summary.tsv`, `summary/pmc_thp_summary.tsv`: parsed tables.
- `scripts/run_gates_and_parity.sh`, `scripts/run_ab_9700x.sh`: exact reproducible scripts.
- `raw/out/gates/`: all 9 `wf_gates` logs + extra ASan/UBSan & `--bench-restore` log.
- `raw/out/parity/parity_all7.txt`: `1,374/1,374` SHA-256 `.o` parity proof.
- `raw/out/ab/{host_env.txt,pair/,pmc/,thp/,krec/}`: raw `wf_bench` outputs + `.raw` traces, `perf stat -j` JSONs, `thp_fault_alloc` deltas, `perf record` throttle & symbol reports.
- `raw/nm/hot_symbols.txt`: symbol addresses across all 3 placements for `base` and `head`.
- `raw/locks/`: per-command `exclusive.sh` host load/process snapshots and stderr logs.
- `SHA256SUMS`: SHA-256 manifest of every file in this record.

---
Agent session: db714531-b145-4b62-b396-bfe57cfa3a50 (Google Antigravity conversation ID; no share URL is exposed)
Model: Google Antigravity (exact model identifier not exposed to the session)
