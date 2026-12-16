# Wavefront Two-Phase Tile Lowering & `FILE_SCOPE` Sweep Optimization (#5104)

- **Issue:** [buster14a/buster#5104](https://github.com/buster14a/buster/issues/5104) (parent [#4961](https://github.com/buster14a/buster/issues/4961))
- **Scope:** Phase 1 — single-threaded two-phase tile lowering (`bdepth==0` `FILE_SCOPE` sweep -> continuous `FUNC_BODY` sweep) and `FILE_SCOPE` sweep optimization. Phase 2 (`--jobs` intra-TU multicore `FUNC_BODY` fan-out) remains follow-up scope under `#5104`.
- **Date (UTC):** 2026-12-16
- **Host:** `benchpress` — AMD Ryzen 7 9700X (Zen 5, 8 cores, SMT sibling offline on pinned core 2), Linux 6.18.50-2-lts, Clang 23.1.4 (`-O3 -march=znver5 -fno-strict-aliasing -Wall -Wextra -Werror`)
- **Base commit (`buster14a/buster`):** `fe4bd27e`

## Summary of Kept Changes

1. **Full two-phase tile lowering (`WfFnJob` worklist, all non-deferred functions queued):**
   - Replaced the partial `qfn[128]` / `qfn_pids[768]` / `qfn_ptys[768]` arrays inside `WfEngine` with slab-backed 32-byte `WfFnJob` entries (`BUSTER_WF_MAX_QFN = 512`, `BUSTER_WF_MAX_QFN_PARAMS = 2112`), shrinking `WfEngine` BSS by **`9,664 B`** (`329,992 -> 320,328 B`).
   - Replaced `eng->param_ids[6]` / `param_types[6]` copies with zero-copy `const uint32_t* cur_param_ids` / `cur_param_types` pointers (loaded inside `wf_lower_function`'s `<= 6`-param fast path so `wf_lower_function` keeps tight `.text.wf_hot_be` alignment).
   - Queued **all** non-deferred function definitions (including `has_special_param`, `is_variadic`, `decl_is_weak`, and `nparams > 6`).
   - Preserved exact C17 ordering with flush guards on `#pragma pack`, global declarations, struct/union tag re-completion (narrowed so forward-declared tags do not split Sweep 2 batches), enum/typedef overwrites, trailing `__asm__`/aliases, and K&R/signature changes; saved/restored all `decl_*` and `last_ty_extra` state across `wf_flush_queued_fns` (fixing a pre-existing bug on `main` where `extern weak` global `_DYNAMIC[]` leaked `STB_WEAK` onto previously queued `__copy_tls` in musl's `__init_tls.c`).
   - Wrapped Sweep 2 in a single `WF_STG_FUNC_BODY` push/pop and deduplicated same-stage `wf_perf_push`/`wf_perf_pop` (`transitions/iter` on `sqlite3.c`: `11,138 -> 6,024`).
2. **`wf_lower_tile` outlining, unified decl fast path, register hygiene, and AVX-512 `rbrace_b0_mask` scan:**
   - Shrunk `wf_lower_tile` from `13,153 B` to **`7,285 B` (`-44.6%`)** by unifying its 9 chained declaration-prefix branches into one fast path and outlining 5 cold paths (`wf_find_tile_safe_limit_cold`, `wf_lower_tile_slow_decl_cold`, `wf_parse_kr_params_cold`, `wf_register_sym_alias_cold`, `wf_apply_trailing_meta_cold`).
   - Eliminated all address-taken hot loop locals in `wf_lower_tile` via a 3-register-arg `-O3` `WfSlowDecl` struct, returning `next_p` from `wf_try_defer_inline_lazy_cold`, and local K&R bools (eliminated ~2.2M stack spill/reload instructions on `musl_batch`).
   - Padded `WfTile.rbrace_b0_mask` to `BUSTER_WF_TILE_WORDS + 8u` and vectorized `wf_next_bit_long` with 512-token (8-qword) AVX-512 `_mm512_test_epi64_mask` scans.
   - Added `always_inline` to `wf_parse_type*` wrappers (eliminating 4 cold trampolines) and `wf_set_bind_inline`, plus a zero-param `()`/`(void)` fast path and direct-to-`qfn` parameter parsing.
3. **Lazy `static inline` parameter deferral + streamlined `wf_parse_fn_params_cold`:**
   - Added `bool params_lazy` to `WfDeferredInline` (size unchanged at 32 B, compatible with preamble pool serialization) and `wf_try_defer_inline_lazy_cold` + on-demand balanced `(params){body}` parsing in `wf_emit_referenced_inlines_cold`, skipping parameter parsing for ~4,050 unused `static inline` definitions in RAD.
   - Rewrote `wf_parse_fn_params_cold` from `BUSTER_WF_PRESERVE_COLD_OZ` (`4,832 B`) to a 5-register-arg `WfFnParamRes` `BUSTER_WF_WARM_FE` loop (`1,532 B`, `-68.3%`) with rare declarators outlined to `wf_parse_fn_param_slow_cold`, and changed `wf_bind_func_sig_cold` from `preserve_most` to `BUSTER_WF_COLD`.
4. **Minimal-width global bitfield stores & 2D flat small-struct array initializer lane:**
   - Replaced always-8-byte bitfield RMW in `wf_store_global_int_inline` with minimal 1/2/4/8-byte RMW based on `boff + bw`, eliminating Zen 5 ~20-cycle partial-STLF stalls on packed Zydis bitfield tables.
   - Upgraded `wf_init_global_step_cold` from `BUSTER_WF_PRESERVE_COLD_OZ` (`-Oz`) to `BUSTER_WF_COLD` (`-O3`) and added `wf_init_flat_2d_struct_array_cold` for 2D arrays of `2..16` flat `<= 8`-byte integer/bitfield structs (~7,500 Zydis filter rows in `raddbg_main.c`).
5. **Regression coverage:** Added `tests/wavefront/values/two_phase.c` + `two_phase_main.c` (verified against Clang `-O0` and across all 65 tile targets `16..80` in `wf_gates`).

## Rejected Approaches (Measured on 9700X)

- **Hoisting `eng->cur_param_ids`/`cur_param_types` loads above `wf_lower_function`'s capacity check:** Grew `wf_lower_function` by `+67 B` and added a register spill; moving loads inside `if (nparams <= 6u && !has_special_params)` kept `.text.wf_hot_be` tight.
- **Disabling `is_lazy_inline` in `batch_mode`:** Increased `musl_batch` instructions by `+1.97M` (`391.82M -> 393.78M`); the actual `musl_batch` overhead was `wf_lower_tile` spilling 6 locals via `&p`/`&base_ty`/etc. into `-Oz` `wf_lower_tile_slow_decl_cold`, which `WfSlowDecl` (`-O3`) eliminated (`-2.23M` insns, `-1.75M` cycles).
- **Skipping `ident_ty_extra[name_id]` zeroing when `decl_ex == 0`:** Unsafe for `_Generic`/`typeof` when overwriting an identifier with non-zero metadata; kept `(decl_ex | eng->ident_ty_extra[name_id]) != 0u`.
- **Flushing queued functions when a function declaration replaces a non-`WF_SYM_FUNC` binding:** Exposed a latent `wf_lower_typedef_cold` issue on musl's `__libc_start_main.c` (`static lsm2_fn libc_start_main_stage2;`); removing the invalid non-FUNC flush check restored bit-identical output on `__libc_start_main.o`.

## 9700X Paired Cold `wf_bench` Across 3 Code Placements (`p0` / `p1040` / `p2096`)

Full log: [`wf_bench_7corpora_full.log`](wf_bench_7corpora_full.log).

| Corpus | Reps | `p0` ratio (base -> final) | `p1040` ratio (base -> final) | `p2096` ratio (base -> final) | 3-placement mean ratio | Faults (base -> final) | RSS KB (base -> final) |
| --- | ---: | --- | --- | --- | ---: | --- | --- |
| `sqlite3.c` | 25 | `0.9942` (`8.906 -> 8.864 ms`, `1.073 GB/s`) | `0.9891` (`8.953 -> 8.847 ms`, `1.075 GB/s`) | `0.9893` (`8.934 -> 8.830 ms`, `1.077 GB/s`) | **`0.9909` (-0.91%)** | `896 -> 902` (+6) | `21,496 -> 21,436` (**-60**) |
| `shell.c` | 15 | `1.0043` (`3.431 -> 3.443 ms`) | `0.9952` (`3.448 -> 3.437 ms`) | `0.9975` (`3.441 -> 3.413 ms`) | **`0.9990` (-0.10%)** | `650 -> 658` (+8) | `12,188 -> 12,312` (+124) |
| `raddbg_main.c` | 7 | `0.9788` (`35.464 -> 34.918 ms`) | `0.9902` (`35.332 -> 34.941 ms`) | `0.9857` (`35.362 -> 34.857 ms`) | **`0.9849` (-1.51%)** | `4,251 -> 4,268` (+17) | `66,212 -> 66,204` (-8) |
| `radbin_main.c` | 11 | `0.9809` (`11.214 -> 11.091 ms`) | `0.9946` (`11.169 -> 11.075 ms`) | `0.9868` (`11.198 -> 11.047 ms`) | **`0.9874` (-1.26%)** | `1,530 -> 1,544` (+14) | `24,868 -> 24,872` (+4) |
| `lnk.c` | 11 | `0.9886` (`13.776 -> 13.604 ms`) | `0.9901` (`13.761 -> 13.626 ms`) | `0.9825` (`13.758 -> 13.547 ms`) | **`0.9871` (-1.29%)** | `1,649 -> 1,655` (+6) | `26,492 -> 26,496` (+4) |
| `lua_batch` (33u) | 11 | `1.0028` (`9.399 -> 9.414 ms`) | `1.0019` (`9.398 -> 9.431 ms`) | `1.0026` (`9.390 -> 9.414 ms`) | `1.0024` (+0.24%) | `1,275 -> 1,286` (+11) | `11,620 -> 11,752` (+132) |
| `musl_batch` (1336u) | 7 | `1.0035` (`28.497 -> 28.553 ms`) | `0.9998` (`28.631 -> 28.556 ms`) | `0.9954` (`28.734 -> 28.626 ms`) | **`0.9996` (-0.04%)** | `1,684 -> 1,691` (+7) | `23,552 -> 23,556` (+4) |

## Non-Multiplexed `--perf-stages` (Warm, Pinned Core 2, `running=100.00%`)

Full logs: [`perf_stages_base.log`](perf_stages_base.log), [`perf_stages_final.log`](perf_stages_final.log).

### `sqlite3.c` (5 reps, `toks=681,548`, `funcs=2,602`, `mops=311,310`)

| Metric | Base (`fe4bd27e`) | Final | Delta |
| --- | ---: | ---: | ---: |
| Uninstrumented wall / cycles | `8.294 ms` / `44.185M` | `8.171 ms` / `43.639M` | **`-1.48%`** / **`-0.546M` (-1.24%)** |
| Stage transitions / iter | `11,138` | `6,024` | **`-45.9%`** |
| `FILE_SCOPE` cycles / insns | `2.357M` / `5.882M` | `1.801M` / `5.467M` | **`-23.6%`** / **`-7.1%`** |
| `FILE_SCOPE` L1I misses / `OC_MISS` / bmiss | `30.93K` / `0.408M` / `34.73K` | `8.74K` / `0.205M` / `23.36K` | **`-71.7%`** / **`-49.8%`** / **`-32.7%`** |
| `FUNC_BODY` cycles / L1I misses / `OC_MISS` | `22.005M` / `230.80K` / `3.975M` | `21.316M` / `147.32K` / `3.158M` | **`-3.1%`** / **`-36.2%`** / **`-20.6%`** |

### `raddbg_main.c` (3 reps, `toks=2,883,547`, `funcs=3,477`, `mops=1,177,147`)

| Metric | Base (`fe4bd27e`) | Final | Delta |
| --- | ---: | ---: | ---: |
| Uninstrumented wall / cycles | `30.222 ms` / `161.900M` | `29.906 ms` / `160.111M` | **`-1.05%`** / **`-1.789M` (-1.11%)** |
| Uninstrumented instructions | `535.853M` | `526.917M` | **`-8.936M` (-1.67%)** |
| `FILE_SCOPE` cycles / insns | `17.262M` / `88.937M` | `14.805M` / `79.457M` | **`-14.2%`** / **`-10.7%`** |
| `FILE_SCOPE` L1I misses / `OC_MISS` / bmiss | `77.67K` / `1.649M` / `80.27K` | `23.76K` / `0.884M` / `66.00K` | **`-69.4%`** / **`-46.4%`** / **`-17.8%`** |
| `FUNC_BODY` cycles / L1I misses / `OC_MISS` | `63.905M` / `789.14K` / `12.279M` | `63.293M` / `703.37K` / `11.438M` | **`-1.0%`** / **`-10.9%`** / **`-6.8%`** |

### `shell.c` (5r), `radbin_main.c` (3r), and `lnk.c` (3r)

| Corpus | Uninstr cycles (base -> final) | `FILE_SCOPE` cycles (base -> final) | `FILE_SCOPE` L1I misses (base -> final) | `FUNC_BODY` L1I misses (base -> final) |
| --- | --- | --- | --- | --- |
| `shell.c` | `14.756M -> 14.677M` (`-0.54%`) | `0.776M -> 0.643M` (**`-17.1%`**) | `10.63K -> 3.80K` (**`-64.3%`**) | `71.42K -> 55.88K` (**`-21.8%`**) |
| `radbin_main.c` | `51.427M -> 50.845M` (`-1.13%`) | `3.815M -> 2.969M` (**`-22.2%`**) | `36.51K -> 8.89K` (**`-75.6%`**) | `257.06K -> 220.73K` (**`-14.1%`**) |
| `lnk.c` | `63.470M -> 62.675M` (`-1.25%`) | `4.468M -> 3.383M` (**`-24.3%`**) | `52.73K -> 10.24K` (**`-80.6%`**) | `409.81K -> 354.55K` (**`-13.5%`**) |

### Note on `#5104` Pre-`#5098` `FILE_SCOPE` Cycle Estimates (`<= 1.2M` `sqlite3` / `<= 11M` `raddbg`)

`#5104`'s initial target estimates were drafted before `#5098` (partial `qfn[128]`) and `#5103` landed. Hardware `perf` profiling on the 9700X documents the remaining `FILE_SCOPE` floor:
- **`raddbg_main.c` (`14.805M` cyc):** `~8.2M` cycles (`55%`) are static data-table initializers (`wf_init_global_step_cold` `3.50M` for 7,964 union-designated `OPERAND_DEFINITIONS[]` + `STR_MNEMONIC` + pointer tables, `wf_init_flat_struct_array_avx512` `2.49M`, `wf_eval_const_expr_cold` `0.78M`, string/decl init `~1.4M`), leaving `~6.6M` cycles for all non-initializer declarations (3,477 fn defs, 4,198 `static inline`s, 10,000+ structs/typedefs/protos).
- **`sqlite3.c` (`1.801M` cyc):** `~1.18M` cycles are 2,602 function headers + ~800 protos (`wf_lower_tile` + `wf_parse_fn_params_cold`, ~450 cyc/fn including `binds`/`fn_proto_idx` L2 misses) and `~0.58M` cycles are ~600 structs/typedefs/globals.

## Verification & Receipts

- [`wf_gates.log`](wf_gates.log): **9/9 PASS** (`38.92s` — Release/static/ASan+UBSan+`BUSTER_WF_CHECK_LABELS=1`, `--test`, preamble pool, value fixtures including new `two_phase.c` across 65 tile targets `16..80`, `4k==24k==48k`, `batch==single`, c-testsuite 220/220, SQLite 0/14, Lua 33u × 3 link orders, musl 1,336u, RAD 5/5 + 8/8 official tests).
- [`bitid.log`](bitid.log): **7/7 primary targets + Lua 33/33 + musl 1,335/1,336 BIT-IDENTICAL `.o`** vs `fe4bd27e`. The single musl difference (`__init_tls.o`) has identical machine code/relocations and fixes `fe4bd27e`'s leaked `STB_WEAK` -> Clang-matching `STB_GLOBAL` on `__copy_tls`.
- [`call_graph.log`](call_graph.log): `./build.sh --config Release && ./build.sh check-call-graph --config Release` PASS (`0 cycles, 15 allowed, 0 split variables`) and `single_return check` PASS (`0 functions break the rule`).
- [`host.txt`](host.txt): Host CPU/kernel/loadavg/busiest procs, Clang 23.1.4 revision, binary SHA-256s, `.text`/`.bss` sizes (`-9,664 B` BSS), exact `p0`/`p1040`/`p2096` placement addresses, and per-symbol sizes (`wf_lower_tile`: `13,153 -> 7,285 B`; `wf_parse_fn_params_cold`: `4,832 -> 1,532 B`).
