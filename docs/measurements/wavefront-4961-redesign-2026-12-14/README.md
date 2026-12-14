# Wavefront Engine Redesign — Cross-Corpus 9700X Qualification (#4961)

- **Host:** `benchpress` (AMD Ryzen 7 9700X, Zen 5, CPU 2 pinned, SMT sibling offline, under `exclusive.sh`)
- **Compiler:** staged Clang 23.1.4 (`7a941dfb2877a0b8cf30323fefa85ad019e0b0f5`), `-O3 -march=znver5 -fno-strict-aliasing`
- **Base commit (`origin/wavefront-engine`):** `6414d206e5214fe8740f87c08a2b6ce488ea1b8b`
- **Head commit (`opencode/4961-wavefront-redesign`):** `d36b503ab76cd9a40c12074071eec59049b100e7`
- **Commits:**
  1. `2e26ed51f` — collapse `FUNC_BODY` L1I/op-cache footprint (delete 7.5 KB duplicated `wf_lower_expr_nested_run`, slim `wf_emit_binop_slow`, strip warm `preserve_most` 13-push/pop), 8B AoS `mops[8192]` ring + 4-label branch-free `wf_encode_flush`, branchless `wf_load_mop_lut`, pre-indexed structural masks (`rparen_p0_mask`/`comma_p0_mask`/`comma_p1_mask`), O(1) `fn_at_bloom`, dense-arena-only unity huge pages.
  2. `b50f339e4` — lazily pre-baked permanent `batch_id` header replay token data (`tok_data_batch`) eliminating per-token `WF_TOK_IDENT` remap scatter, plus dirty-tracked warm reset for `binds`, `ident_ty_extra`, `ident_asm_off`, `is_macro_bits`, and `is_defined_bits`.
  3. `92b734c46` — unity build T1M (`t1_shift = 16`, 131K slots) + aux tables inside 6 MB THP `hot_slab` + `id_lazy_mode` materialization for small-wrapper unity builds, branchless 64-bit bitfield RMW + `WfStructInfo.has_overlap` in `wf_init_global_step_cold`, register-cached `wf_pp_expand_stream_cold` body loop, and 128-byte `member_l1_dirty` bitmask clearing on reset.
  4. `d36b503ab` — inline 12/16/24/32-byte struct copy in `wf_emit_rep_movsb_cold` (4–8 mops vs 11 mops + `rep movsb`, preserving `RSP` raw SIB to keep `wf_encode_flush` on 16-wide AVX-512), 1-word comma scan + zero-copy last stack struct arg in `wf_emit_call_full_cold`, unified branchless 32/64-bit call arg load in `wf_emit_call_expr`, and unmasked tile-to-alt stores in `wf_pp_expand_tile_phase2_cold`.

## 3-Placement Paired Cold Results (`wf_bench --pair`, `p0` / `p1040` / `p2096`)

All 24 placement × benchmark cells (8 benchmarks across 5 real-world codebases × 3 code placements) are strictly faster than `base` (`6414d206e`):

| Corpus / Benchmark | `base` 3-place mean | `head` 3-place mean | `p0` ratio | `p1040` ratio | `p2096` ratio | 3-place mean delta |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| RAD `raddbg_main.c` (9 reps/p) | 53.712 ms | **46.444 ms** | `0.8623` | `0.8608` | `0.8651` | **-13.7% (-7.27 ms)** |
| RAD `radbin_main.c` (9 reps/p) | 16.698 ms | **14.743 ms** | `0.8734` | `0.8846` | `0.8898` | **-11.7% (-1.96 ms)** |
| RAD `lnk.c` (9 reps/p) | 18.216 ms | **16.855 ms** | `0.9299` | `0.9330` | `0.9280` | **-7.0% (-1.36 ms)** |
| musl 1,364u batch (7 reps/p) | 35.871 ms | **34.828 ms** | `0.9654` | `0.9704` | `0.9679` | **-3.2% (-1.04 ms)** |
| SQLite `sqlite3.c` (15 reps/p) | 10.303 ms (0.923 GB/s) | **10.029 ms (0.948 GB/s)** | `0.9697` | `0.9681` | `0.9704` | **-3.1% (+0.025 GB/s)** |
| Lua 33u batch (11 reps/p) | 10.927 ms | **10.681 ms** | `0.9681` | `0.9810` | `0.9832` | **-2.3% (-0.25 ms)** |
| buster tools 30u batch (11 reps/p) | 18.087 ms | **17.723 ms** | `0.9790` | `0.9795` | `0.9824` | **-2.0% (-0.36 ms)** |
| SQLite `shell.c` (15 reps/p) | 3.811 ms (0.910 GB/s) | **3.766 ms (0.921 GB/s)** | `0.9850` | `0.9852` | `0.9930` | **-1.2% (+0.011 GB/s)** |

## Warm Non-Multiplexed Hardware Counters (`--perf-stages`, 100.00% PMU running)

| Unit | `base` total | `head` total | `FUNC_BODY` (`base -> head`) | `ENCODE` (`base -> head`) | `PP` (`base -> head`) |
| --- | ---: | ---: | --- | --- | --- |
| `sqlite3.c` | 9.638 ms (51.40M cyc) | **9.270 ms (49.70M cyc, -3.3%)** | 26.78M -> **25.29M (-5.6%, -760K OC_MISS, -31K bmiss)** | 1.76M -> **1.59M (-10.0%)** | 6.74M -> 6.82M (-194K insns) |
| `raddbg_main.c` | 39.571 ms (213.55M cyc) | **38.762 ms (209.17M cyc, -2.1%)** | 78.31M -> **75.56M (-3.5%, -8.5M insns, -2.39M OC_MISS)** | 6.75M -> **5.97M (-11.5%, -2.3M insns)** | 45.85M -> **44.77M (-2.4%, -3.7M insns)** |
| Lua `lvm.c` | 1.650 ms (8.87M cyc) | **1.609 ms (8.66M cyc, -2.3%)** | 1.51M -> **1.47M (-3.0%)** | 0.067M -> **0.065M** | 4.57M -> **4.41M (-3.6%)** |
| buster `nightly.c` | 1.505 ms (7.98M cyc) | **1.493 ms (7.91M cyc, -0.8%)** | 3.97M -> **3.88M (-2.2%, -279K insns)** | 0.409M -> **0.395M (-3.4%)** | 0.560M -> 0.570M |

(Note: `--perf-stages` uses `wf_driver`, which runs warm in-process without `wf_cc`'s `BUSTER_WF_INIT_UNITY` huge-page/T1M sizing; cold `wf_bench` captures both the warm architectural wins and the unity cold-path wins.)

## Correctness, Sanitizers, and Generated-Code Guard

- **`wf_gates` 9/9 ALL PASS** (`wf_gates_1_8.log`, `wf_gates_2_8.log`, `wf_gates_9_san.log`):
  - `build`, `self` (`--test`, value fixtures, preamble pool fixtures), `tile` (`4k==24k==48k` bit-identical on SQLite + RAD), `ctest` (220/220), `sqlite` (sys0 + cli14 byte-equal vs clang -O0), `lua` (33u x 3 link orders x 5 scripts byte-equal), `musl` (1,336/1,336 + run set), `rad` (5/5 unity builds + `raddbg-assets` + 8/8 official tests byte-equal), `san` (ASan+UBSan + `BUSTER_WF_CHECK_LABELS` across all 6 corpora).
- **Generated-code guard** (`gencode_sqlite_pair.txt`): SQLite 30K-row indexed query runtime `30.172 -> 29.893 ms` (**`0.9898x`**, 1.0% faster generated code, byte-identical output).

## Refuted Hypotheses Recorded During Investigation

- Applying `MADV_HUGEPAGE` to the sparse general `eng->slab` added ~57–62 MB of zeroed THPs and slowed `lnk.c` (+5.9%) and `radbin_main.c` (+4.2%); restricting THP to dense arenas (`hot_slab`, `work_slab`, `elf_out`, and `src_arena + VFS_ARENA_BASE`) turned those into `-7.0%` and `-11.7%`.
- Unguarded `LEA_SIB`/`SETCC`/`ADD_MI8` vectorization in `wf_encode_flush` added +7.64M ZMM instructions and regressed RAD `ENCODE` (6.74M -> 7.58M); reverting it while keeping 8B AoS `mops[8192]` + 4-label branch-free cut `ENCODE` by -10.0% to -11.5%.
- Deferring `wf_pp_try_flatten_func_cold` to the 2nd invocation + swapping `wf_pp_expand_tile_slow_cold` out of `.text.wf_hot_fe` increased Lua `lvm.c` PP instructions (+278K) and doubled L1I misses.
- Absorbing in-block strings/`/`/`//` in `wf_lex_tile_core` spilled live loop registers (+1.2–1.4M L1D loads); prefetching inside `wf_intern_resolve_t1_misses_cold` mispredicted on small miss counts.
- Lowering `t1_grow_limit` from 70% to 55% triggered a mid-batch T1M rehash on musl/buster tools; pre-baking 48B `WfMacro` arrays in `WfHdrReplayPool` added cold read bandwidth on musl.
- Tile-level `fn_q` batching in `wf_lower_tile` added +589K SQLite / +2.9M RAD `FILE_SCOPE` instructions for negligible `OC_MISS` reduction; moving `wf_parse_fn_params_cold` out of `.text.wf_warm_be` shifted warm layout and added +121K L1I misses.
- Native `WF_MOP_STORE_DISP` with `WF_REG_RSP` triggered `km_sib` scalar fallback in `wf_encode_flush` (+260K insns on SQLite `ENCODE`); keeping `RSP` stores on inline raw SIB preserved 16-wide AVX-512 encoding.
