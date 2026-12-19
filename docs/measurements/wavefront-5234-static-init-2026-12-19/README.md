# Wavefront `#5234` (`C3`): AVX-512 Static-Initializer Packing & Struct-Burst Row Chaining (`0C` 9700X Qualification)

- **Issue:** [buster14a/buster#5234](https://github.com/buster14a/buster/issues/5234) (`C3` in Census `V3.5-C`, Roadmap [#5219](https://github.com/buster14a/buster/issues/5219), Part of [#4961](https://github.com/buster14a/buster/issues/4961))
- **Date (UTC):** `2026-12-19`
- **Host:** `benchpress` — AMD Ryzen 7 9700X 8-Core Processor, Linux `6.18.50-2-lts`, `governor=performance`, `boost=1`, pinned CPU 2 (`taskset -c 2` / `wf_bench --cpu 2`) under `exclusive.sh`
- **Compiler:** Pinned CI Clang `23.1.4` (`7a941dfb2877a0b8cf30323fefa85ad019e0b0f5`), `-O3 -march=znver5 -fno-strict-aliasing`
- **Base commit:** `3f705f862a800bc0884186dfbfaa880befe84221` (post-PR `#5519` / `#5371`)
- **Contract (`0C`):** Strictly single-threaded, cold fresh process, full C17 conformance, standalone `.o` output, **`1,374/1,374` exact SHA-256 `.o` parity** (`0.00%` runtime-quality delta), **`+0 B`** in all hot/warm/cold named sections (`.text.wf_hot_{fe,be,enc}`, `.text.wf_warm_{fe,be}`, `.text.wf_cold`, `.text.wf_cold_tail`), `.text` `-7,568 B` and `.text.unlikely.` `+28,624 B` (**net `+21,056 B`** across those two executable sections), `0` unexpected glibc symbols vs `tools/wavefront/wf_cc_glibc.allow`, `wf_gates` **`9/9 PASS`**, `clang --analyze` clean, `check-call-graph` **`0 cycles`**, `single_return` = `0`, `style` = `0`.

## Summary of Changes (`patch_5234.diff`)

Guided by the 7-corpus static-initializer shape census ([census_7corpora.txt](census_7corpora.txt)) and `perf annotate` on the 9700X:

1. **Zero-overhead `WfStructInfo.overlap_flags` (`HAS_OVERLAP` + `HAS_ANON`):**
   - Replaced `bool has_overlap` with `uint8_t overlap_flags` (`sizeof(WfStructInfo) == 24 B` unchanged; `complete` bits 3..7 preserved for the SysV struct ABI cache).
   - Set `BUSTER_WF_STRUCT_HAS_ANON` in `wf_flatten_anon_members_cold` and gated `wf_init_anon_frame_{global,local}_cold` on it (eliminating `22,712` zero-hit struct-table scans / `~1.13 M` cycles on `raddbg_main.c`).
   - Cached `si->size` in `WfInitFrame.stride` and `si->overlap_flags` in `WfInitFrame.elem_ty` for struct frames, removing repeated `wf_type_byte_size_fast` lookups.
2. **Flat struct-array kernels (`wf_init_flat_struct_array_avx512`, `u128_rows`, `bitor_rows`):**
   - `ng == 1 && stride <= 8 && !has_hi[0]` row-0 signature fast path with 8-byte `uint64_t` kind check and zero-inner-loop `n_id == 1 && n_int == 1` (`11,358` rows of `ZydisDecoderTreeNode`).
   - `wf_init_flat_struct_u128_rows_cold`: 1-ZMM separator/kind validation + branchless split-word (`w0_mask`, `w1_mask`, `straddle_f`) GPR `tzcnt`/`blsr` accumulation using a 64-byte `uint16_t f_sb[32]` (`(bw << 8) | sh`) + `_bzhi_u64` (zero `vpgatherdq`, zero ZMM stack spills; `7,811` rows of `ISTR_DEFINITIONS_*` where `i64=100%`).
   - `wf_init_flat_struct_bitor_rows_cold`: distributive-OR AVX-512 row validation (`((a | b) & mask) << sh == ((a & mask) << sh) | ((b & mask) << sh)`) + 1-instruction `_pdep_u64` word-0/word-1 token split + `_bzhi_u32` + `popcnt` field index + branchless `tzcnt`/`blsr` accumulation (`7,809` rows of `encoder_instructions[]`), with rare `>64`-token/exotic rows outlined to `wf_init_flat_struct_bitor_scalar_row_cold` (`BUSTER_WF_PRESERVE_COLD_OZ`).
   - `wf_init_flat_2d_struct_array_cold`: inline `nf == 2` `{ atom0, atom1 }` inner loop (`19,401` elements).
   - `wf_init_flat_int_array_avx512`: consume final trailing `WF_TOK_INT` before `WF_TOK_RBRACE` (`7,952` fewer `step_cold` iterations).
3. **Outlined register-resident struct burst + non-flat struct-array row chaining (`wf_init_global_struct_burst_cold`):**
   - Inline 1-ZMM narrow unescaped `<= 63 B` string-literal pointer (`"..."`, `("...")`, `(TYPEDEF*)"..."`, `(TYPEDEF*)("...")` — covers `str8_lit_comp` & `ZYDIS_MAKE_SHORTSTRING`) and `sizeof("...") +/- INT` (`wf_try_parse_init_sizeof_str`).
   - Inline 2-field `{ ptr_str, int_len }` sub-structs (`String8` / `ZydisShortString` nested inside metadata tables).
   - Inline small (`<= 8` elem) flat integer sub-arrays (`ZyanU16 size[3]` in `OPERAND_DEFINITIONS[]`).
   - Non-recursive depth-4 register packer `wf_try_pack_small_struct_u64` for `<= 8 B` scalar/designated/nested sub-structs/unions (`{ .encoding = ... }` and `{ .reg = { ..., { .reg = ... } } }` in `OPERAND_DEFINITIONS[]`), emitting a single `wf_store_u64_le8` store (zero `memset`, zero STLF).
   - Consecutive row chaining across `}, {` for non-flat struct arrays (`complete & 4` or non-scalar field 0 — never stealing flat-struct tiles from `wf_init_flat_struct_array_avx512`), with 4 KiB chunk pre-zeroing for `root_unbounded` and pure 1-byte bitfield flush (`eng->data_sec[bf_off] = bf_acc`) on fresh zeroed rows (eliminating per-row 12 B `memset` -> 1 B RMW STLF stalls).
4. **Code-placement isolation (`BUSTER_WF_PRESERVE_UNLIKELY`):**
   - Placed the four `-O3` static-init kernels in `.text.unlikely.` without `cold`/`minsize` and kept `wf_init_global_step_cold` and `wf_init_flat_struct_bitor_scalar_row_cold` in `BUSTER_WF_PRESERVE_COLD_OZ`, moving `7,568 B` out of `.text` into `.text.unlikely.` (`+28,624 B` in `.text.unlikely.`, net **`+21,056 B`** across `.text` + `.text.unlikely.`) while preserving **`+0 B`** in every `.text.wf_*` named section.

## Section Sizes (`readelf -SW` on `wf_cc.o`)

| Section | `base` (`3f705f862`) | `head` | Delta |
|---|---:|---:|---:|
| `.text.wf_hot_be` | `10,458 B` | `10,458 B` | **`+0 B`** |
| `.text.wf_warm_be` | `17,896 B` | `17,896 B` | **`+0 B`** |
| `.text.wf_hot_enc` | `3,509 B` | `3,509 B` | **`+0 B`** |
| `.text.wf_hot_fe` | `20,829 B` | `20,829 B` | **`+0 B`** |
| `.text.wf_warm_fe` | `236,917 B` | `236,917 B` | **`+0 B`** |
| `.text.wf_cold` | `13,621 B` | `13,621 B` | **`+0 B`** |
| `.text.wf_cold_tail` | `198 B` | `198 B` | **`+0 B`** |
| `.text` | `88,795 B` | `81,227 B` | `-7,568 B` |
| `.text.unlikely.` | `377,077 B` | `405,701 B` | `+28,624 B` |
| **`.text` + `.text.unlikely.` (net)** | `465,872 B` | `486,928 B` | **`+21,056 B`** |

## 7-Corpus 9700X Cold Paired & 4-PMC Results (`base` vs `head`, `#5266` 3-Placement)

All `wf_bench` runs pinned to CPU 2 (`--repeat 2`), `WF_PAD_BYTES = {0, 1040, 2096}` linked *before* `wf_cc.o` (verified via `nm -n`), `25` pairs/placement (`15` for `musl1336`). All 4-PMC `perf stat` runs (`p0`, `-r 5`) achieved **`minRun = 100.00%`** running share.

| Corpus | `p0` Wall (`after-self` / `after-other`) | `p1040` Wall (`self` / `other`) | `p2096` Wall (`self` / `other`) | 3p Mean (`self` / `other`) | `cycles:u` (`p0`) | Total Cycles (`p0`) | `insns:u` (`p0`) | `bmiss` (`p0`) | `OC` (`p0`) |
|---|---|---|---|---|---:|---:|---:|---:|---:|
| **`raddbg`** | `32.859 → 32.011 ms` (`0.9742` / `0.9743`) | `32.924 → 31.964 ms` (`0.9708` / `0.9723`) | `32.986 → 32.057 ms` (`0.9718` / `0.9719`) | **`-2.77%` / `-2.72%`** | **`-4.431 M`** (`153.259 → 148.828 M`) | **`-4.354 M` (`-2.47%`)** | **`-39.177 M` (`-8.00%`)** | `-6.6 K` | `-0.42 M` |
| **`radbin`** | `8.846 → 8.836 ms` (`0.9989` / `0.9990`) | `8.842 → 8.851 ms` (`1.0011` / `1.0002`) | `8.875 → 8.869 ms` (`0.9992` / `0.9993`) | **`-0.03%` / `-0.05%`** | `-0.184 M` | `-0.273 M` (`-0.56%`) | `-0.669 M` | `-0.2 K` | `-0.16 M` |
| **`lnk`** | `11.333 → 11.337 ms` (`1.0003` / `0.9998`) | `11.347 → 11.341 ms` (`0.9995` / `1.0002`) | `11.370 → 11.383 ms` (`1.0011` / `1.0014`) | `+0.03%` / `+0.05%` | `-0.381 M` | `-0.349 M` (`-0.56%`) | `-0.452 M` | `-0.5 K` | `-0.13 M` |
| **`sqlite3`** | `8.532 → 8.564 ms` (`1.0038` / `1.0038`) | `8.530 → 8.541 ms` (`1.0013` / `1.0017`) | `8.558 → 8.557 ms` (`0.9999` / `0.9999`) | `+0.17%` / `+0.18%` | `+0.042 M` | `+0.104 M` (`+0.22%`) | `+0.207 M` | `+1.8 K` | `+0.01 M` |
| **`shell`** | `3.154 → 3.157 ms` (`1.0011` / `1.0016`) | `3.155 → 3.162 ms` (`1.0020` / `0.9998`) | `3.159 → 3.175 ms` (`1.0051` / `1.0016`) | `+0.27%` / `+0.10%` | `+0.089 M` | `+0.037 M` (`+0.21%`) | `-0.083 M` | `+2.1 K` | `-0.04 M` |
| **`lua33`** | `7.677 → 7.688 ms` (`1.0015` / `1.0024`) | `7.693 → 7.734 ms` (`1.0054` / `1.0043`) | `7.711 → 7.751 ms` (`1.0051` / `1.0047`) | `+0.40%` / `+0.38%` | `+0.059 M` | `-0.108 M` (`-0.25%`) | `+0.019 M` | `+0.2 K` | `-0.25 M` |
| **`musl1336`** | `23.725 → 23.728 ms` (`1.0002` / `1.0003`) | `23.732 → 23.697 ms` (`0.9986` / `0.9980`) | `23.783 → 24.007 ms` (`1.0094` / `1.0082`) | `+0.27%` / `+0.21%` | `+0.385 M` | `+0.052 M` (`+0.04%`) | `+0.293 M` | `+1.9 K` | `+1.25 M` |

## Warm `--perf-stages 5` (`raddbg_main.c` & `sqlite3.c`)

| Corpus / Stage | Metric | `base` | `head` | Delta | % |
|---|---|---:|---:|---:|---:|
| **`raddbg` `FILE_SCOPE`** | `CYCLES_M` | `17.302 M` | **`12.309 M`** | **`-4.993 M`** | **`-28.86%`** |
| **`raddbg` `FILE_SCOPE`** | `INSNS_M` | `95.267 M` | **`56.753 M`** | **`-38.514 M`** | **`-40.43%`** |
| **`raddbg` `FILE_SCOPE`** | `BRANCH_M` | `18.771 M` | **`10.451 M`** | **`-8.320 M`** | **`-44.32%`** |
| **`raddbg` `FILE_SCOPE`** | `BMISS_K` | `69.27 K` | **`67.26 K`** | **`-2.01 K`** | `-2.90%` |
| **`raddbg` `FILE_SCOPE`** | `L1D_LD_M` | `34.246 M` | **`18.829 M`** | **`-15.417 M`** | **`-45.02%`** |
| **`raddbg` `FILE_SCOPE`** | `OC_MISS_M` | `1.277 M` | **`0.866 M`** | **`-0.411 M`** | **`-32.18%`** |
| **`raddbg` `FILE_SCOPE`** | `RETOPS_M` | `82.548 M` | **`49.800 M`** | **`-32.748 M`** | **`-39.67%`** |
| **`raddbg` `SUM_STAGES`** | `CYCLES_M` | `147.979 M` | **`144.194 M`** | **`-3.785 M`** | `-2.56%` |
| **`sqlite3` `FILE_SCOPE`** | `CYCLES_M` | `1.764 M` | `1.767 M` | `+0.003 M` | `+0.17%` |
| **`sqlite3` `SUM_STAGES`** | `CYCLES_M` | `43.796 M` | **`43.673 M`** | **`-0.123 M`** | `-0.28%` |

## Verification & Receipts

- **Bit-identical `.o` parity:** [`qual/parity_1374.tsv`](qual/parity_1374.tsv) — **`1,374/1,374` `MATCH`** across all 7 corpora.
- **Full gates:** [`qual/wf_gates.log`](qual/wf_gates.log) — **`9/9 PASS`** (`build`, `self`, `tile`, `ctest` 220/220, `sqlite` sys0+cli14, `lua` 33u × 3 × 5, `musl` 1,336u, `rad` 5/5 + 8/8, `san` ASan+UBSan+LSan + label check).
- **Static analysis & hygiene:** `clang --analyze -Xclang -analyzer-werror` clean (`wf_cc.c`, `wf_driver.c`), `./build.sh check-call-graph --config Release` = `0 cycles`, `single_return check` = `0`, `style check` = `0`, `nm -u` = `0` unexpected symbols ([`qual/nm_u_head.txt`](qual/nm_u_head.txt)).
- **Raw data:** [`qual/`](qual/) (`*_p{0,1040,2096}.{txt,tsv}`, `*_perf{A,B}_{base,head}.json`, `*_load.txt`, `stages_*.txt`, `perf_flat_raddbg_{base,head}.txt`, `readelf_{base,head}.txt`, `wf_bench_selftest.txt`, `provenance.txt`, `binaries.sha256`), [`census_7corpora.txt`](census_7corpora.txt), [`patch_5234.diff`](patch_5234.diff), [`scripts/`](scripts/), and [`SHA256SUMS`](SHA256SUMS).
