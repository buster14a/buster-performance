# Wavefront [0C] #5371 — Unity `T1M` (`shift=15`, `grow=75%`) & Inline Tiny `memmove` Elimination (9700X Receipts)

- **Issue:** `buster14a/buster#5371` (Part of `#4961`)
- **Base commit (`buster14a/buster` `main`):** `e4a9cac6d` (post-`#5514` rolling T1M and post-`#5515` `#5486` warm BE diet)
- **Date (UTC):** `2026-12-19`
- **Host:** `benchpress` — AMD Ryzen 7 9700X (Zen 5), Linux `6.18.50-2-lts x86_64`, pinned CPU 2, SMT sibling `cpu10` offline (`cpu10_online=0`), `performance` governor, exclusive lock (`~/buster-fast-bench/exclusive.sh`)
- **Compiler:** Pinned CI Clang `23.1.4` (`7a941dfb2877a0b8cf30323fefa85ad019e0b0f5`), `-march=znver5` Release
- **Contract:** Strict `0C` — single-threaded, cold fresh process, full C17 conformance, `1,374 / 1,374` exact SHA-256 `.o` parity across all 7 corpora, `+0 B` in `.text.wf_hot_{fe,be,enc}` and `.text.wf_warm_be`, `hot_be + warm_be = 28,354 B <= 28,672 B`.

---

## 1. Bottom-Up Zen 5 Summary (Combined `head` vs `origin/main`)

| Metric | `base` (`e4a9cac6d`) | `head` (`#5371`) | Delta |
| --- | ---: | ---: | ---: |
| `.text.wf_hot_fe` (offset `0xcadc0`) | `20,829 B` | `20,829 B` | **`+0 B`** |
| `.text.wf_hot_be` (offset `0xc7000`) | `10,458 B` | `10,458 B` | **`+0 B`** |
| `.text.wf_hot_enc` (offset `0xca000`) | `3,509 B` | `3,509 B` | **`+0 B`** |
| `.text.wf_warm_be` (`hot_be+warm_be = 28,354 <= 28,672 B`) | `17,896 B` | `17,896 B` | **`+0 B`** |
| `.text.wf_cold` | `13,621 B` | `13,621 B` | **`+0 B`** |
| `.text.wf_warm_fe` | `236,517 B` | `236,917 B` | `+400 B` |
| `.text` | `89,275 B` | `88,795 B` | `-480 B` |
| Net executable text in `wf_cc.o` | `392,303 B` | `392,223 B` | **`-80 B`** |
| Static `buster-wf-cc-p0` binary | `2,073,336 B` | `2,073,376 B` | `+40 B` |
| `nm -u wf_cc.o` vs `wf_cc_glibc.allow` | `15` allowed, `0` unexpected | `15` allowed, `0` unexpected | clean |
| `1,374`-unit SHA-256 `.o` parity (`15,864,256 B`) | — | `1,374 / 1,374` exact | PASS |
| `wf_gates` (`9/9`) + ASan/UBSan/LSan `>50K` unity T1M grow | — | `9/9 PASS` + bit-identical | PASS |

### Root Cause on Zen 5
1. **Part 1 (`T1M` unity `shift=16 -> 15`, `grow_pct=70 -> 75`):** Post-`#5514` rolling T1M interning still allocated a `4 MiB` (`131,072`-slot) unity `T1M` table, forcing `hot_slab` to `6 MiB` (`3` THPs). Shrinking unity `T1M` to `2 MiB` (`65,536` slots) cuts `hot_slab` to `4 MiB` (`-1 THP = -2,048 KiB` `AnonHugePages` on every unity TU), saving `0.7–2.4 M` kernel page-fault/zeroing cycles and improving L2/L3 locality. Setting `BUSTER_WF_T1_GROW_PCT = 75u` (`49,152` slots vs `43,867` used on `raddbg_main.c`, `89.2%` of grow limit = `5,285` headroom slots, `0` grows across all 7 corpora) avoids probe regression while keeping comfortable growth headroom (`wf_t1_grow_cold` verified on a synthetic `52,500`-ident unity test under ASan+UBSan+LSan+`BUSTER_WF_CHECK_LABELS=1`).
2. **Part 2 (Inline tiny `memmove` calls, `0 B` hot code):** `tools/wavefront/wf_cc_start.c` implements `memmove`/`memcpy` for `<= 64 B` via `_mm512_mask_storeu_epi8`. On Zen 5, partially-masked vector stores cannot store-forward to subsequent scalar/vector loads, causing STLF stalls on top of out-of-line call overhead in flat-struct initializers (`c_wavefront_lower.c`) and tiny preprocessor copies (`c_wavefront_pp.c`). Replacing those sites with unmasked fixed-width stores (`wf_store_u64_le8`, `wf_copy_small_16`, `wf_copy_small_9_128`, register `row_word`, paired scalar loop in `wf_pp_exec_tmpl_slow_cold`, `n <= 4` token-run inline copy in `wf_pp_expand_stream_run`) removes `1.50 M` instructions on `raddbg` (`0.22 M` on `radbin`, `0.15 M` on `lnk`) and cuts flat `memmove` cycles by `34%–41%` across all three unity corpora.

---

## 2. Combined 3-Placement Paired Cold `wf_bench --pair --repeat 2` (`WF_PAD_BYTES={0,1040,2096}`)

All ratios are `head / base` from `combined/bench_pair/*.txt` (`summary_bench_pair.tsv`):

| Corpus | `base p0` (ms) | `head p0` (ms) | `p0` self | `p1040` self | `p2096` self | 3-place mean (self) | `p0/p1040/p2096` other |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | --- |
| `raddbg` (unity) | `32.905` | `32.629` | `0.9916` | `0.9891` | `0.9907` | **`-0.95%` (3/3)** | `0.9997 / 1.0009 / 1.0027` |
| `radbin` (unity) | `8.728` | `8.636` | `0.9895` | `0.9877` | `0.9897` | **`-1.10%` (3/3)** | `1.0064 / 1.0064 / 1.0077` |
| `lnk` (unity) | `11.229` | `11.145` | `0.9925` | `0.9916` | `0.9930` | **`-0.76%` (3/3)** | `1.0060 / 1.0061 / 1.0061` |
| `lua` (`33` units) | `7.709` | `7.709` | `0.9999` | `0.9977` | `0.9934` | **`-0.30%` (3/3)** | `1.0011 / 0.9974 / 0.9942` |
| `sqlite3` | `8.562` | `8.578` | `1.0019` | `0.9994` | `1.0015` | `+0.09%` | `1.0006 / 0.9991 / 1.0019` |
| `shell` | `3.163` | `3.173` | `1.0031` | `1.0016` | `1.0020` | `+0.22%` | `1.0017 / 0.9989 / 1.0020` |
| `musl` (`1,336` units) | `23.881` | `24.050` | `1.0071` | `0.9982` | `0.9994` | `+0.16%` | `1.0077 / 1.0002 / 0.9994` |

*Note on `after other` for unity corpora:* In 2-arm interleaved runs where `base` allocates `12` THPs and `head` allocates `11` THPs (`radbin`/`lnk`), switching arms incurs asymmetric cross-binary/THP carryover (confirmed in Part 1's 3-arm run where `p1_g75` after `p1_g70` — same THP count — showed `0.9868/0.9883/0.9951` `after other`). `after itself` measures steady-state cold-process cost per `#5266`, matching the standalone `perf stat` cycle reductions below.

---

## 3. Combined 4-PMC `perf stat -j` (`p0`, `min_running = 100.00%` on all 7 corpora)

Two passes of `<= 4` hardware PMCs (`pass1`: `cycles:u, cycles:k, instructions:u, branch-misses:u`; `pass2`: `L1-dcache-loads:u, L1-dcache-load-misses:u, L1-icache-load-misses:u`), `combined/perf_stat/*.json`:

| Corpus | `cycles:u` B → H (Δ M) | `cycles:k` B → H (Δ M) | **Δ Total (M)** | `insns:u` B → H (Δ M) | `bmiss:u` Δ (K) | `L1D ms` Δ (K) | `L1I ms` Δ (K) | `min_running` |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| `raddbg` | `154.187 → 153.372` (`-0.815`) | `24.114 → 22.429` (`-1.686`) | **`-2.500`** | `485.581 → 485.414` (`-0.168`) | `+37.5` | `+127.1` | `+222.9` | `100.00%` |
| `radbin` | `39.831 → 39.778` (`-0.052`) | `8.260 → 7.523` (`-0.737`) | **`-0.789`** | `114.351 → 114.227` (`-0.124`) | `+4.2` | `-5.1` | `+81.9` | `100.00%` |
| `lnk` | `52.903 → 52.853` (`-0.049`) | `8.672 → 7.842` (`-0.830`) | **`-0.879`** | `142.970 → 142.953` (`-0.018`) | `+3.1` | `-4.1` | `+124.7` | `100.00%` |
| `sqlite3` | `44.184 → 43.970` (`-0.214`) | `3.390 → 3.109` (`-0.281`) | **`-0.495`** | `100.293 → 100.282` (`-0.011`) | `-0.4` | `+0.8` | `+47.3` | `100.00%` |
| `shell` | `15.283 → 15.315` (`+0.032`) | `2.020 → 1.896` (`-0.124`) | **`-0.092`** | `35.901 → 35.894` (`-0.007`) | `-0.2` | `+0.4` | `+32.7` | `100.00%` |
| `lua` | `39.044 → 39.081` (`+0.038`) | `3.809 → 3.683` (`-0.126`) | **`-0.089`** | `94.019 → 94.010` (`-0.008`) | `-2.2` | `-0.8` | `+96.1` | `100.00%` |
| `musl` | `107.556 → 107.976` (`+0.421`) | `26.151 → 24.951` (`-1.201`) | **`-0.780`** | `293.243 → 293.231` (`-0.012`) | `+2.5` | `-6.1` | `+287.0` | `100.00%` |

Every corpus shows **negative total cycles** AND **negative retired instructions**. In `raddbg` warm `--perf-stages` (`combined/stages/raddbg_{base,head}.txt`, `min_running = 100.00%`): `uninstrumented_ref` drops `28.141 → 27.905 ms/iter`, `151.897 M → 150.392 M` cycles (`-1.505 M`), `488.602 M → 486.485 M` insns (`-2.117 M`), `FILE_SCOPE` `-0.442 M` cyc / `-1.573 M` insns, `PP` `-0.143 M` cyc / `-0.542 M` insns, `INTERN` `-0.041 M` cyc / `+0.000 M` insns.

---

## 4. Independent Part 1 & Part 2 Ablation Gates

### Part 1 Alone (`part1/` — `base` `16u/70u` vs `p1_g70` `15u/70u` vs `p1_g75` `15u/75u`)
- **`smaps_rollup` (`AnonHugePages`) & `T1M` headroom (`combined/smaps/`):**
  - `raddbg`: `38,912 → 36,864 KiB` (`-2,048 KiB`), `t1_used = 43,867`, `t1_grow_limit = 49,152` (`89.2%`, `t1_heap = 0`)
  - `radbin`: `24,576 → 22,528 KiB` (`-2,048 KiB`), `t1_used = 19,238`, `t1_heap = 0`
  - `lnk`: `24,576 → 22,528 KiB` (`-2,048 KiB`), `t1_used = 20,836`, `t1_heap = 0`
  - Non-unity (`sqlite3`, `shell`, `lua`, `musl`): unchanged `hot_slab = 4,194,304 B`, `t1_shift = 14`, `0` grows.
- **3-placement `wf_bench --pair --repeat 2` (after-itself mean):**
  - `raddbg`: `p1_g70` `-0.69%` (`0.9919/0.9922/0.9952`), `p1_g75` **`-0.52%`** (`0.9933/0.9935/0.9976`, 3/3)
  - `radbin`: `p1_g70` `-1.38%` (`0.9836/0.9873/0.9878`), `p1_g75` **`-1.62%`** (`0.9808/0.9831/0.9876`, 3/3)
  - `lnk`: `p1_g70` `-1.08%` (`0.9867/0.9907/0.9903`), `p1_g75` **`-1.23%`** (`0.9835/0.9869/0.9928`, 3/3)
  - `sqlite3`/`shell`/`lua`/`musl` (`p1_g75`): `-0.05%`, `-0.27%`, `+0.01%`, `+0.20%`.
- **4-PMC `perf stat` (`p0`, `p1_g75` vs `base`, `min_running = 100.00%`):**
  - `raddbg`: `-0.335 M` user, `-2.360 M` kernel = **`-2.695 M` total** (`+1.326 M` insns from higher load factor, more than offset by L2/L3 + THP savings)
  - `radbin`: `+0.163 M` user, `-0.709 M` kernel = **`-0.546 M` total**
  - `lnk`: `-0.252 M` user, `-0.840 M` kernel = **`-1.092 M` total**

### Part 2 Alone (`part2/` — `p2a2` flat-struct, `p2b2` compact PP, `p2ab2` combined vs `base`)
- **4-PMC `perf stat` (`p0`, `min_running = 100.00%`):**
  - `p2a2` (flat-struct): `raddbg` `-1.360 M` `cycles:u`, **`-1.142 M` insns** (`-612 B` in `wf_init_flat_struct_array_avx512`); `0.000 M` insn delta on non-RAD.
  - `p2b2` (compact PP): `raddbg` `-0.660 M` `cycles:u` / `-0.355 M` insns; `radbin` `-0.076 M` `cycles:u` / `-0.223 M` insns (3-place wall `-0.17%`, 3/3); `lnk` `-0.435 M` `cycles:u` / `-0.145 M` insns (`-0.08%`); `lua` `-0.21%`, `musl` `-0.11%`, `sqlite3` `-0.03%`.
  - `p2ab2` (combined): `raddbg` `-1.120 M` `cycles:u`, **`-1.496 M` insns** (`-0.32%` 3-place wall); `radbin` `-0.212 M` `cycles:u`, `-0.223 M` insns; `lnk` `-0.429 M` `cycles:u`, `-0.145 M` insns; negative `cycles:u` on all 7 corpora.
  - *Placement note:* `p2a2` alone shrank `.text.wf_warm_fe` by `-550 B`, producing an isolated code-alignment spike at `WF_PAD_BYTES=1040` (`+1.1%–2.5%`, even on `sqlite3` which executes `0` instructions in the touched functions). Combining `p2a2 + p2b2` (`+400 B` net in `.text.wf_warm_fe`, `0 B` in hot sections) eliminated that `p1040` artifact completely (`sqlite3` `0.9994` at `p1040`).

---

## 5. Flat `perf record` (`cycles:u -c 200003`, `THROTTLE=0`) & `objdump` Libcall Audit

Flat user-cycle profiles (`combined/perf_record/*.txt`, all `THROTTLE=0`):

| Corpus | `base` `memmove` share (samples / est. cyc) | `head` `memmove` share (samples / est. cyc) | Reduction |
| --- | ---: | ---: | ---: |
| `raddbg` | `2.75%` (`215` / `43.0 M` cyc across 10 runs) | `1.71%` (`133` / `26.6 M` cyc) | **`-38%` (`-1.64 M` cyc/run)** |
| `radbin` | `2.19%` (`111` / `22.2 M` cyc across 25 runs) | `1.30%` (`66` / `13.2 M` cyc) | **`-41%` (`-0.36 M` cyc/run)** |
| `lnk` | `1.80%` (`97` / `19.4 M` cyc across 20 runs) | `1.18%` (`64` / `12.8 M` cyc) | **`-34%` (`-0.33 M` cyc/run)** |

`objdump -d -r` libcall relocation audit (`meta/objdump_memmove_audit.txt`):
- `wf_init_flat_struct_array_avx512`: `8,938 → 8,326 B` (`-612 B`), `memcpy` relocs `1 → 0`.
- `wf_init_flat_2d_struct_array_cold`: `2,243 → 2,305 B` (`+62 B`), `memcpy` relocs `2 → 0`, `memset` `2 → 1`.
- `wf_pp_exec_tmpl_slow_cold`: `3,410 → 3,365 B` (`-45 B`), `memcpy` relocs `2 → 0`.
- `wf_pp_spell_tok_cold`: `2,007 → 1,999 B` (`-8 B`), `strlen` `1 → 0`, `memcpy` `3 → 2` (only `>16 B` fallback remains).
- `wf_pp_stringify_soa_cold`: `921 → 1,302 B` (`+381 B`), `memcpy` `2 → 1` (only `>16 B` fallback remains).
- `wf_src_arena_copy_literal_cold` (`+79 B`), `wf_pp_lit_src_spell_cold` (`+85 B`): inline `<= 16 B` GPR fast path before `>16 B` `memcpy` fallback.
- `wf_pp_expand_stream_local` (`+467 B`, inlining `wf_pp_expand_stream_run`): `n <= 4` `WfPpTok` (`<= 64 B`) run copies inlined via `wf_copy_pp_toks_small`; `memmove` remains only for `n > 4`.

---

## 6. Contents

- `meta/` — host/toolchain provenance, `readelf -SW wf_cc.o` (`base` vs `head`), symbol sizes, `nm -u` allowlist check, binary SHA-256s, `1,374`-unit parity table, `wf_bench --self-test`, and `objdump -d -r` libcall audit.
- `part1/` — independent Part 1 (`base` vs `p1_g70` vs `p1_g75`) 3-placement paired runs and 4-PMC `perf stat` JSONs.
- `part2/` — independent Part 2 (`base` vs `p2a2` vs `p2b2` vs `p2ab2`) 3-placement paired runs, 4-PMC `perf stat` JSONs, and flat `perf record` reports.
- `combined/` — combined `base` vs `head` 3-placement paired runs, 4-PMC `perf stat` JSONs, `THROTTLE=0` flat `perf record` reports, `smaps_rollup` + T1M stats, `--perf-stages` dumps, and `wf_gates.log` (`9/9 PASS` + ASan/UBSan/LSan `>50K` unity grow).
- `combined.diff` — exact source patch tested.
- `SHA256SUMS` — checksums for every file in this record.
