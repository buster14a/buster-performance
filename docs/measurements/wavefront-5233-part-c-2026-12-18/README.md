# Wavefront `#5233` Part C — Eliminate `wf_intern_mark_batch_macros_cold` Whole-Tile Rescan (2026-12-18)

Implementation verification and Ryzen 7 9700X paired cold A/B record for
[buster14a/buster#5233](https://github.com/buster14a/buster/issues/5233) **Part C ONLY**
(Part of [#4961](https://github.com/buster14a/buster/issues/4961)), following the locked front-end census in
`buster-performance@d52623416` (`docs/measurements/wavefront-5271-5243-5233-fe-census-2026-12-18`).

Parts A (`T1L > 24 B`) and B (`wf_intern_chunk64` integer unification) are intentionally excluded per the locked
census audit (`#5233#issuecomment-7836021900` and `#5233#issuecomment-7836764720`).

## Scope & Implementation Summary

- **Deleted** `wf_intern_mark_batch_macros_cold` and its post-tile rescan in `wf_intern_tile`
  (census baseline: `1.247 M` cyc / `1.11%` total and `15.28 K` branch misses on `musl 1,336`, `0.325 M` cyc /
  `0.83%` on `Lua 33`; `61.35%` / `67.01%` of calls scanned whole tiles and marked zero tokens).
- **Top-level tile dispatch (`ZERO` single-TU hot-FE overhead):** `wf_intern_tile` checks
  `eng->batch_ident_persist && eng->has_macros` once per tile and dispatches to
  `wf_intern_tile_batch_mac_cold` (`BUSTER_WF_WARM_FE`, `noinline`), sharing `wf_intern_block_scan` with the
  single-TU path so single-TU compiles execute zero per-block checks and keep `wf_intern_batch_t1s_4w`,
  `wf_intern_batch_t1_2w`, `wf_intern_t1s_miss_body`, `wf_intern_t1_miss_body`, and `wf_intern_batch_t1l`'s
  probe loop untouched.
- **Fused branchless batch interners (`BUSTER_WF_WARM_FE`, `noinline`):** `wf_intern_batch_t1s_4w_mac` and
  `wf_intern_batch_t1_2w_mac` fuse a branchless `is_macro_bits` bit-test + `cmov` directly into the identifier
  store path (plus post-miss tagging on resolved T1S/T1M misses), and `wf_intern_drain_t1l_mac_cold` tags
  `> 24 B` T1L/L2 identifiers.
- **Cross-TU base-kind invariant enforcement:** enforced `wf_t1_store_kind` in `wf_t1s_update_kind`,
  `wf_t1_update_kind`, `wf_intern_batch_t1l` L2-miss install, `wf_hdr_replay_seg_cold`,
  `wf_populate_t1_l2_from_pool_cold` (evicting `25..56 B` predefs from `t1_long`), and the `batch_ident_persist`
  activation transition when `id_lazy_mode == 0u`, so stale `WF_TOK_MACRO_IDENT` kinds cannot leak across batch
  TUs or `#undef`.
- **Regression coverage:** added warm multi-TU batch macro-isolation regression test in
  `tests/wavefront/preamble/check.sh` covering CLI `-D`/`#undef` across T1S/T1M/T1L/`>56 B` tiers,
  keyword-as-macro (`kw_mac`), `__LINE__` dyn-line macros, and header replay.

## Provenance & Verification Gates

- **Base (`origin/main`):** `ba8c36d4f167d7f7ea2f0d1c92c25276a403a843`
- **Candidate (`agy-5233-part-c`):** `f99459a110444697af39492ca64fdcaab00555bb`
- **Host:** `benchpress` (AMD Ryzen 7 9700X, Linux `6.18.50-2-lts`, `cpu2_gov=performance`, `cpu10_online=0` SMT off,
  `perf_paranoid=-1`), pinned Clang `23.1.4` (`-O3 -march=znver5 -fno-strict-aliasing -Wall -Wextra -Werror`), every
  command serialized under per-command `exclusive.sh`.
- **`wf_gates`:** **9/9 PASS** (`build`, `self`, `tile`, `ctest` 220/220, `sqlite`, `lua` 33u x 3 orders x 5 scripts,
  `musl` 1,336u, `rad` 5/5 + 8/8 official tests, `san` ASan+UBSan + `BUSTER_WF_CHECK_LABELS=1`).
- **`build.sh --config Release` + `build.sh check-call-graph --config Release`:** PASS
  (`10` TUs, `6153` functions, `0` unallowed cycles, `0` split variables).
- **`.o` byte-identity parity:** **1,374 / 1,374 exact SHA-256 match** across all 7 canonical corpora
  (`sqlite3` 1, `shell` 1, `Lua` 33, `musl` 1,336, `radbin` 1, `lnk` 1, `raddbg` 1).
- **Undefined symbols (`nm -u wf_cc.o`):** empty diff vs base.
- **PMC & recording hygiene:** `100.00%` running share on every `perf stat -j -r 5` event (`<= 4` events per capture);
  `PERF_RECORD_THROTTLE=0` on both `musl` and `Lua` `perf record` captures; `wf_intern_mark_batch_macros_cold`
  absent (`0.00%`).

## 3-Placement Paired Cold A/B (`wf_bench --cpu 2 --reps 21 --pair`)

Placements: `WF_PAD_BYTES={0, 1040, 2096}` (6 distinct binary SHA-256s in `raw/bin_sha256.txt`, shifted addresses in
`raw/nm_placements.txt`). Ratios are `cand / base` (`< 1.0000` is faster).

| Corpus | `p0` (after itself) | `p1040` (after itself) | `p2096` (after itself) | `med3` ratio (after itself) | `med3` base (ms) | `med3` cand (ms) | `Δ` `med3` (ms) | `med3` ratio (after other) |
|---|---:|---:|---:|---:|---:|---:|---:|---:|
| **`musl 1,336`** | **`0.9907`** | **`0.9956`** | **`0.9975`** | **`0.9956` (3/3)** | `25.346` | `25.264` | **`-0.082`** | **`0.9966` (3/3)** |
| **`Lua 33`** | **`0.9895`** | `1.0030` | **`0.9947`** | **`0.9947` (2/3)** | `7.803` | `7.756` | **`-0.047`** | **`0.9944` (2/3)** |
| `sqlite3` | `0.9977` | `1.0013` | `1.0002` | `1.0002` | `8.344` | `8.332` | `-0.012` | `1.0003` |
| `shell` | `0.9981` | `1.0035` | `0.9985` | `0.9985` | `3.158` | `3.152` | `-0.006` | `0.9991` |
| `radbin` | `0.9993` | `1.0052` | `0.9991` | `0.9993` | `9.340` | `9.334` | `-0.006` | `1.0000` |
| `lnk` | `0.9977` | `1.0046` | `0.9955` | `0.9977` | `11.838` | `11.876` | `+0.038` | `1.0014` |
| `raddbg` | `0.9999` | `1.0011` | `0.9944` | `0.9999` | `34.532` | `34.530` | `-0.002` | `1.0006` |

## Hardware Counters (`perf stat -j -r 5`, `p0`, `100.00%` running share)

| Corpus | Event | Base | Cand | Delta | Delta % | Running % |
|---|---|---:|---:|---:|---:|---:|
| **`musl 1,336`** | `cycles:u` | `112,754,017` | `111,756,253` | **`-997,764`** | **`-0.88%`** | `100.00%` |
| **`musl 1,336`** | `instructions:u` | `303,033,605` | `301,907,636` | **`-1,125,969`** | **`-0.37%`** | `100.00%` |
| **`musl 1,336`** | `branches:u` | `47,856,137` | `47,480,440` | **`-375,697`** | **`-0.79%`** | `100.00%` |
| **`musl 1,336`** | `branch-misses:u` | `1,040,172` | `1,011,079` | **`-29,093`** | **`-2.80%`** | `100.00%` |
| **`musl 1,336`** | `L1-dcache-load-misses:u` | `8,037,218` | `8,033,549` | `-3,669` | `-0.05%` | `100.00%` |
| **`musl 1,336`** | `cpu/event=0x64,umask=0x08/u` | `1,039,247` | `1,083,399` | `+44,152` | `+4.25%` | `100.00%` |
| **`musl 1,336`** | `L1-icache-load-misses:u` | `1,398,303` | `1,333,858` | **`-64,445`** | **`-4.61%`** | `100.00%` |
| **`Lua 33`** | `cycles:u` | `39,616,702` | `38,920,731` | **`-695,971`** | **`-1.76%`** | `100.00%` |
| **`Lua 33`** | `instructions:u` | `94,315,233` | `94,130,084` | **`-185,149`** | **`-0.20%`** | `100.00%` |
| **`Lua 33`** | `branches:u` | `15,794,973` | `15,723,280` | **`-71,693`** | **`-0.45%`** | `100.00%` |
| **`Lua 33`** | `branch-misses:u` | `523,606` | `513,586` | **`-10,020`** | **`-1.91%`** | `100.00%` |
| **`Lua 33`** | `L1-dcache-load-misses:u` | `1,018,757` | `1,015,247` | `-3,510` | `-0.34%` | `100.00%` |
| **`Lua 33`** | `cpu/event=0x64,umask=0x08/u` | `248,586` | `244,617` | `-3,969` | `-1.60%` | `100.00%` |
| **`Lua 33`** | `L1-icache-load-misses:u` | `381,726` | `362,000` | **`-19,726`** | **`-5.17%`** | `100.00%` |
| `sqlite3` | `cycles:u` | `42,928,270` | `42,761,995` | `-166,275` | `-0.39%` | `100.00%` |
| `sqlite3` | `instructions:u` | `97,154,442` | `97,136,436` | `-18,006` | `-0.02%` | `100.00%` |
| `sqlite3` | `branches:u` | `13,256,951` | `13,254,645` | `-2,306` | `-0.02%` | `100.00%` |
| `sqlite3` | `branch-misses:u` | `638,203` | `633,738` | `-4,465` | `-0.70%` | `100.00%` |

## Single-TU `--perf-stages` Verification (`sqlite3` and `raddbg`, 5 reps)

- `sqlite3`: `INTERN` `10.427M -> 10.404M` insns (`-23K`), `0.896M -> 0.893M` branches (`-3K`), `uninstrumented_ref` `42.338M -> 42.190M` cyc (`-0.148M`).
- `raddbg`: `INTERN` `66.751M -> 66.444M` insns (`-307K`), `59.54K -> 53.99K` L1I misses (`-9.3%`), `uninstrumented_ref` `153.509M -> 153.027M` cyc (`-0.482M`).

## Files

- `summary/ab_paired_summary.tsv` — 3-placement paired cold A/B summary across all 7 corpora.
- `summary/perf_stat_summary.tsv` — non-multiplexed `perf stat -j -r 5` counter summary (`100.00%` running share).
- `scripts/run_5233c_benchpress.sh` — exact 9700X verification script executed under per-command `exclusive.sh`.
- `raw/` — host provenance, binary SHA-256s, placement `nm` tables, `nm -u` symbol lists, disassembly, all 9 `wf_gates` outputs, `build.sh`/`check-call-graph` logs, `1,374`-object SHA-256 lists, all 21 `wf_bench --pair` `.txt`/`.raw`/`.meta` receipts, `perf stat` JSONs, `perf record` throttle & cycle reports, and `--perf-stages` dumps.
