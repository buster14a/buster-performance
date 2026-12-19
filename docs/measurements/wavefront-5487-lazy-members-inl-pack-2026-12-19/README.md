# Wavefront [0C] #5487 (C4): Lazy `eng->members` Indexing & Unified `VPCOMPRESSD` Deferred Inline Store

9700X measurement receipts for [`buster14a/buster#5487`](https://github.com/buster14a/buster/issues/5487) (part of `#4961`), targeting `FILE_SCOPE` struct-member population (`wf_member_insert`) and deferred unity body storage (`wf_inl_store_body`) under strict `0C` rules (single-threaded, cold fresh process, full C17 conformance, standalone `.o` output, bit-for-bit identical `.o` outputs, `+0 B` in `.text.wf_hot_*` and `.text.wf_warm_*`).

## Provenance

- **Host:** `benchpress` (AMD Ryzen 7 9700X, Zen 5, AVX-512), `Linux benchpress 6.18.50-2-lts #1 SMP PREEMPT_DYNAMIC x86_64`
- **CPU / lock setup:** CPU 2 pinned (`cpu2_gov=performance`, SMT sibling `cpu10_online=0`), every build, parity, benchmark, perf, and gate run serialized per run via `~/buster-fast-bench/exclusive.sh` (`loadavg` `0.01–0.65`, zero busy competing processes).
- **Toolchain:** pinned Clang `23.1.4` (`7a941dfb2877a0b8cf30323fefa85ad019e0b0f5`), `-O3 -march=znver5 -fno-strict-aliasing -Wall -Wextra -Werror`, static `-Wl,-e,wf_cc_start`
- **Base commit (`buster`):** `4e277e0edb69e39e58dfb236704c97f932c1e460`
- **Head commit (`buster`):** `5a7ba9978dc94a472726f7688ceb3a1c86f7460c`
- **Date:** `2026-12-19`

## Design Summary & Zen 5 Ablation Findings

1. **L1-warm lazy `eng->members` population (`BUSTER_WF_STRUCT_MEMBERS_INDEXED`, `BUSTER_WF_MEMB_SMALL_LIMIT = 4`):**
   - `wf_member_insert` appends to `eng->struct_fields` and keeps `wf_member_l1_put` (pre-warming the `64 KiB` direct-mapped `member_l1`), while skipping `512 KiB` `eng->members` hash probing unless `BUSTER_WF_STRUCT_MEMBERS_INDEXED` is already set.
   - *Zen 5 law:* removing `wf_member_l1_put` from `wf_member_insert` regressed `FUNC_BODY` (`+5 K..+21 K` cold `member_l1`-miss branch mispredicts) because `M2.5b` already defers unparsed file-scope structs, leaving `73.5%–99.5%` of inserted fields referenced. Keeping `wf_member_l1_put` avoids cold misses while eliminating `512 KiB` random probes and preamble `WF_PRE_K_SET` work; `K=4` beat `K=8` on 5/6 corpora.
   - On a `member_l1` eviction miss for an unindexed struct, `wf_member_lookup_unindexed_cold` scans `<= 4`-field structs inline without touching `eng->members`, and lazily indexes `> 4`-field complete structs once in 8-wide `_mm_prefetch` batches via `wf_member_hash_insert_cold` (preserving `memb_dirty_sets` and `#5216` sticky warm-reset undo records).
2. **Unified contiguous `VPCOMPRESSD` deferred inline store (`BUSTER_WF_INL_DATA_PACKED`):**
   - Only token kinds `< 16 || >= 142` carry `tile->data` payloads (`~30%` of deferred unity tokens). For `eng->lazy_static_fns` (unity builds), `wf_inl_store_body_packed_cold` packs `[kind bytes][0..3 B align][VPCOMPRESSD payload-only data dwords]` contiguously inside `eng->inl_data`, leaving `eng->inl_kind` untouched (`+16 MiB` region never faulted) and eliminating `64 B`-per-function `inl_kind` alignment waste.
   - `wf_inl_expand_data_cold` expands packed bodies into L1/L2-hot `own_kind`/`own_data` on emission (satisfying `wf_structure_tile`'s aligned `_mm512_load_si512` and cutting `FUNC_BODY` L1D and DTLB misses); `wf_inl_prefetch_body` prefetches one linear stream.
   - Drops unity MaxRSS by **5.96 MiB on `raddbg`** (`72.25 → 66.29 MiB`, `5 → 2` deferred-store 2 MiB THPs) and **4.08–4.10 MiB on `lnk`/`radbin`** (`3 → 1` THP).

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
| `.text.unlikely.` | 411,657 | 413,914 | +2,257 |

- `nm -u` glibc allowlist check: **0 unexpected symbols (PASS)**.

## Exact Object Parity (`parity/final_parity_summary.txt`)

- **1,374 / 1,374 exact SHA-256 `.o` matches, 0 corpora differed** (`sqlite3`: 1, `shell`: 1, `radbin`: 1, `lnk`: 1, `raddbg`: 1, `lua`: 33, `musl`: 1,336).

## 3-Placement Paired Cold `wf_bench` (`raw/pair_*_p{0,1040,2096}.{txt,raw}`)

`--cpu 2 --reps 25 --repeat 2 --pair` (25 timed rounds after warm-up round 0; no SMT sibling online; 1 `exclusive.sh` hold per corpus):

| Corpus | pad=0 (base→head ms, ratio) | pad=1040 (ratio) | pad=2096 (ratio) | Median ratio (after-itself) | Median delta | Median ratio (after-other) |
| --- | --- | --- | --- | --- | --- | --- |
| `raddbg` | `32.003 → 31.185` (`0.9744`) | `0.9690` | `0.9743` | **`0.9743`** | **`-2.57%`** | `0.9828` (`-1.72%`) |
| `lnk` | `11.440 → 11.166` (`0.9761`) | `0.9749` | `0.9785` | **`0.9761`** | **`-2.39%`** | `0.9967` (`-0.33%`) |
| `radbin` | `8.864 → 8.657` (`0.9767`) | `0.9743` | `0.9773` | **`0.9767`** | **`-2.33%`** | `0.9983` (`-0.17%`) |
| `sqlite3` | `8.613 → 8.607` (`0.9994`) | `0.9953` | `1.0009` | **`0.9994`** | **`-0.06%`** | `1.0001` (`+0.01%`) |
| `shell` | `3.179 → 3.171` (`0.9975`) | `0.9934` | `1.0006` | **`0.9975`** | **`-0.25%`** | `0.9965` (`-0.35%`) |
| `lua` | `7.587 → 7.566` (`0.9973`) | `1.0002` | `1.0006` | **`1.0002`** | **`+0.02%`** | `0.9986` (`-0.14%`) |
| `musl` | `23.632 → 23.474` (`0.9933`) | `0.9938` | `0.9919` | **`0.9933`** | **`-0.67%`** | `0.9927` (`-0.73%`) |

*(On unity builds `raddbg`/`lnk`/`radbin`, `head`'s smaller 26–66 MiB footprint leaves more input hot in the 32 MiB L3 for the subsequent `base` arm while `base`'s extra 2–3 THPs evict L3 before `head`, accounting for the asymmetric after-other gap; on equal-RSS `musl`, both arms show the same ~0.19 ms binary-switch gap and identical `-0.67%`/`-0.73%` win.)*

## Zero-Multiplex 3×4-PMC `perf stat -j` (`perf/perf_summary.tsv`, `pad=0`, `-r 9`)

All **42 / 42** JSON files verified at **`100.00%`** `pcnt-running` (zero multiplexing):

| Corpus | Total cyc Δ (M) | Total Δ% | User cyc Δ (M) | Kernel cyc Δ (M) | Insns Δ (M) | Bmiss Δ (K) | L1D miss Δ (K) | L2DC miss Δ (K) | L1I miss Δ (K) | OC miss Δ (K) | MaxRSS (MiB) |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | --- |
| `raddbg` | **-4.940** | **-2.88%** | -3.213 | -1.727 | +1.966 | +2.1 | +8.3 | -58.2 | +12.4 | -208.9 | `72.25 → 66.29` (`-5.96`) |
| `lnk` | **-1.852** | **-2.98%** | -0.619 | -1.233 | +0.837 | -2.4 | -34.4 | -23.9 | +5.6 | +84.1 | `30.11 → 26.03` (`-4.08`) |
| `radbin` | **-1.217** | **-2.52%** | -0.220 | -0.996 | +0.576 | +0.6 | -19.5 | -14.7 | +2.6 | +55.0 | `29.04 → 24.94` (`-4.10`) |
| `sqlite3` | **-0.077** | **-0.16%** | -0.055 | -0.022 | +0.059 | +3.3 | +1.4 | -0.8 | +8.0 | -103.8 | `22.37 → 22.37` |
| `shell` | **-0.188** | **-1.09%** | -0.173 | -0.014 | -0.020 | -1.1 | -0.4 | -0.5 | -4.5 | -33.1 | `11.55 → 11.55` |
| `lua` | **-0.113** | **-0.27%** | +0.013 | -0.126 | -0.093 | -0.0 | -6.7 | -5.4 | -27.3 | -22.1 | `15.20 → 15.20` |
| `musl` | **-0.736** | **-0.56%** | -0.863 | +0.127 | -0.263 | -14.6 | -20.9 | -9.3 | -111.3 | -744.6 | `30.16 → 30.16` |

## Warm `--perf-stages 5` Highlights (`logs/final_stages.txt`)

- **`raddbg`:** uninstrumented warm ref `27.061 → 26.691 ms` (`146.273 → 144.357 M`, `-1.916 M` excluding cold THP faults); `FILE_SCOPE` `12.301 → 12.035 M` (`-0.266 M`, L1D `-17.9 K`, bmiss `-2.0 K`); `FUNC_BODY` `53.722 → 52.690 M` (`-1.032 M`, L1D `-86.2 K`, L1I `-76.5 K`, DTLB `3.14 → 1.54 K` `-51%`, backend stalls `39.54 → 33.17 M` slots).
- **`lnk`:** warm ref `9.895 → 9.771 ms` (`54.067 → 53.575 M`, `-0.492 M`); `FILE_SCOPE` `3.749 → 3.663 M` (`-0.086 M`, L1D `-17.7 K`, bmiss `-1.6 K`); `FUNC_BODY` `21.158 → 20.896 M` (`-0.262 M`, L1D `-50.2 K`, DTLB `0.98 → 0.07 K` `-93%`).
- **`radbin`:** `FILE_SCOPE` `3.237 → 3.185 M` (`-0.052 M`, L1D `-14.0 K`, bmiss `-1.5 K`); `FUNC_BODY` `11.684 → 11.651 M` (L1D `-32.8 K`).

## Gates (`gates/gate_*.log`)

All 11 `wf_gates` checks **PASS** on `benchpress` (`znver5`, `buster-ld`):
- `build` (9.86s), `self` (3.04s — including `lazy_member.c`, extended `unity.c`, 59/59 units & 2,795/2,795 tile builds, `preamble/check.sh`), `tile` (0.18s), `ctest` (0.33s, 220/220), `sqlite` (1.29s), `lua` (0.47s), `musl` (0.10s, 1,336/1,336), `rad` (4.32s, 5/5 + 8/8), `san` (1.28s, ASan+UBSan+LSan+label check), `msan` (17.97s, MSan track-origins=2), `tsan` (1.37s, TSan `--wf-pipe` byte-equal vs `buster-wf-cc`).
