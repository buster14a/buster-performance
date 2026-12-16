# Wavefront Stage 2 Interner & Zero-Copy Source Identifier Slices (#5103)

- **Issue:** [buster14a/buster#5103](https://github.com/buster14a/buster/issues/5103) (parent [#4961](https://github.com/buster14a/buster/issues/4961))
- **Date (UTC):** 2026-12-16
- **Host:** `benchpress` — AMD Ryzen 7 9700X (Zen 5, 8 cores, SMT sibling offline on pinned core), Linux 6.18.50-2-lts, Clang 23.1.4 (`-O3 -g -march=znver5 -fno-strict-aliasing -Wall -Wextra -Werror`)
- **Base commit (`buster14a/buster`):** `91c075c0`

## Summary of Kept Changes

1. **1-pass OOO 4-way SoA `T1S` (1..8 B identifiers):** Replaced the 1,534 B 2-pass stack-buffered `wf_intern_batch_t1s_4w` loop with a 320 B 1-pass AVX-512 `k`+vector (`vpcmpeqq -> vpcompressq -> vmovd/vpextrb`) loop backed by a `preserve_most` miss handler (`wf_intern_t1s_miss_ctx`). Keeps all lookups inside the 1 MB L2 without stack store/reload traffic.
2. **MAB-matched 24-entry `T1M` with 32-bit miss bitmask (9..24 B identifiers):** Tuned `BUSTER_WF_T1_MINI = 24u` (matching Zen 5's L1D line-fill buffer capacity) and replaced the per-item `m_j[nm] = j` stack store and 8-argument cold call in `wf_intern_batch_t1_2w` with a branchless `uint32_t miss_mask` (`miss_mask |= miss << j`) and 3-argument `wf_intern_resolve_t1_mask_cold` (regular `BUSTER_WF_WARM_FE`, avoiding `preserve_most` callee-save prologue bloat on cold unity builds).
3. **Zero-copy `eng->src` identifier slices + 8-ahead `wf_build_elf` prefetch:** Single-TU compiles (`!batch_mode && !batch_ident_persist`) tag `ident_str_off[id]` with `BUSTER_WF_IDENT_SRC_BIT` (`0x80000000u`) to slice directly into the monotonic `eng->src` arena instead of copying into `eng->str_pool`, and tag `WfObjSym.name_off` with `ident_id` so `wf_build_elf` avoids `strlen()`. An 8-ahead prefetch of `wf_ident_ptr(eng, pid)` in `wf_build_elf` eliminates scattered `eng->src` DTLB/L2 latency in `ELF_WRITE`. Reduced `str_pool` `MADV_POPULATE_WRITE` prefixes accordingly.
4. **Unity `T1L` (`t1_long`) & `T1M` sizing:** Kept `BUSTER_WF_T1L_SIZE = 2048u` (128 KB) for non-unity builds, added `BUSTER_WF_T1L_UNITY_SIZE = 8192u` (512 KB, inside the 6 MB THP unity `hot_slab`) for unity builds, and raised `BUSTER_WF_T1_GROW_PCT = 70u` with `BUSTER_WF_T1_UNITY_SHIFT = 16u` (zero mid-`STAGE_LEX` table grows).
5. **`wf_intern_block` / `wf_intern_chunk64` CSE + fast int parsing:** Reused the full-chunk `group` vector and `nums` (`ki`) mask across `wf_intern_block` and `wf_intern_chunk64` (eliminating a duplicate `vpcmpeqb` + `kmovq` per 64 tokens), collapsed per-bucket `>32` ident checks into one cold branch, guarded 2+ digit int bucketing on `k_r1 != 0u`, and added a branchless 4..8-digit decimal fast path in `wf_parse_ints_batch`.

## Rejected Approaches (Measured on 9700X)

- **L1D-chunked `LEX+INTERN` (512/1024/2048 tiles) & smaller `BUSTER_WF_PP_SUBTILE_CAP` (4096/8192):** Doubled L2 misses due to L1D/L2 working-set thrashing between `LEX`, `INTERN`, and `PP` tables.
- **`BUSTER_WF_INTERN_BLK = 512/1024/4096`:** `2048u` was the strict optimum on 9700X.
- **3-tier `T1M16` (3-way SoA 9..16 B between `T1S` and `T1M24`):** Won `INTERN` on `raddbg_main.c` (`-1.73M` cyc), but added unpredictable `len <= 16` branches in `STAGE_LEX` (`+0.33M..0.42M` cyc, `+3.7K..12K` branch misses) and regressed 3-placement cold wall on `shell.c` (`+0.45%`), `radbin_main.c` (`+0.24%`), `lua_batch` (`+0.59%`), and `musl_batch` (`+0.91%`).
- **Inline 1–2 digit int parsing inside `wf_lex_tile_core`:** Regressed `STAGE_LEX` (dispatch/branch-bound).
- **1-pass OOO on `T1M` (9..24 B):** Regressed `raddbg` `INTERN` by `+2.14M` cycles (`BE_STAL +22M`) because 4 MB `T1M` exceeds the 1 MB L2 and needs explicit prefetching; 2-wide YMM VAES in Pass 1 also lost due to `vperm2i128` latency delaying prefetches.
- **`preserve_most` on per-chunk `wf_intern_resolve_t1_mask_cold`:** Added ~200 B of callee-save prologue/epilogue executed ~15K times on cold `raddbg` and shifted adjacent `.text.wf_warm_be` helpers into an L1I set conflict (`FUNC_BODY +1.54M` cycles, `+330K` L1I misses); switching to regular `BUSTER_WF_WARM_FE` restored `FUNC_BODY` and dropped `INTERN` further.
- **Direct-mapped scalar MRU front caches, 5-way ZMM `WfT1Set8`, `kmovd+tzcnt` on `T1S`, 2-pass `T1S`, disabling 2-way MRU promotion (`+6.15M` cyc on `raddbg`):** All regressed on 9700X.

## 9700X Paired Cold `wf_bench` Across 3 Code Placements (`p0` / `p1040` / `p2096`)

Full log: [`wf_bench_7corpora_full.log`](wf_bench_7corpora_full.log).

| Corpus | Reps | `p0` ratio (base -> final) | `p1040` ratio (base -> final) | `p2096` ratio (base -> final) | 3-placement mean ratio | Faults (base -> final) | RSS KB (base -> final) |
| --- | ---: | --- | --- | --- | ---: | --- | --- |
| `sqlite3.c` | 25 | `0.9891` (`9.004 -> 8.902 ms`, `1.068 GB/s`) | `0.9901` (`9.020 -> 8.936 ms`) | `0.9909` (`9.007 -> 8.920 ms`) | **`0.9900` (-1.00%)** | `929 -> 896` (**-33**) | `21,688 -> 21,496` (**-192**) |
| `shell.c` | 15 | `0.9872` (`3.459 -> 3.436 ms`) | `0.9942` (`3.458 -> 3.438 ms`) | `0.9936` (`3.461 -> 3.429 ms`) | **`0.9917` (-0.83%)** | `691 -> 650` (**-41**) | `12,500 -> 12,180` (**-320**) |
| `raddbg_main.c` | 7 | `0.9910` (`35.317 -> 35.344 ms`) | `0.9990` (`35.337 -> 35.345 ms`) | `0.9996` (`35.358 -> 35.381 ms`) | **`0.9965` (-0.35%)** | `4,410 -> 4,252` (**-158**) | `66,928 -> 66,192` (**-736**) |
| `radbin_main.c` | 11 | `0.9900` (`11.287 -> 11.175 ms`) | `0.9969` (`11.223 -> 11.156 ms`) | `0.9983` (`11.240 -> 11.224 ms`) | **`0.9951` (-0.49%)** | `1,589 -> 1,528` (**-61**) | `25,104 -> 24,860` (**-244**) |
| `lnk.c` | 11 | `0.9856` (`13.881 -> 13.759 ms`) | `0.9914` (`13.803 -> 13.702 ms`) | `1.0030` (`13.770 -> 13.775 ms`) | **`0.9933` (-0.67%)** | `1,717 -> 1,649` (**-68**) | `26,860 -> 26,612` (**-248**) |
| `lua_batch` (33u) | 11 | `1.0004` (`9.412 -> 9.417 ms`) | `1.0016` (`9.383 -> 9.409 ms`) | `1.0001` (`9.360 -> 9.380 ms`) | `1.0007` (+0.07%) | `1,273 -> 1,273` (0) | `11,796 -> 11,612` (-184) |
| `musl_batch` (1336u) | 7 | `0.9943` (`28.643 -> 28.561 ms`) | `0.9928` (`28.715 -> 28.505 ms`) | `1.0059` (`28.459 -> 28.595 ms`) | **`0.9977` (-0.23%)** | `1,684 -> 1,684` (0) | `23,552 -> 23,556` (+4) |

## Non-Multiplexed `--perf-stages` (Warm, Pinned Core 2)

Full logs: [`perf_stages_base.log`](perf_stages_base.log), [`perf_stages_final.log`](perf_stages_final.log).

### `sqlite3.c` (5 reps)

| Metric | Base (`91c075c0`) | Final | Delta |
| --- | ---: | ---: | ---: |
| Uninstrumented wall / cycles | `8.479 ms` / `44.779M` | `8.423 ms` / `44.542M` | `-0.66%` / `-0.237M` |
| Total instructions | `105.170M` | `102.252M` | **`-2.918M` (-2.8%)** |
| `INTERN` cycles | `4.256M` | `3.749M` | **`-0.507M` (-11.9%)** |
| `INTERN` instructions | `14.164M` | `11.122M` | **`-3.042M` (-21.5%)** |
| `INTERN` L1D loads / misses | `6.505M` / `157.98K` | `4.980M` / `151.83K` | **`-23.4%`** / `-3.9%` |
| `INTERN` `BE_STAL` / `OC_MISS` | `6.612M` / `0.389M` | `4.802M` / `0.311M` | **`-27.4%`** / **`-20.1%`** |
| `ELF_WRITE` cycles | `0.222M` | `0.215M` | `-0.007M` |

### `raddbg_main.c` (3 reps)

| Metric | Base (`91c075c0`) | Final | Delta |
| --- | ---: | ---: | ---: |
| Uninstrumented wall / cycles | `30.488 ms` / `163.431M` | `30.219 ms` / `161.910M` | **`-0.88%`** / **`-1.521M`** |
| Total instructions | `542.742M` | `537.110M` | **`-5.632M` (-1.0%)** |
| `INTERN` cycles | `21.609M` | `20.721M` | **`-0.888M` (-4.1%)** |
| `INTERN` instructions | `77.997M` | `71.830M` | **`-6.167M` (-7.9%)** |
| `INTERN` L1D loads / misses | `30.732M` / `925.82K` | `27.713M` / `902.33K` | **`-9.8%`** / `-2.5%` |
| `INTERN` L1I misses / `OC_MISS` | `62.53K` / `1.446M` | `52.72K` / `1.080M` | **`-15.7%`** / **`-25.3%`** |
| `INTERN` `BE_STAL` | `43.890M` | `41.754M` | **`-2.136M` (-4.9%)** |
| `ELF_WRITE` cycles | `1.224M` | `1.244M` | `+0.020M` |

## Verification & Receipts

- [`wf_gates.log`](wf_gates.log): **9/9 PASS** (`38.81s` — Release/static/ASan+UBSan+`BUSTER_WF_CHECK_LABELS=1`, `--test`, preamble pool, 65 tile targets, `4k==24k==48k`, `batch==single`, c-testsuite 220/220, SQLite 0/14, Lua 33u × 3 link orders, musl 1,336u, RAD 5/5 + 8/8 official tests).
- [`bitid.log`](bitid.log): **7/7 BIT-IDENTICAL `.o`** vs `91c075c0` (`sqlite3.c`, `sqlite3.c --wf-pipe`, `shell.c`, `raddbg_main.c`, `raddbg_main.c --wf-pipe`, `radbin_main.c`, `lnk.c`).
- [`call_graph.log`](call_graph.log): `./build.sh --config Release && ./build.sh check-call-graph --config Release` PASS (`0 cycles, 15 allowed, 0 split variables`).
- [`host.txt`](host.txt): Host CPU/kernel/loadavg, Clang 23.1.4 revision, binary SHA-256s, `.text` size (`+168 B`), and per-symbol sizes (`wf_intern_batch_t1s_4w`: `1,534 -> 320 B`).
- [`wf_bench_p0_check.log`](wf_bench_p0_check.log): Independent `p0` paired cold check on `sqlite3.c` (`0.9878`, `1.069 GB/s`) and `raddbg_main.c` (`0.9898`, `1.006 GB/s`).
