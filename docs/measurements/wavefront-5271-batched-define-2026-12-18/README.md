# Wavefront `#5271`: Inline T1M/T1S `#define` Interning and 16-Wide Burst Prefetch

Measurement record for [buster14a/buster#5271](https://github.com/buster14a/buster/issues/5271) (Part of [#4961](https://github.com/buster14a/buster/issues/4961)), following census [d52623416](../wavefront-5271-5243-5233-fe-census-2026-12-18/).

## Provenance

- **Host:** `benchpress` — AMD Ryzen 7 9700X (8-core Zen 5), Linux `6.18.50-2-lts`, `cpu2` pinned (`cpu10` SMT sibling offline), governor `performance`, boost `1`, every build/test/bench/perf command executed under per-command `exclusive.sh`.
- **Compiler:** Clang `23.1.4` (`7a941dfb2877a0b8cf30323fefa85ad019e0b0f5`), canonical `wf_gates.c` Release flags (`-O3 -march=znver5 -fno-strict-aliasing -Wall -Wextra -Werror`, static `-Wl,-e,wf_cc_start`, `pad_p{0,1040,2096}.o` linked **first** before `wf_cc.o`).
- **Base (`origin/main`):** `d7e486682acda2082ef9de247137c8afe10ea0fe`
- **Head (`agy/wf-5271-batched-define-intern`):** `753153171a52d4024374091e95188e12cbfb5d36`
- **Full provenance & binary hashes:** [`provenance.txt`](provenance.txt)

## Summary of Change (`V44B`)

1. **`wf_define_intern_fast`** (`src/buster/compiler/c_wavefront_intern.c`, shared by `wf_register_define` and `wf_pp_define_full_cold`): prioritizes `9..24 B` T1M (`71%–74%` of `#define` names) with single-load 2-way AVX-512 probing (`_mm512_test_epi64_mask`) and inline zero-copy (`BUSTER_WF_IDENT_SRC_BIT` on single-TU) / `str_pool` insertion, plus inline 4-way AVX2 T1S (`1..8 B`) hits. Preserves `#5233` Part C's `batch_ident_persist` invariant and leaves `wf_intern_mark_batch_macros_cold` untouched.
2. **Unified `wf_register_define` / `wf_register_define_empty`**: `3x16 B` SIMD `WfMacro` stores (`wf_def_mw0_hi`), out-of-line `BUSTER_WF_PRESERVE_COLD_OZ` cold hooks (`wf_def_note_mac_mut_cold`, `wf_def_bump_mac_ver_cold`, `wf_define_tag_name_cold`), and an 8-byte tail call for `wf_register_define_empty`.
3. **Zero-call burst prefetch (`wf_prefetch_define_burst_leaf`)**: triggered in `wf_handle_directive` at `def_streak >= 3` on single-TU and header-recording runs (`!eng->batch_ident_persist || eng->hdr_rec_active`), scanning up to 16 consecutive `#define` lines with a 1-instruction `vpcmpltub(v, '0')` name-end scan and overlapping `_MM_HINT_T0` prefetches for both T1M (`9..24 B`) and T1S (`1..8 B`) target sets.
4. **Code layout delta** ([`nm_placements.txt`](nm_placements.txt)): `.text.wf_hot_be`, `.text.wf_hot_enc`, `.text.wf_hot_fe`, and `.text.wf_warm_be` are unchanged (`0 B` delta); `.text.wf_warm_fe` grew `+272 B` (`0x376f3 -> 0x37803`). `p0` (`wf_lower_function` at `0x4a9000`) and `p2096` (`0x4aa000`) have identical 4 KB alignment between base and head; `p1040` shifts head across the `0x4a9000 -> 0x4aa000` boundary.

## Paired Cold A/B Results (`wf_bench --cpu 2 --reps 21 --pair --raw`)

All ratios are `head / base` in the **`after itself`** state (`#5266`); raw samples and `after other` medians are in [`pair_summary.tsv`](pair_summary.tsv) and [`pair/`](pair/).

| Corpus | `p0` (`after itself`) | `p1040` (`after itself`) | `p2096` (`after itself`) | 3-pad median ratio | 3-pad mean (`base -> head` ms) |
|---|---:|---:|---:|---:|---:|
| `sqlite3` (1 TU) | `0.9996` (`8.387 -> 8.384`) | `1.0028` (`8.389 -> 8.412`) | **`0.9845`** (`8.515 -> 8.383`) | `0.9996` | `8.430 -> 8.393` (`0.9956`) |
| `shell` (1 TU) | `1.0007` (`3.190 -> 3.192`) | `1.0022` (`3.193 -> 3.200`) | **`0.9885`** (`3.221 -> 3.184`) | `1.0007` | `3.201 -> 3.192` (`0.9971`) |
| `lua` (33 TUs) | **`0.9970`** (`7.763 -> 7.739`) | `1.0031` (`7.777 -> 7.802`) | **`0.9861`** (`7.853 -> 7.744`) | **`0.9970`** | `7.798 -> 7.762` (`0.9954`) |
| `musl` (1,336 TUs) | `0.9999` (`25.139 -> 25.137`) | `1.0038` (`25.051 -> 25.147`) | **`0.9913`** (`25.249 -> 25.031`) | `0.9999` | `25.146 -> 25.105` (`0.9983`) |
| `radbin` (1 TU) | **`0.9979`** (`9.058 -> 9.039`) | **`0.9993`** (`9.069 -> 9.063`) | **`0.9863`** (`9.166 -> 9.040`) | **`0.9979`** | `9.098 -> 9.047` (`0.9945`) |
| `lnk` (1 TU) | **`0.9960`** (`11.619 -> 11.572`) | `1.0013` (`11.599 -> 11.614`) | **`0.9823`** (`11.777 -> 11.569`) | **`0.9960`** | `11.665 -> 11.585` (`0.9932`) |
| `raddbg` (1 TU) | **`0.9940`** (`34.449 -> 34.242`) | **`0.9961`** (`34.471 -> 34.335`) | **`0.9838`** (`34.698 -> 34.137`) | **`0.9940`** | `34.539 -> 34.238` (`0.9913`) |

## Non-Multiplexed 4-PMC `perf stat -j -r 5` (`100.00%` running share)

Two separate 4-event passes (`<= 4` events/pass; every event verified at `100.00%` `pcnt-running`), full data in [`perf_stat_summary.tsv`](perf_stat_summary.tsv), [`perf_stat_musl_3p.tsv`](perf_stat_musl_3p.tsv), and [`perf/`](perf/):

| Corpus (`pad`) | `cycles:u` | `instructions:u` | `branches:u` | `branch-misses:u` | `L1-dcache-loads:u` | `ls_dmnd_fills_from_sys.all:u` | `l2_cache_req_stat.ls_rd_blk_c:u` | `l2_cache_req_stat.ic_fill_miss:u` |
|---|---:|---:|---:|---:|---:|---:|---:|---:|
| `raddbg` (`p0`) | **`-1.67 M` (`-1.04%`)** | `+0.36 M` (`+0.07%`) | `-33.4 K` (`-0.05%`) | `-1.2 K` (`-0.10%`) | **`-636.9 K` (`-0.36%`)** | **`-10.7 K` (`-0.50%`)** | `+0.1 K` (`+0.01%`) | **`-2.0 K` (`-0.84%`)** |
| `lua` (`p0`) | `+64.7 K` (`+0.16%`) | `-57.3 K` (`-0.06%`) | `-24.8 K` (`-0.16%`) | `-2.3 K` (`-0.44%`) | **`-154.6 K` (`-0.39%`)** | **`-2.6 K` (`-0.41%`)** | `+0.5 K` (`+0.20%`) | **`-1.4 K` (`-0.97%`)** |
| `musl` (`p0`) | `+1.07 M` (`+0.94%`) | **`-1.05 M` (`-0.35%`)** | **`-320.7 K` (`-0.67%`)** | `+4.8 K` (`+0.46%`) | **`-1.07 M` (`-0.85%`)** | `-1.6 K` (`-0.03%`) | **`-12.7 K` (`-1.23%`)** | `+7.6 K` (`+1.64%`) |
| `musl` (`p2096`) | **`-1.03 M` (`-0.90%`)** | **`-1.05 M` (`-0.35%`)** | **`-320.7 K` (`-0.67%`)** | `+10.9 K` (`+1.04%`) | **`-1.10 M` (`-0.87%`)** | `+0.8 K` (`+0.01%`) | `+6.4 K` (`+0.60%`) | `+24.6 K` (`+5.47%`) |

### Rejected Alternatives Verified on 9700X

- **Stack-staged 1-pass SoA batch (`V40B/C`, `V45`)**: Staging 8–16 simple `#define`s into stack SoA arrays added `+1.04 M..+2.00 M` instructions and `+7.5 K..+64 K` L2DC misses over `V44B` on `musl` (`25.148 ms` vs `25.105 ms` 3-pad mean) while failing to cover `FULL` macro bursts (e.g., `bits/syscall.h`) and adding `~2.5 KB` to `.text.wf_warm_fe`.
- **Unconditional burst prefetch on `batch_ident_persist` (`V44C`)**: Cut `musl` demand fills by `-36.5 K` and `raddbg` to `0.9890 / 0.9950 / 0.9823`, but added `+1.64 M` re-scanning/re-hashing instructions on `musl` (`25.149 ms` vs `25.105 ms` 3-pad mean; `1.0076` at `p1040`).
- **T1M-only prefetch without T1S (`V44E`)**: Lost `-1.05 M` cycles and `-22 K` L2DC misses on `musl` and `-0.8%` on `lua` relative to `V44B`'s combined T1M+T1S prefetch.

## Correctness & Verification Receipts

- **`1,374/1,374` 7-corpus `.o` SHA-256 byte-identity** + **`220/220` c-testsuite `.o` SHA-256 byte-identity**: [`parity_summary.txt`](parity_summary.txt), [`objects_1374.sha256`](objects_1374.sha256).
- **`wf_gates`** ([`wf_gates_summary.txt`](wf_gates_summary.txt)): `build`, `self` (including `def_burst` / `def_burst_crlf` across all 65 tile targets 16–80), `tile`, `sqlite`, `lua`, `musl`, `rad`, `san` (ASan+UBSan + label check including `def_burst.c`), and `-MD` depfile all **PASS**. `ctest` fails only on upstream `00216.c` ([buster#5474](https://github.com/buster14a/buster/issues/5474), `#5440` regression on `origin/main` — base and head produce identical `.o` SHA-256 `9a0de54c21ecebfe4cd031f7d12da1b32a81ce4cc438e878c96737cb3a20084c`).
- **Build & Call Graph (`#5365`)**: [`build_release.log`](build_release.log), [`check_call_graph.log`](check_call_graph.log) (`0` new cycles in `wf_cc.ll`, `wf_driver.ll`, and `compiler`).
- **glibc `nm -u` allowlist**: [`wf_cc_head.undef`](wf_cc_head.undef) (empty — `0` ungated symbols), [`wf_cc_head_undef_all.txt`](wf_cc_head_undef_all.txt).
