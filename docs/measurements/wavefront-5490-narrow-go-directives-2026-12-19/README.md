# Wavefront `#5490` — NARROW GO Directive Optimizations (M4 + M3 + M2/M1) Verification Receipts

- **Issue:** [buster14a/buster#5490](https://github.com/buster14a/buster/issues/5490) (Part of [#4961](https://github.com/buster14a/buster/issues/4961))
- **Census reference:** [wavefront-5490-lex-directives-census-2026-12-18](../wavefront-5490-lex-directives-census-2026-12-18/README.md) (`4dcda4bff`)
- **Base commit (`origin/main`):** `655bec20faee4be007a53392978b5001e81fad16`
- **Host:** `benchpress` — AMD Ryzen 7 9700X, CPU 2 pinned (`cpu10` offline), `performance` governor, `exclusive.sh` per-command lock, `THROTTLE=0` (`perf_throttle_events=0`), pinned CI Clang `23.1.4` (`7a941dfb2877a0b8cf30323fefa85ad019e0b0f5`), `perf 7.2.9-1`
- **Scope:** Strictly `0C` single-threaded, 100% C17 conformant, bit-identical `1,374/1,374` `.o` parity across all 7 corpora, `+0 B` in `.text.wf_hot_fe` and `.text.wf_hot_be`, `0` `vpgather*` in `wf_cond_hdr_try_cold` (down from `3`), `0` unexpected glibc symbols vs `tools/wavefront/wf_cc_glibc.allow`, all 9 `wf_gates` + `tests/wavefront/driver/check.sh` green.

## Mechanisms Implemented

1. **M4a (`WfHdrIncPoint` cached resolution + 64B AVX-512 `#include` filename scan):**
   - Cached `(cached_vidx_plus1, cached_nhash, cached_is_angled, parent_path_off, vfs_inc_hash)` on `WfHdrIncPoint` (`c_wavefront_base.h`, `c_wavefront_pp.c`) so `#include` replays from `wf_hdr_cont_advance_cold` skip re-scanning, re-copying, `strlen`, hashing, and VFS HT probing while guarding include-dir hash and quoted-relative parent path exactness.
   - Replaced scalar byte-by-byte filename copy loop + `strlen` in `wf_pp_handle_include_impl_cold` with zero-copy 64B AVX-512 scan + register `wf_t1l_hash_zmm`; extracted rare `>= 64 B` name scan and computed `#include MACRO` paths into `BUSTER_WF_PRESERVE_COLD_OZ` helpers.
2. **M4b (`wf_cond_hdr_try_cold` `vpgatherqq` elimination + branchless guard probe):**
   - Packed compact 8-byte `WfCondGuard` (`pos_word`, `neg_word`, `pos_shift`, `neg_shift`, `item_slot`; `nid == 0` maps to `(0, 0)` where `is_defined_bits[0] & 1 == 0` invariantly) into `WfCondHeader` (shrinking `WfHdrReplayPool` well under 1 THP).
   - Added `#pragma clang loop vectorize(disable)` over scalar BMI2 `shrx`+`andn` branchless guard probe; verified `base_vpgather=3` -> `head_vpgather=0` via `objdump -d` ([objdump_cond_hdr_try_cold.txt](objdump_cond_hdr_try_cold.txt)).
3. **M3a + M3b (`#define` dead `tail_ws` deletion + trivial fast-path + fused 8-wide streak fixing `#5271` bypass):**
   - Deleted the 100%-dead `wf_pp_tail_is_ws_or_comment` call in `wf_pp_define_full_cold` (`c_wavefront_pp.c`).
   - Fast-pathed 1-token ident aliases (`!= "__LINE__"`) and 1-token `U`/wide non-`HAS_INT` numeric literals into `WF_MAC_LAZY` via shared SIMD `wf_def_commit_macro` + 5-arg register-only `wf_register_define_prehashed`.
   - Fixed `#5271`'s `(!eng->batch_ident_persist || eng->hdr_rec_active)` bypass and replaced `wf_prefetch_define_burst_leaf` with compact 2-phase 8-wide SoA `wf_define_streak_batch` (`160 B` staging, single AES/T1S hash + T0 prefetch overlap including `<= 64 B` complex defines via `BUSTER_WF_DEF_KIND_FULL`, zero double-parsing, preserving `batch_ident_persist`, `hdr_rec_active`, and `__LINE__` invariants).
4. **M2 + M1 (SIMD `/* ... */` + single-pass `> 64 B` `#define` tail + lean `#`-ws & continuation):**
   - Vectorized `/* ... */` scanning in `wf_pp_tail_is_ws_or_comment` and added single-pass `wf_warp_directive_line_tail` so `> 64 B` `#define` comment tails are scanned once.
   - Replaced scalar `#`-ws loop in `wf_handle_directive` with a single `src[hp] <= ' '` guard + out-of-line 16B SSE2 `vpmovmskb` (`wf_skip_htab_simd16`), extracted `wf_tail_mask_slash_slow`, and simplified the continuation ladder (`#`, `\n#`, unified 64B ZMM ws-skip).

## 3-Placement `#5266` Paired Cold `wf_bench` (`WF_PAD_BYTES={0,1040,2096}`, `--reps 21 --repeat 2`)

| Corpus | `p0` ratio (B -> H ms) | `p1040` ratio (B -> H ms) | `p2096` ratio (B -> H ms) | **3p Median Delta** |
|---|---:|---:|---:|---:|
| **`musl1336`** | `0.9740` (`24.804 -> 24.157`) | `0.9789` (`24.835 -> 24.312`) | `0.9805` (`24.739 -> 24.258`) | **`-0.523 ms` (`-2.11%`)** |
| **`raddbg`** | `0.9931` (`33.544 -> 33.314`) | `0.9954` (`33.583 -> 33.429`) | `0.9933` (`33.554 -> 33.330`) | **`-0.224 ms` (`-0.67%`)** |
| **`lua33`** | `0.9827` (`7.715 -> 7.582`) | `0.9921` (`7.705 -> 7.644`) | `0.9883` (`7.721 -> 7.630`) | **`-0.091 ms` (`-1.17%`)** |
| **`sqlite3`** | `0.9953` (`8.407 -> 8.367`) | `0.9991` (`8.389 -> 8.382`) | `0.9998` (`8.396 -> 8.395`) | **`-0.007 ms` (`-0.09%`)** |
| **`shell`** | `0.9928` (`3.196 -> 3.173`) | `0.9992` (`3.182 -> 3.180`) | `1.0000` (`3.186 -> 3.186`) | **`-0.002 ms` (`-0.08%`)** |
| **`radbin`** | `0.9926` (`9.058 -> 8.991`) | `1.0032` (`9.037 -> 9.066`) | `0.9990` (`9.042 -> 9.033`) | **`-0.009 ms` (`-0.10%`)** |
| **`lnk`** | `0.9939` (`11.569 -> 11.498`) | `0.9998` (`11.566 -> 11.564`) | `1.0011` (`11.541 -> 11.554`) | **`-0.002 ms` (`-0.02%`)** |

## Cold 4-PMC `perf stat` (`<= 4` HW PMCs/pass, `100.00%` running share, `p0`)

| Corpus | `cycles:u` Base -> Head (`dM`) | `cycles:k` `dM` | Total `dM` | `insns:u` `dM` | `bmiss:u` `dK` | `L1D` `dK` | `L1I` `dK` | `min%` |
|---|---:|---:|---:|---:|---:|---:|---:|---:|
| **`musl1336`** | `112.34 -> 108.88` (**`-3.46`**) | `-0.37` | **`-3.83`** | **`-3.01`** | **`-23.5`** | **`-89.2`** | **`-227.2`** | `100.00` |
| **`raddbg`** | `156.77 -> 154.97` (**`-1.80`**) | `+0.16` | **`-1.64`** | **`-2.09`** | **`-14.9`** | `+4.4` | **`-227.0`** | `100.00` |
| **`lua33`** | `39.02 -> 38.35` (**`-0.67`**) | `-0.22` | **`-0.89`** | **`-1.62`** | **`-3.0`** | **`-11.7`** | **`-14.8`** | `100.00` |
| **`sqlite3`** | `43.16 -> 42.92` (`-0.24`) | `-0.06` | `-0.30` | `-0.33` | `-0.7` | `-0.6` | `-44.0` | `100.00` |
| **`shell`** | `15.32 -> 15.15` (`-0.16`) | `-0.13` | `-0.29` | `-0.16` | `-0.1` | `+0.3` | `-24.7` | `100.00` |
| **`radbin`** | `41.47 -> 41.42` (`-0.04`) | `+0.04` | `-0.01` | `-0.39` | `-2.0` | `-0.9` | `-47.9` | `100.00` |
| **`lnk`** | `54.57 -> 54.56` (`-0.01`) | `-0.00` | `-0.01` | `-0.40` | `-2.3` | `-0.5` | `-91.4` | `100.00` |

## Section & Correctness Verification

- **Section budgets ([sections.txt](sections.txt)):**
  - `.text.wf_hot_fe`: `0x49da -> 0x49da` (**`+0 B`**)
  - `.text.wf_hot_be`: `0x28d7 -> 0x28d7` (**`+0 B`**)
  - `.text.wf_warm_be`: `0x6c23 -> 0x6c23` (**`+0 B`**)
  - `.text.wf_cold`: `0x3503 -> 0x3503` (**`+0 B`**)
  - `.text.wf_warm_fe`: `0x383b3 -> 0x39433` (`+4,224 B`)
- **`vpgather*` elimination ([objdump_cond_hdr_try_cold.txt](objdump_cond_hdr_try_cold.txt)):** `base_vpgather=3` -> `head_vpgather=0`
- **Object parity ([parity_1374.tsv](parity_1374.tsv)):** `1,374/1,374 EXACT` SHA-256 parity across all 7 corpora (`0.00%` runtime delta)
- **Glibc symbol allowlist ([nm_u_unexpected.txt](nm_u_unexpected.txt)):** `0` unexpected symbols
- **Full gates ([wf_gates.log](wf_gates.log)):** All 9 `wf_gates` (`build`, `self`, `tile`, `ctest`, `sqlite`, `lua`, `musl`, `rad`, `san`) + `tests/wavefront/driver/check.sh` (`0` failures, `-MD`/`-MMD` depfiles byte-identical vs Clang 23.1.4) PASS.

## Receipt Index

- [provenance.txt](provenance.txt) — host, kernel, CPU, governor, Clang 23.1.4, base commit, `perf_throttle_events=0`
- [sections.txt](sections.txt) — `readelf -SW` base vs head section sizes
- [objdump_cond_hdr_try_cold.txt](objdump_cond_hdr_try_cold.txt) — `objdump -d` proof of `0` `vpgather*` instructions
- [nm_u_head.txt](nm_u_head.txt) & [nm_u_unexpected.txt](nm_u_unexpected.txt) — undefined symbol allowlist verification
- [parity_1374.tsv](parity_1374.tsv) — `1,374/1,374` `.o` SHA-256 parity across all 7 corpora
- [wf_gates.log](wf_gates.log) — full 9-gate `wf_gates` + `tests/wavefront/driver/check.sh` transcript
- [summary_bench_pair.tsv](summary_bench_pair.tsv) & `bench_pair/` — raw 3-placement `#5266` paired `wf_bench` logs, raw TSVs, and pre/post load telemetry
- [perf_stat/summary.txt](perf_stat/summary.txt) & `perf_stat/` — raw 4-PMC JSON outputs across all 7 corpora (`100.00%` running share)
- [SHA256SUMS](SHA256SUMS) — SHA-256 manifest of all files in this directory
