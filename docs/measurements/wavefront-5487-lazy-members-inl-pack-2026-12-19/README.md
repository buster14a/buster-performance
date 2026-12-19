# Wavefront [0C] #5487 (C4): Lazy `eng->members` Indexing & Unified `VPCOMPRESSD` Deferred Inline Store

9700X measurement receipts for [`buster14a/buster#5487`](https://github.com/buster14a/buster/issues/5487) (PR [`#5540`](https://github.com/buster14a/buster/pull/5540), part of `#4961`), targeting `FILE_SCOPE` struct-member population (`wf_member_insert`) and deferred unity body storage (`wf_inl_store_body`) under strict `0C` rules (single-threaded, cold fresh process, full C17 conformance, standalone `.o` output, bit-for-bit identical `.o` outputs, `+0 B` in `.text.wf_hot_*` and `.text.wf_warm_*`).

## Provenance

- **Host:** `benchpress` (AMD Ryzen 7 9700X, Zen 5, AVX-512), `Linux benchpress 6.18.50-2-lts #1 SMP PREEMPT_DYNAMIC x86_64`
- **CPU / lock setup:** CPU 2 pinned (`cpu2_gov=performance`, SMT sibling `cpu10_online=0`), every build, parity, benchmark, perf, and gate run serialized per run via `~/buster-fast-bench/exclusive.sh` (`loadavg` `0.47–1.11`, zero busy competing processes).
- **Toolchain:** pinned Clang `23.1.4` (`7a941dfb2877a0b8cf30323fefa85ad019e0b0f5`), `-O3 -march=znver5 -fno-strict-aliasing -Wall -Wextra -Werror`, static `-Wl,-e,wf_cc_start`
- **Base commit (`buster`):** `4e277e0edb69e39e58dfb236704c97f932c1e460`
- **Head commit (`buster`):** `cc6ffbbfa5859b3ee8b3fd2fe6365b6d93a72a62` (incorporating PR `#5540` review fixes over `5a7ba9978`)
- **Date:** `2026-12-19`

## Design Summary & Zen 5 Ablation Findings

1. **L1-warm lazy `eng->members` population with authoritative `struct_fields` fallback (`BUSTER_WF_STRUCT_MEMBERS_INDEXED`, `BUSTER_WF_MEMB_SMALL_LIMIT = 4`, `BUSTER_WF_MEMB_MAX_PROBES = 128`, `BUSTER_WF_MEMB_SATURATED = 2050`):**
   - `wf_member_insert` appends to `eng->struct_fields` and keeps `wf_member_l1_put` (pre-warming the `64 KiB` direct-mapped `member_l1`), while skipping `512 KiB` `eng->members` hash probing unless `BUSTER_WF_STRUCT_MEMBERS_INDEXED` is already set and the table is not saturated.
   - *Zen 5 law:* removing `wf_member_l1_put` from `wf_member_insert` regressed `FUNC_BODY` (`+5 K..+21 K` cold `member_l1`-miss branch mispredicts) because `M2.5b` already defers unparsed file-scope structs, leaving `73.5%–99.5%` of inserted fields referenced. Keeping `wf_member_l1_put` avoids cold misses while eliminating `512 KiB` random probes and preamble `WF_PRE_K_SET` work; `K=4` beat `K=8` on 5/6 corpora.
   - On a `member_l1` eviction miss for an unindexed struct, `wf_member_lookup_unindexed_cold` scans `<= 4`-field structs inline without touching `eng->members`, and lazily indexes `> 4`-field complete structs once in 8-wide `_mm_prefetch` batches via `wf_member_hash_insert_cold` (preserving `memb_dirty_sets` and `#5216` sticky warm-reset undo records).
   - **Review fix (`cc6ffbbfa`):** `BUSTER_WF_STRUCT_MEMBERS_INDEXED` is set only after every field fits within 128 probes; saturation marks `eng->memb_dirty_count = BUSTER_WF_MEMB_SATURATED` (`2050`, automatically triggering full table clear on reset and disabling preamble capture / sticky reset), stops further hash insertions, and finishes scanning `eng->struct_fields`. In addition, `wf_member_lookup_l2` and `wf_member_lookup_l2_fi` fall back to `wf_member_list_lookup_cold` on any indexed miss (including the 128-probe cutoff), so `eng->struct_fields` remains authoritative.
2. **Unified contiguous `VPCOMPRESSD` deferred inline store (`BUSTER_WF_INL_DATA_PACKED`):**
   - Only token kinds `< 16 || >= 142` carry `tile->data` payloads (`~30%` of deferred unity tokens). For `eng->lazy_static_fns` (unity builds), `wf_inl_store_body_packed_cold` packs `[kind bytes][0..3 B align][VPCOMPRESSD payload-only data dwords]` contiguously inside `eng->inl_data`, leaving `eng->inl_kind` untouched (`+16 MiB` region never faulted) and eliminating `64 B`-per-function `inl_kind` alignment overhead.
   - `wf_grow_inl_cold` explicitly zeroes a 16-dword (`64 B`) vector-load tail guard past `eng->inl_data_used` after copying the logical prefix.
   - `wf_inl_expand_data_cold` expands packed bodies into L1/L2-hot `own_kind`/`own_data` on emission (satisfying `wf_structure_tile`'s aligned `_mm512_load_si512` and cutting `FUNC_BODY` L1D and DTLB misses); `wf_inl_prefetch_body` prefetches one linear stream.
   - Drops unity MaxRSS by **5.95 MiB on `raddbg`** (`72.25 → 66.29 MiB`, `5 → 2` deferred-store 2 MiB THPs) and **4.08–4.10 MiB on `lnk`/`radbin`** (`3 → 1` THP).

## Section Size & Link Hygiene (`logs/section_diff.txt`, `logs/head_wf_cc_undef.txt`)

| Section | Base (B) | Head (B) | Delta (B) |
| --- | ---: | ---: | ---: |
| `.text.wf_hot_fe` | 20,829 | 20,829 | **+0** |
| `.text.wf_hot_be` | 10,458 | 10,458 | **+0** |
| `.text.wf_hot_enc` | 3,509 | 3,509 | **+0** |
| `.text.wf_warm_fe` | 237,541 | 237,541 | **+0** |
| `.text.wf_warm_be` | 17,896 | 17,896 | **+0** |
| `.text.wf_cold` | 13,623 | 13,623 | **+0** |
| `.text.wf_cold_tail` | 198 | 198 | **+0** |
| `.text` | 81,963 | 81,915 | **-48** |
| `.text.unlikely.` | 411,657 | 414,394 | +2,737 |

- `nm -u` glibc allowlist check: **0 unexpected symbols (PASS)**.

## Exact Object Parity (`parity/final_parity_summary.txt`)

- **1,374 / 1,374 exact SHA-256 `.o` matches, 0 corpora differed** (`sqlite3`: 1, `shell`: 1, `radbin`: 1, `lnk`: 1, `raddbg`: 1, `lua`: 33, `musl`: 1,336).

## 3-Placement Paired Cold `wf_bench` (`raw/pair_*_p{0,1040,2096}.{txt,raw}`)

`--cpu 2 --reps 25 --repeat 2 --pair` (25 timed rounds after warm-up round 0; no SMT sibling online; 1 `exclusive.sh` hold per corpus):

| Corpus | pad=0 (base→head ms, ratio) | pad=1040 (ratio) | pad=2096 (ratio) | Median ratio (after-itself) | Median delta | Median ratio (after-other) |
| --- | --- | --- | --- | --- | --- | --- |
| `raddbg` | `32.410 → 31.024` (`0.9573`) | `0.9687` | `0.9702` | **`0.9687`** | **`-3.13%`** | `0.9772` (`-2.28%`) |
| `lnk` | `11.599 → 11.118` (`0.9585`) | `0.9750` | `0.9737` | **`0.9737`** | **`-2.63%`** | `0.9946` (`-0.54%`) |
| `radbin` | `9.007 → 8.636` (`0.9588`) | `0.9724` | `0.9770` | **`0.9724`** | **`-2.76%`** | `0.9913` (`-0.87%`) |
| `sqlite3` | `8.893 → 8.567` (`0.9633`) | `0.9954` | `0.9980` | **`0.9954`** | **`-0.46%`** | `0.9950` (`-0.50%`) |
| `shell` | `3.239 → 3.160` (`0.9757`) | `0.9935` | `0.9996` | **`0.9935`** | **`-0.65%`** | `0.9944` (`-0.56%`) |
| `lua` | `7.690 → 7.563` (`0.9834`) | `1.0003` | `0.9963` | **`0.9963`** | **`-0.37%`** | `0.9960` (`-0.40%`) |
| `musl` | `24.018 → 23.597` (`0.9825`) | `0.9966` | `0.9966` | **`0.9966`** | **`-0.34%`** | `0.9947` (`-0.53%`) |

*(At `pad=0` in this build, `base` hit an L1I coloring outlier — e.g. `+331 K` L1I misses on `sqlite3` — which the 3-placement median filters out via `pad=1040` and `pad=2096`. On unity builds `raddbg`/`lnk`/`radbin`, `head`'s smaller 26–66 MiB footprint leaves more input hot in the 32 MiB L3 for the subsequent `base` arm while `base`'s extra 2–3 THPs evict L3 before `head`, accounting for the asymmetric after-other gap.)*

## Zero-Multiplex 3×4-PMC `perf stat -j` (`perf/perf_summary_p1040.tsv`, clean median placement `pad=1040`, `-r 9`)

All **42 / 42** `p1040` JSON files (and all **42 / 42** `p0` JSON files, also archived in `perf/`) verified at **`100.00%`** `pcnt-running` (zero multiplexing):

| Corpus | Total cyc Δ (M) | Total Δ% | User cyc Δ (M) | Kernel cyc Δ (M) | Insns Δ (M) | Bmiss Δ (K) | L1D miss Δ (K) | L2DC miss Δ (K) | L1I miss Δ (K) | OC miss Δ (K) | MaxRSS (MiB) |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | --- |
| `raddbg` | **-6.119** | **-3.54%** | -4.517 | -1.602 | +1.992 | -10.8 | +5.3 | -62.4 | -39.4 | +21.5 | `72.25 → 66.29` (`-5.95`) |
| `lnk` | **-1.742** | **-2.80%** | -0.658 | -1.084 | +0.846 | -5.0 | -33.1 | -26.1 | -9.2 | -9.4 | `30.11 → 26.03` (`-4.08`) |
| `radbin` | **-1.591** | **-3.28%** | -0.540 | -1.051 | +0.581 | -2.9 | -23.7 | -15.9 | -0.8 | -12.4 | `29.04 → 24.94` (`-4.10`) |
| `sqlite3` | **-0.331** | **-0.70%** | -0.321 | -0.009 | +0.066 | -2.9 | -0.9 | -1.9 | -21.2 | +33.0 | `22.37 → 22.31` |
| `shell` | **-0.240** | **-1.39%** | -0.222 | -0.018 | -0.019 | -2.2 | -2.2 | -1.1 | -4.5 | +2.6 | `11.55 → 11.55` |
| `lua` | **-0.071** | **-0.17%** | -0.021 | -0.049 | -0.088 | +1.7 | -9.0 | -3.0 | +6.8 | -137.5 | `15.20 → 15.20` |
| `musl` | **-0.114** | **-0.09%** | -0.229 | +0.115 | -0.245 | -6.7 | -15.0 | +10.9 | +110.1 | -332.1 | `30.16 → 30.10` |

## Warm `--perf-stages 5` Highlights (`logs/final_stages.txt`, captured on `5a7ba9978`, identical hot/warm paths)

- **`raddbg`:** uninstrumented warm ref `27.061 → 26.691 ms` (`146.273 → 144.357 M`, `-1.916 M` excluding cold THP faults); `FILE_SCOPE` `12.301 → 12.035 M` (`-0.266 M`, L1D `-17.9 K`, bmiss `-2.0 K`); `FUNC_BODY` `53.722 → 52.690 M` (`-1.032 M`, L1D `-86.2 K`, L1I `-76.5 K`, DTLB `3.14 → 1.54 K` `-51%`, backend stalls `39.54 → 33.17 M` slots).
- **`lnk`:** warm ref `9.895 → 9.771 ms` (`54.067 → 53.575 M`, `-0.492 M`); `FILE_SCOPE` `3.749 → 3.663 M` (`-0.086 M`, L1D `-17.7 K`, bmiss `-1.6 K`); `FUNC_BODY` `21.158 → 20.896 M` (`-0.262 M`, L1D `-50.2 K`, DTLB `0.98 → 0.07 K` `-93%`).
- **`radbin`:** `FILE_SCOPE` `3.237 → 3.185 M` (`-0.052 M`, L1D `-14.0 K`, bmiss `-1.5 K`); `FUNC_BODY` `11.684 → 11.651 M` (L1D `-32.8 K`).

## Gates (`gates/gate_*.log`, on `cc6ffbbfa`)

All 11 `wf_gates` checks **PASS** on `benchpress` (`znver5`, `buster-ld`):
- `build` (9.93s), `self` (3.06s — including `lazy_member.c`, `memb_sat.c` 42,000-field saturation, `unity_grow.c` single + batch `wf_grow_inl_cold` parity, 61/61 units & 2,795/2,795 tile builds, `preamble/check.sh`), `tile` (0.18s), `ctest` (0.34s, 220/220), `sqlite` (1.29s), `lua` (0.48s), `musl` (0.11s, 1,336/1,336), `rad` (4.32s, 5/5 + 8/8), `san` (1.33s, ASan+UBSan+LSan+label check including `lazy_member`, `memb_sat`, and batch `unity_grow`), `msan` (18.01s, MSan track-origins=2 including `lazy_member`, `memb_sat`, and batch `unity_grow`), `tsan` (1.37s, TSan `--wf-pipe` byte-equal vs `buster-wf-cc`).
