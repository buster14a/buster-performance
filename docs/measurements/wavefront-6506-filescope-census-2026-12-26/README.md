# Wavefront `#6506` Pre-Implementation `FILE_SCOPE` Census (2026-12-26)

Hardware-`rdpmc` pre-implementation census gate for [buster14a/buster#6506](https://github.com/buster14a/buster/issues/6506)
(*Demand-driven lazy file-scope declaration parsing via 1-pass `top_end_mask` boundary index*).

## Provenance

- **Repository / revision:** `buster14a/buster` `main` @ `f7c7ae0`
- **Host:** `benchpress` (AMD Ryzen 7 9700X, Zen 5), Linux `6.18.50-2-lts`, `performance` governor, pinned `taskset -c 2` under `exclusive.sh`, `100.00%` counter running share (`raw/receipt_before.txt`, `raw/receipt_after.txt`).
- **Toolchain:** CI Clang 23.1.4, Release + `znver5` flags (`scripts/bp_build_census.sh`); binary hashes in `raw/bins.sha256`.
- **Method:** Every file-scope entry point (`wf_fs_phrase_run`, `wf_fs_listed_decl`, `wf_lower_global_decl`, `wf_try_begin_stream_init_cold`, `wf_stream_init_continue_cold`, `wf_materialize_fn_proto_cold`, `wf_materialize_struct_cold`, `wf_emit_referenced_inlines_cold`) is timed with hardware `rdpmc` (`cycles`, `instructions`, `branch-misses`) and split retroactively at end-of-TU by whether each declaration was actually referenced/materialized/emitted (`scripts/fsk6506.h`, `scripts/patch_census6506.py`). Each workload ran 3 repetitions on CPU 2 (`scripts/bp_run_census.sh`); uninstrumented `perf stat` (`raw/cold_perf.txt`) and `--perf-stages 3` (`raw/perf_stages.txt`) were captured in the same hold to reconcile bucket totals against uninstrumented `FILE_SCOPE`.

## Gate #1 & Gate #3 Verdict (Measured)

Issue `#6506` set two quantitative gates:
1. **Pre-Implementation Census Gate:** Confirm `>= 50%` of `FILE_SCOPE` cycles on `raddbg`, `radbin`, and `lnk` come from unreferenced deferrable declarations before engine changes land.
2. **Benchmark Gate:** Paired 9700X `wf_bench --sweep` shows `>= 35%` `FILE_SCOPE` cycle drop on `raddbg`, `radbin`, and `lnk` with zero regression on `sqlite3` or `ctest220`.

**Verdict:**
- **Much of `#6506`'s proposed architecture is already implemented on `main` (`f7c7ae0`):** 64-wide AVX-512 `tile->top_end_mask` (`c_wavefront_lower.c`), `#5928` branchless phrase/attribute memo (`c_wavefront_decl_phrase.c`), lazy prototype parameter deferral (`lazy_protos` + `wf_materialize_fn_proto_cold`), lazy `struct`/`union` body deferral (`lazy_structs` + `wf_materialize_struct_cold`), deferred `static inline` bodies (`inl_defs`), and unity-unit `static` function body deferral (`eng->lazy_static_fns`).
- **Gate #1 FAILS decisively on `raddbg` (`8.9%` unreferenced header decls; `13.6%` adding all unreferenced `static` defs; `19.0%` absolute Amdahl upper bound adding all phrase-loop/reject overhead).** On `raddbg`, **51.7% (`10.27 M` cyc)** of `FILE_SCOPE` is live data-table initializers (`stream_init_extern_req` `4.54 M` + `obj_def_extern_req` `3.95 M` + `obj_def_static_ref` `1.78 M`), **17.3% (`3.45 M`)** is mandatory `typedef`/`enum`, and **7.8% (`1.56 M`)** is live emitted function headers. Therefore **Gate #3 (`>= 35%` `FILE_SCOPE` drop on `raddbg`) is mathematically unreachable via lazy declaration skipping**.
- **Gate #1 also falls short on `radbin` (`29.2%` unref header decls; `43.8%` with unref `static` defs) and `lnk` (`26.4%` unref header decls; `39.1%` with unref `static` defs)**, though adding `phrase_listed_ovh` (`11.0%` / `10.2%`) brings the combined `listed_inline_unref` + `phrase_listed_ovh` + `fn_def_hdr_unref` pool to `~35%–38%` of `SUM_BUCKETS` on those two units.
- **Gate #1 PASSES on `musl1336` (`53.3%` pooled / `66.7%` `--no-preamble-pool --no-hdr-compose`)**, where `phrase_proto_unref` alone is `34.8%` (`7.17 M` cyc) pooled and `46.4%` (`17.61 M` cyc) uncached.

## 8-Workload `FILE_SCOPE` Rollup (Median of 3 Reps, Measured on 9700X CPU 2)

| Corpus | Uninstr Cold (`M` cyc) | Uninstr `FILE_SCOPE` (`M` cyc / `M` ins) | `SUM_BUCKETS` (`M` cyc / `M` ins) | A: Unref Header Decls | B: Unref Static Defs | C: Required `typedef`/`enum`/misc | D: Live Ref Decls & Data Inits | E: Phrase Loop / Reject Ovh | `A` % | `A+B` % | `A+B+E` % |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| **`raddbg`** | `167.64` | `18.53` / `77.59` | `19.88` / `73.60` | `1.78 M` | `0.93 M` | `3.45 M` | `12.55 M` | `1.08 M` | **8.9%** | 13.6% | 19.0% |
| **`radbin`** | `47.28` | `4.51` / `16.03` | `5.23` / `15.22` | `1.52 M` | `0.76 M` | `0.74 M` | `1.35 M` | `0.81 M` | **29.2%** | 43.8% | 59.3% |
| **`lnk`** | `61.71` | `4.77` / `16.01` | `5.66` / `15.53` | `1.49 M` | `0.72 M` | `0.85 M` | `1.70 M` | `0.88 M` | **26.4%** | 39.1% | 54.5% |
| **`musl1336`** | `114.34` | — | `20.61` / `59.63` | `10.99 M` | `0.12 M` | `3.17 M` | `5.55 M` | `0.76 M` | **53.3%** | 53.9% | 57.6% |
| **`musl1336_nocache`** | `198.51` | — | `37.93` / `122.08` | `25.30 M` | `0.12 M` | `5.38 M` | `6.03 M` | `1.09 M` | **66.7%** | 67.0% | 69.9% |
| **`lua33`** | `38.74` | — | `4.31` / `11.58` | `1.54 M` | `0.00 M` | `1.33 M` | `1.19 M` | `0.26 M` | **35.8%** | 35.8% | 41.8% |
| **`sqlite3`** | `46.37` | `2.23` / `6.07` | `2.48` / `6.06` | `0.31 M` | `0.00 M` | `0.15 M` | `1.82 M` | `0.19 M` | **12.5%** | 12.5% | 20.2% |
| **`shell`** | `16.62` | `0.87` / `2.24` | `0.98` / `2.28` | `0.19 M` | `0.00 M` | `0.13 M` | `0.60 M` | `0.07 M` | **19.2%** | 19.2% | 26.3% |

Bucket instructions reconcile to `95%–102%` of uninstrumented `--perf-stages` `FILE_SCOPE` instructions on all 5 single-TU corpora (`raddbg` 94.9%, `radbin` 94.9%, `lnk` 97.0%, `sqlite3` 99.8%, `shell` 101.8%). The remaining difference between `FS_TOTAL` and `SUM_BUCKETS` is `rdpmc` read overhead inside `FILE_SCOPE`.

## Actionable `FILE_SCOPE` Pools Exposed by the Census

1. **Consecutive `static __inline__` intrinsics (`listed_inline_unref` + `phrase_listed_ovh`):**
   - `raddbg`: `0.93 M` + `0.60 M` = `1.53 M` cyc (`7.7%` of `FILE_SCOPE`, 5,050 intrinsics)
   - `radbin`: `0.91 M` + `0.57 M` = `1.48 M` cyc (`28.4%` of `FILE_SCOPE`, 5,058 intrinsics)
   - `lnk`: `0.91 M` + `0.58 M` = `1.49 M` cyc (`26.2%` of `FILE_SCOPE`, 5,057 intrinsics)
   - `musl1336`: `0.71 M` + `0.14 M` = `0.85 M` cyc (`4.1%`, 4,882 intrinsics); `_nocache`: `1.94 M` + `0.23 M` = `2.17 M` cyc (14,862 intrinsics)
   - Mechanism: `wf_fs_phrase_run` exits its `;`-delimited phrase loop on every `{`-bodied `static __inline__` intrinsic (`phrase_listed_ovh`) and calls out-of-line `wf_fs_listed_decl`, which re-parses identical prefix tokens (`static __inline__ RetType __attribute__((...))`) and scans `rbrace_b0_mask` from `p` instead of `tail + 1`. `wf_inl_store_body` itself is only `0.15 M` insns (`~29` insns/intrinsic).
2. **Unreferenced plain `static` function headers in unity units (`fn_def_hdr_unref`):**
   - `raddbg`: `0.55 M` cyc (993 unref vs 2,305 ref)
   - `radbin`: `0.51 M` cyc (1,013 unref vs 494 ref)
   - `lnk`: `0.45 M` cyc (899 unref vs 1,466 ref)
   - Mechanism: Under `eng->lazy_static_fns`, plain `static` functions eagerly parse parameters and bind function types before `wf_flush_queued_fns` defers their bodies to `inl_defs`.
3. **Phrase-loop per-prototype overhead (`phrase_proto_unref` + `phrase_typedef_req`):**
   - `musl1336`: `7.17 M` + `1.30 M` = `8.47 M` cyc (`41.1%` of `FILE_SCOPE`, 91,401 decls)
   - `musl1336_nocache`: `17.61 M` + `2.60 M` = `20.22 M` cyc (`53.3%`, 239,553 decls)
   - `lua33`: `1.17 M` + `0.43 M` = `1.60 M` cyc (`37.0%`, 14,355 decls)
   - `raddbg` / `radbin` / `lnk`: `0.85 M` / `0.60 M` / `0.59 M` cyc
   - Mechanism: `wf_fs_phrase_run` issues a 64B ZMM load for an 8-token header check followed by a duplicate 8B load; `wf_fs_param_tokens` loads 64B for `< 32` tokens; `wf_fs_bind_params` unconditionally stores 192B and allocates a `lazy_protos` slot even for `typedef`s (10,758 on `musl1336`) and `(void)` prototypes; `wf_attr_memo` and `wf_fs_tail_effect` unconditionally load/compare the high-16 `datas + 16` ZMM lane even when `len <= 16`.

## Files

- `summary/census_summary.txt`: full per-corpus group rollups and sorted bucket breakdowns
- `raw/perf_stages.txt`: uninstrumented `--perf-stages 3` on `sqlite3`, `shell`, `raddbg`, `radbin`, `lnk`
- `raw/cold_perf.txt`: uninstrumented `perf stat` (`cycles:u`, `instructions:u`, `branches:u`, `branch-misses:u`) on all 8 workloads
- `raw/census_raw.txt`: raw `rdpmc` bucket dumps (3 reps × 8 workloads)
- `raw/receipt_before.txt`, `raw/receipt_after.txt`, `raw/bins.sha256`: host receipts and binary SHA-256 hashes
- `scripts/`: instrumentation header (`fsk6506.h`), patcher (`patch_census6506.py`), build/run/analysis scripts (`bp_build_census.sh`, `bp_run_census.sh`, `analyze_census6506.py`)
- `sha256sums.txt`: checksums of all files in this record
