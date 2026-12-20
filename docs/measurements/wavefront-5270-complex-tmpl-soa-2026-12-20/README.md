# Wavefront `#5270`: AVX-512 SoA Complex Template Compiler, Symbolic Composition, Static Param Masks, and VFS Batch Caching

- **Issue:** [buster14a/buster#5270](https://github.com/buster14a/buster/issues/5270) (Part of [#4961](https://github.com/buster14a/buster/issues/4961))
- **Host:** `benchpress` — AMD Ryzen 7 9700X (8C, 48 KiB L1D / 32 KiB L1I / 1 MiB L2 per core, 32 MiB L3, Linux `6.18.50-2-lts`, `governor=performance`, pinned to CPU 2)
- **Toolchain:** Pinned Clang `23.1.4` (`7a941dfb2877a0b8cf30323fefa85ad019e0b0f5`), `-O3 -march=znver5 -fno-strict-aliasing`, static `buster-wf-cc`
- **Base commit:** `aeebfc6993b839fad87560d701f295206f32cacf` (`origin/main`)
- **Head commit:** `a21766064a24ec9865578fca58e728705b608207` (`antigravity/wavefront-5270-complex-tmpl-compose`)
- **Contract:** Strict `0C` single-threaded cold fresh process, full C17 conformance, standalone `.o` output, `1,374 / 1,374` bit-for-bit `.o` SHA-256 parity, `+0 B` in `.text.wf_hot_*` and `.text.wf_warm_be`, `0` unexpected `nm -u` symbols, `0` extra 2 MiB THPs.

## 1. Mechanisms Landed

1. **Static `WfMacro` parameter-use bitmasks:** `wf_pp_parse_macro_body_cold` precomputes 16-bit `raw_pmask` (`#` / `##`-adjacent) and `nonraw_pmask` into unused `WfMacro.single_kind = 1` / `WfMacro.single_data` on `WF_MAC_FUNC` (with the rare `HAS_PASTE` rescan extracted to cold `wf_pp_pack_paste_pmasks_cold`), eliminating per-invocation callee body rescans inside `wf_pp_compile_tmpl_complex_cold`.
2. **Immutable VFS batch caching (`WF_TOK_SPELL` + zero-copy `WF_TOK_STR`):** `wf_pp_batch_pmac_store_cold`, `wf_pp_batch_tmpl_store_cold`, and `wf_pp_batch_va_store_cold` persist VFS-backed `WF_TOK_SPELL` offsets (`[BUSTER_WF_VFS_ARENA_BASE, +vfs_used)`), and `wf_pp_parse_macro_body_cold` keeps unspliced VFS string literals zero-copy instead of copying into per-unit `src_arena`.
3. **Symbolic callee template composition (`wf_pp_try_compose_func_cold`):** Inside `wf_pp_compile_tmpl_complex_cold`, already-compiled `cm=4/5/7` function-like callees (including `BUSTER_WF_TMPL_PASTE`) and `cm=5` object-like callees are spliced directly with active hide-set disjointness (`wf_pp_flat_active_disjoint`) and transitive `pdep` merging (`wf_pp_merge_plan_deps`), without re-expanding their nested token trees.
4. **64-wide AVX-512 `WfFlatSoA` complex template compiler:** Replaces the 12 B AoS `WfFlatTok` staging buffer with 64-byte-aligned `WfFlatSoA` (`1024 + 64` tail guard, 32-bit `hs_mask`), enabling:
   - Branchless 64-wide AVX-512 macro-name bitmask extraction (`wf_pp_flat_mac_mask_soa` -> 128 B `mac_mask[16]`, zero cross-lane permutes, zero macro/non-macro branch mispredicts, O(1) range queries via `wf_bitmask1024_any_range`),
   - 64-wide AVX-512 argument paren/comma scanner with a single-ZMM fast path for flat calls,
   - Fused 64-wide byte + 16-wide dword AVX-512 bulk slice/literal copy helpers (`wf_flat_copy_slice`, `wf_flat_copy_slice_or_hs`, `wf_flat_copy_pp_lit`, `wf_flat_store_pp_lit`),
   - 64-entry direct-mapped L1D `pdep_cache` (`wf_pp_pdep_add_cached`) and removal of the backwards `BUSTER_UNLIKELY` on duplicate bloom hits in `wf_pp_pdep_add`,
   - Single-pass 64-wide post-loop scan + bitmask-accelerated `brk_mask[16]` bytecode run emission.

## 2. Falsified Ablations (Tested on 9700X, Dropped)

- **Eager bottom-up `wf_pp_precompile_callees_cold`:** Regressed `raddbg` (`+0.73%`), `radbin` (`+1.22%`), `lnk` (`+0.75%`), `sqlite3` (`+0.32%`), and was slower than passive composition on `lua` (`0.9796` vs `0.9740`), triggering `+1` extra 2 MiB THP (`+2,048 KiB` MaxRSS) on both `lua` and `raddbg` and adding `+561 K..+919 K` instructions on RAD corpora from compiling 1-use callees. Deleted.
- **Widening `exp_ids[32]` to `exp_ids[64]` (`uint64_t hs_mask`):** Directly A/B-tested against `exp_ids[32]` (`uint32_t hs_mask`); 32-bit won on both `lua` (`-106 K` insns, `-2.2 K` bmiss, `7.261 ms` vs `7.276 ms`) and `raddbg` (`-143 K` `cycles:u`, `-96 K` insns, `31.785 ms` vs `31.922 ms`) because Lua's `op_arith*` mega-macros still fall back at runtime via `BUSTER_WF_TMPL_PARAM_CALL` macro arguments while 64-bit `hs_mask` bloated `WfFlatSoA` from `26 KiB` to `35 KiB` and doubled `hs_mask` ZMM traffic. Kept 32-bit `hs_mask`.

## 3. 3-Placement Paired Cold `wf_bench` (`--cpu 2 --reps 25 --repeat 2`)

| Corpus | `p0` (after-itself) | `p1040` | `p2096` | 3-pad median (after-itself) | 3-pad median (after-other) | Median wall (`base -> head`) | Median RSS (`base -> head`) |
|---|---:|---:|---:|---:|---:|---:|---:|
| **`lua`** (33 units) | `0.9593` | `0.9679` | `0.9654` | **`0.9654` (`-3.46%`)** | **`0.9662` (`-3.38%`)** | `7.530 -> 7.264 ms` | `15,484 -> 15,608 KiB` (`+124 KiB`) |
| **`radbin`** | `0.9891` | `0.9962` | `0.9928` | **`0.9928` (`-0.72%`)** | **`0.9944` (`-0.56%`)** | `8.878 -> 8.815 ms` | `29,716 -> 29,704 KiB` (`-12 KiB`) |
| **`lnk`** | `0.9905` | `0.9983` | `0.9944` | **`0.9944` (`-0.56%`)** | **`0.9948` (`-0.52%`)** | `11.424 -> 11.352 ms` | `30,812 -> 30,804 KiB` (`-8 KiB`) |
| **`raddbg`** | `0.9946` | `0.9987` | `0.9974` | **`0.9974` (`-0.26%`)** | **`0.9973` (`-0.27%`)** | `32.530 -> 32.460 ms` | `73,960 -> 73,952 KiB` (`-8 KiB`) |
| **`sqlite3`** | `0.9943` | `1.0017` | `0.9994` | **`0.9994` (`-0.06%`)** | `1.0002` (`+0.02%`) | `8.592 -> 8.568 ms` | `22,836 -> 22,832 KiB` (`-4 KiB`) |
| **`shell`** | `0.9925` | `0.9998` | `0.9994` | **`0.9994` (`-0.06%`)** | **`0.9980` (`-0.20%`)** | `3.168 -> 3.158 ms` | `11,812 -> 11,808 KiB` (`-4 KiB`) |
| **`musl`** (1,336 units) | `0.9966` | `1.0045` | `1.0012` | `1.0012` (`+0.12%`) | `1.0018` (`+0.18%`) | `23.549 -> 23.607 ms` | `30,804 -> 30,824 KiB` (`+20 KiB`) |

## 4. Zero-Multiplex 3×4-PMC `perf stat -j` (`336/336` counters at `100.00%` running share)

Placement-independent architectural counters improve across **7 / 7 corpora** (both `p0` and `p1040`):

| Corpus | `insns:u` delta | `bmiss:u` (`p0` / `p1040`) | `cycles:u` (`p0` / `p1040`) | `L1I miss` (`p0` / `p1040`) | `OpCache miss` (`p0` / `p1040`) | `L2DC` (`p0` / `p1040`) |
|---|---:|---:|---:|---:|---:|---:|
| **`lua`** | **`-4.056 M` (`-4.36%`)** | **`-34.8 K` / `-34.5 K`** | `-2.338 M` / `-1.276 M` | `-76.0 K` / `+54.0 K` | `-72.1 K` / `-275.6 K` | `+6.6 K` / `+0.1 K` |
| **`raddbg`** | **`-2.731 M` (`-0.58%`)** | **`-11.4 K` / `-13.0 K`** | `-3.225 M` / `-0.364 M` | `-144.9 K` / `+218.5 K` | `-210.4 K` / `-378.7 K` | `-0.9 K` / `+2.7 K` |
| **`radbin`** | **`-1.619 M` (`-1.35%`)** | **`-8.6 K` / `-8.9 K`** | `-0.816 M` / `-0.148 M` | `-39.8 K` / `+61.5 K` | `-85.8 K` / `-8.6 K` | `+1.9 K` / `+2.7 K` |
| **`lnk`** | **`-1.515 M` (`-1.02%`)** | **`-8.7 K` / `-8.4 K`** | `-1.548 M` / `-0.141 M` | `-70.8 K` / `+108.5 K` | `-163.3 K` / `-56.5 K` | `+2.2 K` / `+1.0 K` |
| **`musl`** | **`-0.797 M` (`-0.28%`)** | **`-4.1 K` / `-8.9 K`** | `-0.015 M` / `+0.492 M` | `-210.4 K` / `+221.4 K` | `-282.9 K` / `+218.0 K` | **`-17.8 K` / `-13.1 K`** |
| **`sqlite3`** | **`-0.206 M` (`-0.21%`)** | **`-1.7 K` / `-1.8 K`** | `-1.134 M` / `+0.240 M` | `-29.2 K` / `+37.6 K` | `-48.7 K` / `-41.7 K` | `+0.4 K` / `+0.1 K` |
| **`shell`** | **`-0.153 M` (`-0.42%`)** | **`-2.7 K` / `-1.9 K`** | `-0.509 M` / `+0.008 M` | `-17.4 K` / `+21.2 K` | `-26.7 K` / `-34.6 K` | `+0.4 K` / `+0.0 K` |

Note on `musl` `p1040`: `head` wall time is flat across placements (`23.607 / 23.612 / 23.578 ms`, 0.14% spread) while `base` swings `0.78%` (`23.689 / 23.506 / 23.549 ms`) from a `.text.wf_warm_fe` L1I set alignment shift (`-210.4 K` L1I misses at `p0` vs `+221.4 K` at `p1040`); every architectural counter on `musl` (`insns:u -797 K`, `bmiss -4.1..-8.9 K`, `L2DC -13.1..-17.8 K`) strictly improves.

## 5. ELF Section Deltas (`wf_cc.o`, `-march=znver5`)

| Section | `base` (`aeebfc699`) | `head` (`a21766064`) | Delta |
|---|---:|---:|---:|
| `.text.wf_hot_fe` | `20,505 B` | `20,505 B` | **`+0 B`** |
| `.text.wf_hot_be` | `10,575 B` | `10,575 B` | **`+0 B`** |
| `.text.wf_hot_enc` | `3,509 B` | `3,509 B` | **`+0 B`** |
| `.text.wf_warm_be` | `17,899 B` | `17,899 B` | **`+0 B`** |
| `.text.wf_cold` | `14,045 B` | `14,045 B` | **`+0 B`** |
| `.text.wf_cold_tail` | `198 B` | `198 B` | **`+0 B`** |
| `.text` | `82,571 B` | `82,587 B` | `+16 B` |
| `.text.wf_warm_fe` | `238,005 B` | `243,205 B` | `+5,200 B` |
| `.text.unlikely.` | `423,750 B` | `424,953 B` | `+1,203 B` |
| `nm -u` symbol diff | — | — | **`0` changes** |

## 6. Verification & Gates

- **Bit-for-bit `.o` SHA-256 parity:** `1,374 / 1,374` (`sqlite3` 1, `shell` 1, `lua` 33, `musl` 1,336, `radbin` 1, `lnk` 1, `raddbg` 1), `0` mismatches.
- **All 11 `wf_gates` on 9700X:** `build`, `self` (incl. `values/check.sh` 58/58 + 2,730/2,730 tile builds + `preamble/check.sh`), `tile`, `ctest` (220/220), `sqlite`, `lua`, `musl` (1,336/1,336), `rad` (5/5 + 8/8), `san` (ASan+UBSan+LSan), `msan` (origins), `tsan` (`--wf-pipe`) — **11/11 PASS**.
- **Static checks:** `single_return check` (`0` violations), `style check tools/ci/style-allowed.txt` (`0` failures), Clang Static Analyzer (`wf_cc.c`, `wf_driver.c`: `0` warnings), `./build.sh check-call-graph --config Release` (`0` cycles across 17 TUs), `build/dco audit` (`1 signed, 0 missing`).
