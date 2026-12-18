# Wavefront #5279 (Target C1): Cold-Kernel, Arena & Hex-Scan Receipt (`c2a33d6` -> `agy/5279-cold-kernel-arena`)

Measurement and verification receipt for [buster14a/buster#5279](https://github.com/buster14a/buster/issues/5279) (Target C1 from V3.5-C `be1e4ba6e` / `wavefront-5483-v35c-post7f17-map-2026-12-18`), measured on `benchpress` (AMD Ryzen 7 9700X, CPU 2 pinned, `cpu10` offline, `performance` governor, THP `[always]` / `defrag=[madvise]`, pinned Clang 23.1.4, per-command `exclusive.sh`, `<= 4` HW PMCs/pass verified at `100.00%` running share, `PERF_RECORD_THROTTLE=0`).

## Scope (strictly 3 files)

All edits are strictly inside `src/buster/compiler/c_wavefront.c`, `src/buster/compiler/c_wavefront_intern.c`, and `src/buster/compiler/c_wavefront_lex.c` (`BUSTER_WF_T1_UNITY_SHIFT` in `c_wavefront_base.h` and `c_wavefront_pp.c` are untouched):

1. **`hot_slab` + `l2_idents` write-before-read (`c_wavefront_intern.c`):** Pre-touch `t1s_sets`, every 2 MiB boundary + tail of `t1_sets`, and `l2_idents` (when `warm_reset_count == 0` and the tables are empty) in `wf_populate_t1_l2_from_pool_cold`, plus fresh `>= 2 MiB` mmaps in `wf_t1_grow_cold` and `wf_t1s_grow_cold`. Eliminates Linux shared-huge-zero-page read-then-COW `do_huge_pmd_wp_page` faults to **`0.00%`** across all 5 profiled corpora.
2. **`MADV_NOHUGEPAGE` on `5,120 KiB` `xm` scratch (`c_wavefront.c`):** Added in `wf_pre_pool_get_cold` so batch corpora (`musl1336` 0.6% fill, `lua33` 2.7% fill) drop 1 wasted 2 MiB THP each (`-2.1 MiB` RSS).
3. **Zero-grow unity `dense_slab` packing + in-place Block 2 heavy-unity promotion + tightened 2x `wf_grow_*_cold` (`c_wavefront.c`):**
   - Reserves 5 THPs virtually (`MAP_NORESERVE`) for `is_unity` `dense_slab`; only 3 THPs are touched on standard unity (`radbin`/`lnk`: `6,045,312 B <= 6,291,456 B`, 246 KiB headroom, steady at `12` THPs).
   - Moves unused non-batch `*_dirty_ids`, unity `raw_bytes`, and unity `buf1_kind` to `slab` (`s`), populating unity sparse buffers in one `wf_map_ranges_cold(uf, 3)` call, and places Block 2 (`ident_*`, `macro_*`, `relocs`) at the tail of `dense_slab`.
   - `wf_promote_heavy_unity_cold` (SIMD `.c"` include scan, threshold `>= 56` includes) promotes Block 2 in place (`ident=73728`, `macro=24576`, `relocs=98304`; `9,899,648 B <= 10,485,760 B`, 586 KiB headroom inside 5 THPs) before predef seeding. Eliminates all 10 `raddbg` grows (`10 -> 0`, `10.46 -> 0.00 MiB` in `grow_slab`, `4.15 -> 0.00 MiB` `memmove`, `smaps` THPs `23 -> 19` = `-4`, `vmstat` THPs `22 -> 18` = `-4`, RSS `-8.0 MiB`).
4. **Upgraded `wf_lex_hex_bytes` (`c_wavefront_lex.c`):** 3-uop `vpermi2b` nibble decode + validation, 320 B full-line (64 B out) 5-byte-stride loop without software prefetch (relying on Zen 5's hardware L2 stream prefetcher), line-1 aligner, and 6-byte-stride (`"0xHH, "`) AVX-512 fast path (`95 B -> 16 B`).
   - *Evaluated and excluded (`exp4b`, `16-64 KiB` unity header `mmap` in `c_wavefront_pp.c`):* isolated test saved `-1` THP (`-2.06 M` k on `raddbg`, `-1.21 M` k on `radbin`, `-0.68 M` k on `lnk`) and `-0.39%..-0.82%` after-itself wall, but regressed `+0.10%..+1.18%` after-other wall and lies outside this PR's 3-file boundary (`c_wavefront_pp.c` belongs to `#5371`/`#5489`).

## Summary Tables (base `c2a33d6` vs final `head`)

### 1. 3-Placement Cold Wall (`WF_PAD_BYTES={0,1040,2096}`, `#5266` `wf_bench --pair --reps 15 --repeat 2`, CPU 2)

Full per-placement table: `out/bench_3place.tsv`.

| Corpus | Base `after itself` MED3 (ms) | Head `after itself` MED3 (ms) | Delta `after itself` (MED3) | Per-placement `after itself` (`p0 / p1040 / p2096`) | Delta `after other` (MED3) | RSS Base -> Head (KiB) |
|---|---:|---:|---:|---|---:|---:|
| `raddbg` | `34.132` | `33.396` | **`-2.16%`** | `-2.16% / -2.14% / -2.43%` | `-2.08%` | `84,104 -> 75,948` (`-8,156`) |
| `musl1336` | `25.164` | `24.938` | **`-1.01%`** | `-1.29% / -0.69% / -1.01%` | `-0.72%` | `32,868 -> 30,700` (`-2,168`) |
| `lua33` | `7.752` | `7.746` | **`-0.42%`** | `-0.82% / +0.19% / -0.42%` | `-0.37%` | `19,520 -> 17,452` (`-2,068`) |
| `lnk` | `11.594` | `11.582` | **`-0.42%`** | `-0.42% / -0.10% / -0.55%` | `-0.64%` | `32,736 -> 32,780` (`+44`) |
| `sqlite3` | `8.379` | `8.378` | **`-0.25%`** | `-0.25% / -0.01% / -0.27%` | `-0.17%` | `22,772 -> 22,712` (`-60`) |
| `shell` | `3.194` | `3.186` | **`+0.00%`** | `-0.39% / +0.00% / +0.18%` | `+0.02%` | `12,516 -> 12,380` (`-136`) |
| `radbin` | `9.083` | `9.097` | `+0.06%` | `-0.04% / +0.16% / +0.06%` | `-0.25%` | `31,640 -> 31,688` (`+48`) |

### 2. Cold 4-PMC `perf stat` (`100.00%` Running Share Across All 28 JSONs) + `/proc/vmstat` THP Deltas

Full table: `out/perf_4pmc_vmstat.tsv`.

| Corpus | `cycles:u` Base -> Head (M) | `cycles:k` Base -> Head (M) | Total Cycles Delta (M / %) | `IPC` Base -> Head | `L1D` Miss Base -> Head (K) | `vmstat` THPs/run Base -> Head |
|---|---:|---:|---:|---:|---:|---:|
| `raddbg` | `157.96 -> 156.37` (`-1.59`) | `25.29 -> 22.86` (`-2.43`) | **`-4.02 M` (`-2.19%`)** | `3.052 -> 3.076` | `4,269.4 -> 4,155.2` (`-114.2`) | **`22 -> 18` (`-4.0`)** |
| `musl1336` | `112.35 -> 111.45` (`-0.91`) | `26.01 -> 25.11` (`-0.90`) | **`-1.80 M` (`-1.30%`)** | `2.687 -> 2.709` | `7,912.5 -> 7,917.3` | **`14 -> 13` (`-1.0`)** |
| `lua33` | `39.20 -> 38.86` (`-0.34`) | `4.10 -> 3.53` (`-0.57`) | **`-0.91 M` (`-2.10%`)** | `2.407 -> 2.427` | `998.3 -> 998.5` | **`8 -> 7` (`-1.0`)** |
| `sqlite3` | `43.36 -> 42.95` (`-0.41`) | `2.94 -> 2.78` (`-0.16`) | **`-0.56 M` (`-1.22%`)** | `2.267 -> 2.288` | `791.4 -> 792.4` | `5 -> 5` (`0.0`) |
| `shell` | `15.37 -> 15.19` (`-0.18`) | `2.13 -> 1.95` (`-0.19`) | **`-0.37 M` (`-2.09%`)** | `2.318 -> 2.345` | `266.7 -> 265.3` | `4 -> 4` (`0.0`) |
| `lnk` | `54.74 -> 54.61` (`-0.13`) | `8.71 -> 8.49` (`-0.22`) | **`-0.35 M` (`-0.55%`)** | `2.709 -> 2.716` | `1,313.0 -> 1,307.9` | **`12 -> 12` (`0.0`)** |
| `radbin` | `41.59 -> 41.58` (`-0.02`) | `8.04 -> 7.84` (`-0.20`) | **`-0.21 M` (`-0.43%`)** | `2.878 -> 2.879` | `1,049.0 -> 1,049.9` | **`12 -> 12` (`0.0`)** |

### 3. Disposable `smaps` THP & `wf_grow_*_cold` Audit (`out/smaps_grow_audit.tsv`)

| Corpus | `smaps` THPs Base -> Head | Grows Base -> Head | `grow_slab` Alloc Base -> Head (MiB) | `memmove` Copy Base -> Head (MiB) | `dense_slab` HWM Base -> Head (B) | `xm` THP Base -> Head |
|---|---:|---:|---:|---:|---:|---:|
| `raddbg` | **`23 -> 19` (`-4`)** | **`10 -> 0`** | **`10.46 -> 0.00`** | **`4.15 -> 0.00`** | `5,927,296 -> 9,899,648` | `0 -> 0` |
| `radbin` | **`12 -> 12` (`+0`)** | `0 -> 0` | `0.00 -> 0.00` | `0.00 -> 0.00` | `5,927,296 -> 6,045,312` | `0 -> 0` |
| `lnk` | **`12 -> 12` (`+0`)** | `0 -> 0` | `0.00 -> 0.00` | `0.00 -> 0.00` | `5,927,296 -> 6,045,312` | `0 -> 0` |
| `musl1336` | **`14 -> 13` (`-1`)** | `0 -> 0` | `0.00 -> 0.00` | `0.00 -> 0.00` | `1,972,864 -> 1,972,864` | **`1 -> 0`** |
| `lua33` | **`8 -> 7` (`-1`)** | `0 -> 0` | `0.00 -> 0.00` | `0.00 -> 0.00` | `1,972,864 -> 1,972,864` | **`1 -> 0`** |
| `sqlite3` | `6 -> 6` (`+0`) | `0 -> 0` | `0.00 -> 0.00` | `0.00 -> 0.00` | `3,579,264 -> 3,530,112` | `0 -> 0` |
| `shell` | `5 -> 5` (`+0`) | `0 -> 0` | `0.00 -> 0.00` | `0.00 -> 0.00` | `1,885,568 -> 1,836,416` | `0 -> 0` |

### 4. Cold `perf record -e cycles:k -g --call-graph fp` (`do_huge_pmd_wp_page` Audit, `THROTTLE=0`, `out/kprof_wp_page.tsv`)

| Corpus | Reps | Base/Head Throttle | Base `do_huge_pmd_wp_page` (% of `cycles:k` / M cyc/run) | Head `do_huge_pmd_wp_page` | Status |
|---|---:|---:|---:|---:|---|
| `raddbg` | 30 | `0 / 0` | `3.90%` (`1.083 M`) | **`0.00%` (`0.000 M`)** | `ELIMINATED` |
| `lnk` | 60 | `0 / 0` | `6.27%` (`0.578 M`) | **`0.00%` (`0.000 M`)** | `ELIMINATED` |
| `radbin` | 60 | `0 / 0` | `5.96%` (`0.508 M`) | **`0.00%` (`0.000 M`)** | `ELIMINATED` |
| `musl1336` | 30 | `0 / 0` | `1.75%` (`0.502 M`) | **`0.00%` (`0.000 M`)** | `ELIMINATED` |
| `sqlite3` | 100 | `0 / 0` | `6.76%` (`0.214 M`) | **`0.00%` (`0.000 M`)** | `ELIMINATED` |

## Correctness, Code Placement & Gate Verification

- **Object parity (`out/parity_1374.tsv`):** **`1,374/1,374 EXACT`** bit-identical `.o` SHA-256 vs `origin/main` (`c2a33d6`) across `sqlite3` (1), `shell` (1), `raddbg` (1), `radbin` (1), `lnk` (1), `lua33` (33), `musl1336` (1,336). Exact object identity guarantees **`0.00%`** SQLite/Lua runtime delta (`<= 2%` gate).
- **Full `wf_gates` (`wf_gates.log`):** **9/9 PASS** (`build`, `self`, `tile`, `ctest` 220/220, `sqlite` sys0+cli14, `lua` 33u x 3 link orders x 5 scripts, `musl` 1,336u + run set, `rad` 5/5 + 8/8 official tests, `san` ASan+UBSan+`BUSTER_WF_CHECK_LABELS`), all linked with tree-built `buster-ld`, plus standalone 6-byte-stride hex edge-case oracle vs Clang.
- **Hot/warm backend section sizes (`provenance.txt`):** `.text.wf_hot_be = 0x28d7` (**`+0 B`**), `.text.wf_warm_be = 0x6c23` (**`+0 B`**), `.text.wf_hot_fe = 0x4a5a` (**`+0 B`**).
- **Static checks:** `single_return check` = `0` violations; `style check tools/ci/style-allowed.txt` = `0` failures, `0` lowerable entries; `nm -u wf_cc.o` vs `tools/wavefront/wf_cc_glibc.allow` = `0` unexpected glibc symbols.

## Contents

- `provenance.txt` — host, kernel, CPU, governor, `cpu10`, THP, Clang version, `readelf -SW`, binary SHA-256s
- `wf_gates.log` — full 9/9 `wf_gates` log
- `out/bench_3place.tsv` — 3-placement cold `wf_bench --pair` summary
- `out/perf_4pmc_vmstat.tsv` — 4-PMC `perf stat` (`100.00%` share) + `/proc/vmstat` THP deltas
- `out/smaps_grow_audit.tsv` — disposable `smaps` THP + `wf_grow_*_cold` summary
- `out/kprof_wp_page.tsv` — `perf record -e cycles:k -g` `do_huge_pmd_wp_page` (`THROTTLE=0`) audit
- `out/parity_1374.tsv` — `1,374/1,374` object SHA-256 parity receipt
- `raw/bench_pair/`, `raw/perf_stat/`, `raw/probe/`, `raw/kprof/` — raw logs, JSONs, `smaps`, `arenas`, `grows`, and `perf report` outputs
- `SHA256SUMS` — SHA-256 checksums for every file in this record
