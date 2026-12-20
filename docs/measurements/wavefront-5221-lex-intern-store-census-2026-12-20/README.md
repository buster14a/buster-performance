# Wavefront #5221 Current-Main `LEX -> INTERN` Store Census and Review Resolution

- **Issue:** [buster14a/buster#5221](https://github.com/buster14a/buster/issues/5221) (Part of [#4961](https://github.com/buster14a/buster/issues/4961), roadmap [#5219](https://github.com/buster14a/buster/issues/5219))
- **Baseline:** `buster14a/buster` clean `origin/main` at [`9bd9f8e9945c72db6929cae1dd58139028408736`](https://github.com/buster14a/buster/tree/9bd9f8e9945c72db6929cae1dd58139028408736) (**zero production compiler edits**)
- **Scope & host provenance:**
  - **Deterministic, architecture-independent software census** across all 7 pinned corpora (`sqlite3`, `shell`, `lua33`, `musl1336`, `radbin`, `lnk`, `raddbg`) plus 2 synthetic valid C17 dense-punctuation stress fixtures (`dense_punct`, `mixed_density`), verified with **`1,376 / 1,376` byte-identical `.o` SHA-256 parity** ([parity_1376_log.txt](parity_1376_log.txt)) and **`0 / 6,999,039` token conservation residual** across all 9 workloads.
  - **Static `-O3 -march=znver5` disassembly & instruction/store audit** compiled with Clang 23.1.7 (`-fno-stack-protector` to match CI Clang 23.1.4; never executed on Zen 4).
  - **Complete current-`main` (`9bd9f8e99`) producer/consumer inventory** of every `tile->data` and `tile->tok_len` read and write across `LEX`, `INTERN`, `PP`, `STRUCT`, `LOWER`, and `BUSTER_WF_OPT`.
  - **Reconciliation against existing published Ryzen 7 9700X (Zen 5) records:** [`wavefront-5219-coverage-2026-12-17`](../wavefront-5219-coverage-2026-12-17), [`wavefront-5299-review-2026-12-17`](../wavefront-5299-review-2026-12-17), [`wavefront-4961-ceiling-review-2026-12-17`](../wavefront-4961-ceiling-review-2026-12-17), and [`wavefront-5483-v35a-lex-census-2026-12-18`](../wavefront-5483-v35a-lex-census-2026-12-18).
  - **Zero Benchpress runs and zero Zen 4 hardware timings/PMCs** are reported or substituted for Zen 5 9700X measurements. See [provenance.txt](provenance.txt) for exact corpus pins and header notes (`radbin`/`lnk`/`raddbg` compiled with host `--rad-system-headers`; `sqlite3` compiled with `-DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION`, matching `wf_gates`/`ceiling-review`/`#5483`, with a no-`-D` cross-check in [sqlite3_noD_crosscheck.txt](sqlite3_noD_crosscheck.txt) matching `c4a534a18` `tile_in=681,548` and `972214c8` `lex_out16=1,435` to the single token).

---

## Executive Verdict: **NO-GO** on Both Experiment 1 and Experiment 2 (Recommend Closing `#5221`)

All four review threads on `#5221` (Comments 1–4) and the published 9700X `#5483` V3.5-A zero-skid IBS0 / microbenchmark census hold identically — and are **sharper** — on current `main` (`9bd9f8e99`):

1. **The `LEX -> INTERN` boundary never leaves Zen 5's 1 MiB L2 — and mostly never leaves its 48 KiB L1D.**
   - Maximum `LEX -> INTERN` handoff segment (`6 B/token`) across all 7 real corpora is **`288.1 KiB`** (`raddbg`, `49,166` tokens; `sqlite3` max is `184.1 KiB`, `lua33` max is `46.8 KiB`).
   - **`54.2%`** (`sqlite3`), **`71.7%`** (`shell`), **`73.3%–78.9%`** (`lnk`/`radbin`), **`83.0%`** (`musl1336`), and **`100.0%`** (`lua33`) of all `LEX -> INTERN` tokens fit completely inside **Zen 5's 48 KiB L1D** (`<= 8,192` tokens).
   - The `14.665 MB` (`sqlite3`) / `82.042 MB` (`raddbg`) summed store widths are `5.49×–7.15×` L1D overwrites of the same hot cache lines, not memory or L3 traffic.
2. **Experiment 1 (narrower stores / `if (ntok > 16u)` guard on the 2nd `out_data` store) is structurally negative and `22×–40×` below the `>= 10%` target:**
   - **Masked stores (`VMOVDQU32 [mem]{k}, zmm`) save nothing on Zen 5:** measured on 9700X (`zen5-masked-store-cost.md`, PR #209), a masked 512-bit store dispatches as a full 512-bit store (`1/cyc`, identical `store_queue_rsrc_stall` even with an all-zero mask) and adds `~3–4` TSC ticks forwarding latency (`zen5-masked-store-forwarding.md`).
   - **Guarding the 2nd `out_data` store (`if (ntok > 16u)`):** At `-O3 -march=znver5` on `9bd9f8e99`, a clean 64-byte iteration of `wf_lex_tile_core` is **`96` static instructions** containing `1` byte store + `4` × 64B ZMM stores. Skipping the 2nd `out_data` store removes **`4` instructions** (`vextracti128`, `vpmovzxbd`, `vpaddd`, `vmovdqu64 0x40(...)`) while adding `2` (`cmpq` + `jae`) on `<= 16` (**net `2` insns saved**) and adding `3` (`cmpq` + taken `jae` + jump back) on `> 16`.
   - Even at an aggressive **`1.0` cycle per skipped store with `0` branch mispredictions**, Experiment 1 caps at **`0.045 M` cyc** (`0.25%` of `LEX+INTERN+PP`) on `sqlite3` and **`0.307 M` cyc** (`0.45%` of `LEX+INTERN+PP`) on `raddbg` (`22×–40×` below `#5221`'s `>= 10%` target). Under the 2-net-instruction budget at `3.5` IPC, `musl1336` (`42.81% > 16`) and `dense_punct` (`99.19% > 16`) retire **more instructions even with a 100% perfect branch predictor** (`+7,449` insns on `musl1336`, `+31,653` insns on `dense_punct`).
   - **Branch-miss break-even is `2.2%–3.7%` (at `25.6` cyc/bmiss) or `1.6%–2.7%` (at `35` cyc/bmiss)**, whereas `H = (ntok > 16)` has `0.724` bits conditional entropy on `sqlite3` (`22.2%–23.9%` software predictor miss rate -> `~0.35 M` cyc penalty), `0.815` bits on `musl1336` (`19.7%–25.0%` -> `~0.27 M` cyc penalty), `0.865` bits on `mixed_density` (`9.3%–44.7%`), and `0.227` bits even on `raddbg` (`3.65%–4.14%` -> `~0.30 M` cyc penalty, erasing the entire optimistic `0.307 M` store ceiling).
3. **Experiment 2 (compact `uint16_t` or `uint8_t` side stream + decode in `INTERN`) increases live writes, increases `INTERN` reads, and already lost on 9700X in `#5483`:**
   - **Current `main` (`9bd9f8e99`) has even MORE live downstream offset consumers than `c4a534a18`:** `51.94%` (`musl1336`) to `57.19%` (`raddbg`) and `63.22%` (`dense_punct`) of all tokens exiting `INTERN` **still hold raw 32-bit source offsets** in `tile->data` (`out_punct` + `out_str` + `out_spell` + `out_pp_number` + `out_stray`), including **`90,483`** `#5448` `WF_TOK_SPELL` tokens on `raddbg` (`7,087` restored on `sqlite3`, `107,110` on `raddbg`), **`87,210`** `wf_intern_decimal_block` punctuator reads on `musl1336` (`19,977` on `raddbg`, `8,422` on `sqlite3`), **`4,288`** `wf_pp_space_flag_at` punctuator reads on `raddbg`, **`243`** `#5448` `wf_pp_spell_char_src_cold` preceding-punctuator reads on `raddbg`, and **`1,501`** `PP` `__LINE__` punctuator anchor reads on `raddbg` (`1,239` on `lnk`, `807` on `radbin`).
   - Because Stock writes `data[]` (`4 B`) only once in `LEX` and **zero times in `INTERN`** for these `52%–63%` offset-retaining tokens, a 2-byte `uint16_t` relative side stream (`Experiment 2A`) forces `INTERN` to materialize `4 B` for `100%` of tokens, **increasing live data writes on every single workload (`9/9`) by `+2.31%` to `+9.67%`** (`+156.1 kB` on `sqlite3`, `+843.8 kB` on `raddbg`, `+324.2 kB` on `dense_punct`) and **increasing `INTERN` read bytes on `8/9` workloads** (`+9.5%` on `sqlite3`, `+7.4%` on `raddbg`).
   - **16-bit base overflow proof (Comment 2 confirmed & decomposed):** A single 16-bit base per `wf_lex_tile_core` entry overflows/underflows on `12,687` (`radbin`), `16,919` (`lnk`), and `23,507` (`raddbg`) emissions — `97.8%–98.8%` from pre-emit `#include` file switches inside `wf_lex_tile_core` (`13,765` / `18,088` / `27,349` total diff-file emissions) plus `274–279` same-file `>64 KiB` skips (`113` on `sqlite3`, `79` on `shell`). Even anchored at the first emission of each `wf_lex_tile` handoff, a single 16-bit base still fails on **`162,588` (`50.7%`)** emissions on `raddbg` (`192` mid-tile `>64 KiB` splits) and **`11,523` (`20.1%`)** on `sqlite3` (`33` mid-tile `>64 KiB` splits).
   - **Experiment 2B (`uint8_t sp_v` + 8 B per emitting block):** On `raddbg` (`mean_ntok = 8.95`), `8 B/block = 0.89 B/tok` makes Experiment 2B write **`16.967 MB` vs Stock `16.466 MB` (`+501 kB` more live bytes)**, and `#5483`'s 9700X microbenchmark (`kB3_compact_vpermt`) already measured Experiment 2B in `LEX` alone (before any `INTERN` decode!) as **`+7.6%` slower** than `kB1_stock` on `sqlite3_full` (`0.6591` vs `0.6128 cyc/B`) and **`+6.2%` slower** on `raddbg_full` (`0.4519` vs `0.4257 cyc/B`).
4. **Published 9700X `#5483` zero-skid IBS0 + `kB1_stock` vs `kB2_tokmask` already bounds ALL 4 stores + compression:**
   - Deleting **all compression (`VPCOMPRESSB`/`VPERMB`/`VPSUBB`) AND all 4 64B stores** (`kB1_stock` -> `kB2_tokmask` on 9700X) freed only **`0.157 M` cyc** on `sqlite3` (`0.86%` of `LEX+INTERN+PP`) and **`1.587 M` cyc** on `raddbg` (`2.32%` of `LEX+INTERN+PP`); zero-skid IBS0 for the entire `comp_store_5221` region is `0.535 M` (`sqlite3`) / `2.470 M` (`raddbg`).
   - **Remaining 9700X-only gate (NOT run here per scope):** Comment 3/4's `perf stat` measuring `store_queue_rsrc_stall` (`0x4ae`) inside `WF_STG_LEX` on `benchpress` has not been executed by this session. Given that deleting all 4 stores + compression in `kB2_tokmask` already proved `<= 0.157 M` (`sqlite3`) / `<= 1.587 M` (`raddbg`) on the exact same 9700X silicon, `#5221` can be closed now, or optionally confirmed with one 10-second `benchpress` `store_queue_rsrc_stall` check (exact command in Part 4).

---

## Point-by-Point Resolution of `#5221` Review Feedback

| Source | Review Point / Obligation | Current-`main` (`9bd9f8e99`) Evidence & Resolution |
|---|---|---|
| **Issue body** | Re-census `<= 16` starts, summed store widths, live 6 B/tok bytes on current `main`, plus densely punctuated C | Part 3.1 (`summary_emissions_stores.tsv`): `77.79%` `sqlite3` (`14.665 MB` vs `4.030 MB` live), `95.86%` `raddbg` (`82.042 MB` vs `17.301 MB` live); `dense_punct` `0.81% <= 16` (`99.19% > 16`, `91.54% > 48`); `mixed_density` `62.49% <= 16`. `0 / 6,999,039` token residual. |
| **Issue body** | Proof obligation: inventory every raw offset read before designing compact offsets | Part 1 below lists every single `LEX`, `INTERN`, `PP`, `LOWER`, and `BUSTER_WF_OPT` consumer at exact `9bd9f8e99` lines, including post-`c4a534a18` additions (`#5448` `WF_TOK_SPELL` & `wf_pp_spell_char_src_cold`, `#5303` `<%`, `#5312` splices, `#5450` `WF_TOK_STRAY`, `#5451`/`#5452` prefixes, `#5522` opt string copy) and `wf_intern_decimal_block`. |
| **Comment 1** | Drop masked stores in Experiment 1 (`zen5-masked-store-cost.md`, `zen5-masked-store-forwarding.md`) | Confirmed & retained: masked 512-bit store = full store (`1/cyc`, identical STQ stalls) + `~3–4` tick forwarding latency. |
| **Comment 1** | Watch `musl1336` `ntok > 16` branch-miss cliff (`57.1% <= 16`) & densely punctuated C | Confirmed & quantified (Part 3.3): `musl1336` is `57.19% <= 16` (`42.81% > 16`), `h_cond = 0.815` bits, `lhist12 = 19.69%` misses, and retires `+7,449` more insns even at `0%` misses; `dense_punct` is `99.19% > 16` (`+31,653` net insns). Even `sqlite3` (`h_cond = 0.724` bits, `23.87%` miss) and `raddbg` (`3.65%` miss vs `3.74%` break-even) lose or break even. |
| **Comment 1** | Experiment 2 (`VPMOVDW` `uint16_t`) + recompute split-word rewind `pos = out_data[count]` + materialize only strings/directives/floats/long-ints | **Refuted (accepted in Comment 4, strengthened on `9bd9f8e99`):** Split-word rewinds (`rewind_split_op`) occur `695` (`sqlite3`) / `779` (`raddbg`) times and core-exit rewinds `74` / `442` times; punctuators (`52%–63%` of tokens) + `#5448` `WF_TOK_SPELL` (`90,483` on `raddbg`) MUST also be materialized in `tile->data` for `INTERN` and `PP`, causing Experiment 2A to write `+2.31%` to `+9.67%` MORE live bytes on all 9/9 workloads. |
| **Comment 2** | 16-bit per-entry base overflows (`12,673` `radbin`, `16,906` `lnk`); must use bounded spans, end at source switch, preserve non-offset payloads | Confirmed & decomposed (Part 3.4): `9bd9f8e99` gives `12,687` (`radbin`), `16,919` (`lnk`), `23,507` (`raddbg`) from entry (`97.8%–98.8%` from pre-emit `#include` file switches + `274–279` same-file `>64 KiB` skips; `113` same-file on `sqlite3`), and even from tile-handoff first emission `162,588` (`50.7%`) `raddbg` and `11,523` (`20.1%`) `sqlite3` emissions still overflow 16 bits (`192` and `33` mid-tile `>64 KiB` span splits). Non-offset payloads (`WF_TOK_RAW_BYTES`, `WF_TOK_PRAGMA_PACK`, `WF_TOK_CHAR`, `WF_TOK_INT64`) are preserved separately. |
| **Comment 2** | `lex_swaps` (`12,198` on `musl`) is a sequence statistic, not a branch-miss estimate; verify full consumer cost & store widths | Addressed (Part 3.1, 3.3, 3.4): `lex_swaps_from_low = 12,229` on `musl1336` at `9bd9f8e99`, now paired with full Markov transition matrices, marginal/conditional entropies, 4 software predictor bounds (`static_nt`, `bimodal2`, `lhist4/8/12`), exact L1D split-line counts, and exact `LEX + INTERN` live read/write byte budgets. |
| **Comment 3** | Boundary stays in 1 MiB L2 (`~288 KiB`), 4 stores are ~2% of `LEX` insns, ~8 L1D writes/emission, Exp 1 ceiling `<= 0.45%`/`0.25%` of `LEX+INTERN+PP`, Exp 2 moves writes `4 B -> 6 B` | Confirmed & sharpened on `9bd9f8e99`: `100%` stays in `<= 288.1 KiB` L2 (`54%–100%` inside `48 KiB` L1D on 6 of 7 corpora!); exact L1D cache-line touches = **`7.12–7.82` lines/emission** across all 7 real corpora; `4` stores = **`4.17%`** of clean 96-insn 64B iteration; Exp 1 ceiling confirmed `<= 0.45%` / `<= 0.25%`; Exp 2A live `data[]` writes = **`6.00–6.05 B/tok`** vs Stock **`5.71–5.90 B/tok`** across real corpora (`5.47 B/tok` on `dense_punct`). |
| **Comment 3 & 4** | Settlement gate: one `perf stat` of `store_queue_rsrc_stall` (`0x4ae`) in `LEX` on 9700X | Explicitly reconciled with `#5483` 9700X `kB1_stock` vs `kB2_tokmask` (`0.157 M` `sqlite3` / `1.587 M` `raddbg` for deleting ALL 4 stores + compression) and exact 9700X command documented in Part 4 (not run here per no-Benchpress scope). |

---

## Part 1: Complete Current-`main` (`9bd9f8e99`) `LEX -> INTERN` Producer & Consumer Audit

### 1.1 `WfTile` Layout (`src/buster/compiler/c_wavefront_base.h:1464-1510`, `c_wavefront.c:1079-1088, 3737-3758, 4379-4452`)
- `kind_buf0[262144 + 64]`, `tok_len_buf0[262144 + 64]`, `data_buf0[262144 + 64]` (all `aligned(64)`).
- When `use_raw == true` (`62.9%–100.0%` of tokens across the 7 corpora), `LEX` writes `kind` and `data` into `alt_kind` / `alt_data` (`buf1_kind` / `buf1_data`, also 64B-aligned) and `tok_len` into `tok_len_buf0`, capped at `BUSTER_WF_PP_SUBTILE_CAP = 49152`.
- `INTERN` consumes the handoff in `BUSTER_WF_INTERN_BLK = 2048`-token L1D sub-blocks (`2048 × 6 B = 12 KiB`).

### 1.2 Every `tile->data` / `tile->tok_len` Producer in `LEX` (`c_wavefront_lex.c`, `c_wavefront_pp.c`)
1. **Vector emit path (`c_wavefront_lex.c:6000-6014`):** writes 64B `out_kind`, 64B `out_len`, 64B `out_data[0..15]`, 64B `out_data[16..31]`, plus guarded 64B `out_data[32..47]` (`ntok > 32`) and `out_data[48..63]` (`ntok > 48`). All tokens written here have raw 32-bit `src` byte offsets in `out_data`.
2. **`prev_len` 1-byte patch (`c_wavefront_lex.c:5792`):** `out_len[count + prev_w] = (uint8_t)(prev_len + ext)`.
3. **All-word 64B chunk (`c_wavefront_lex.c:5777-5780`):** scalar `out_kind`/`out_len`/`out_data = pos` (`0` hits across all 9 workloads).
4. **Inline `"..."` (`post_special == 4`, `c_wavefront_lex.c:6109-6113`):** strips prefix (`wf_strip_lit_prefix`), writes `WF_TOK_STR` + raw `src` offset `sp_lit_off`.
5. **Inline 3-byte `'c'` (`post_special == 5`, `c_wavefront_lex.c:6119-6122`, `#5448`):** writes `WF_TOK_SPELL` + raw `src` offset `sp_lit_off`.
6. **Rare special path (`wf_consume_special_rare`, `c_wavefront_lex.c:4980-5030`):**
   - `"` (`4989-4996`): `WF_TOK_STR` + raw `src` offset.
   - `'` (`wf_lex_char_warm` / `wf_lex_char_tok` / `wf_lex_char_after_ident_cold`, `4727-4858`, `#5419`/`#5448`/`#5451`): nonnegative plain/`L` -> `WF_TOK_SPELL` + raw `src` offset; negative/typed -> `WF_TOK_CHAR` or `WF_TOK_INT64` with **non-offset** decoded value / `i64_pool` index!
   - `%` (`wf_lex_percent_cold`, `4874-4903`, `#5303`): `<` + `%` folds in place to `WF_TOK_LBRACE` (`tok_len = 2`); `%>`, `%=`, `%` write raw `src` offset.
   - `/` / `/=` (`5011-5019`): raw `src` offset.
   - Stray byte in macro args (`wf_lex_stray_cold`, `4961-4966`, `#5450`): `WF_TOK_STRAY` + raw `src` offset.
7. **Raw byte initializer fast path (`wf_lex_try_raw_bytes_cold`, `c_wavefront_lex.c:5643-5654`):** optional `WF_TOK_COMMA` (raw `src` offset) + `WF_TOK_RAW_BYTES` (**non-offset** `rb_idx`).
8. **`#pragma pack` / `_Pragma` / object pragma (`wf_pp_handle_pragma_cold`, `c_wavefront_pp.c:14609-14653`):** `WF_TOK_PRAGMA_PACK` (**non-offset** `code`).

### 1.3 Every Raw Offset (`tile->data`) & `tile->tok_len` Consumer Across All Stages (`9bd9f8e99`)

| Stage | Function & Exact `9bd9f8e99` Location | Token Kinds Read | Raw Offset / `tok_len` Dependence |
|---|---|---|---|
| **LEX** | `wf_lex_tile_core` split-op rewind (`c_wavefront_lex.c:6018-6024`) | Last emitted punctuator | Reads `pos = out_data[count]` (`695` `sqlite3`, `779` `raddbg`) |
| **LEX** | `wf_lex_tile_core` exit rewinds (`c_wavefront_lex.c:6127-6156`) | Trailing word, `INT`/`DOT`/`PLUS`/`MINUS`, `wf_lex_piece_joins` (`5671-5701`) | Reads `out_data[count]` and `out_data[t] + out_len[t] == next` (`74` `sqlite3`, `442` `raddbg`) |
| **LEX** | `wf_strip_lit_prefix` (`4698-4720`) & `wf_lex_tile_end_prefix_cold` (`6187-6204`, `#5452`) | Preceding `WF_TOK_IDENT` (`L`/`u`/`U`/`u8`) before `"`/`'` | Reads `datas[count-1] + lens[count-1] == lit_pos` (`5` `musl1336`) |
| **LEX** | `wf_spl_tok_ends_at` / `wf_splice_join_tokens_cold` (`4778-4813`, `#5312`) | `IDENT`, `INT`, all punctuators | Reads `datas[t] + lens[t] == pos` to rewind across `\`-newline splices |
| **LEX** | `wf_lex_percent_cold` (`4888`) & `wf_lex_tile_end_cold` (`6232`, `#5303`) | Preceding `WF_TOK_LT` before `%` | Reads `data[n-1] + 1 == pos && tok_len[n-1] == 1` for `<%` digraph |
| **LEX** | `wf_lex_in_macro_args_cold` (`4929`, `#5450`) | Preceding `WF_TOK_IDENT` before `(` | Reads `src + tile->data[i-1]` when a stray byte is seen |
| **INTERN** | `wf_intern_decimal_block` (`c_wavefront_intern.c:4227-4277`) | **All 64 tokens in `{`/`}`/`,`/`INT` blocks (incl. punctuators!)** | Loads 4×16 `uint32_t` `data[i..i+15]`, uses `data[i]` (often `{`/`,`) as base (`2,716` calls / `87,210` punctuator slots on `musl1336`, `561` / `19,977` on `raddbg`, `263` / `8,422` on `sqlite3`) |
| **INTERN** | `wf_fixup_float_at_cold` (`4043-4132`) | `INT`, **`DOT`, `PLUS`, `MINUS`**, `IDENT` | Reads `datas[i] + lens[i] == datas[i+1]` (`3,658` hits `musl1336`, `1,562` `raddbg`, `89` `sqlite3`) |
| **INTERN** | `wf_parse_int_slow_ext` (`c_wavefront_lex.c:390-490`) | `INT` + adjacent `PLUS`/`MINUS` + `tok_len[idx+2]` | Reads `src + data[idx]` for scientific exponents, hex/octal/binary -> overwrites `data` with value/pool id OR sets `WF_TOK_SPELL`/`WF_TOK_PP_NUMBER` keeping raw `src` offset! |
| **INTERN** | `wf_parse_ints_batch` (`c_wavefront_intern.c:3715-4041`) | `WF_TOK_INT` (1/2/3/4+ digits + `0xHH` hex bursts) | Reads `src + datas[idx]` and `lens[idx]`; `0xHH` bursts keep raw `src` offset as `WF_TOK_SPELL` (`#5448`) |
| **INTERN** | `wf_intern_batch_t1s_4w*`, `wf_intern_batch_t1_2w*`, `wf_intern_batch_t1l` (`2985-3704`) | `WF_TOK_IDENT` (T1S/T1M/T1L/>56B) | Reads `datas[idx]` + `lens[idx]`, overwrites `datas[idx]` with `ident_id`; records `dyn_line_off` for `__LINE__`/line-macros |
| **INTERN** | `wf_compact_skipped_cold` (`4135-4208`) | All tokens in tile with float/exp holes | Compacts `kind`, `tok_len`, and `data` in place (`170` calls `musl1336`, `41` `raddbg`, `14` `sqlite3`) |
| **PP** | `wf_pp_space_flag_at` (`c_wavefront_pp.c:16815-16860`) & `wf_pp_str_space_flag_cold` (`16865-16913`) | **All punctuators (`16..63`), `WF_TOK_STR`, `WF_TOK_STRAY`** | Compares `datas[ti-1] + prev_len != datas[ti]` and inspects `src[cur-1]` / `src[prev_pos+prev_len]` for `#` stringizing & Prosser spacing (`4,288` punctuator hits `raddbg`, `1,874` `lnk`, `1,353` `radbin`, `398` `shell`, `180` `lua33`, `7` `sqlite3`) |
| **PP** | `wf_pp_spell_char_src_cold` (`17070-17135`, `#5448`) | **Preceding punctuator (`16..63`)** before `INT`/`INT64` | Reads `src` starting at `datas[ti-1] + wf_punct_tok_len(kinds[ti-1])` to recover exact hex/octal/char spelling in `#` (`243` `raddbg`, `72` `shell`, `7` `radbin`, `5` `lnk`) |
| **PP** | `wf_pp_resolve_inv_soff` (`17256-17325`) & `wf_pp_phase2_case_e_cold` (`21113-21116`) | **All punctuators (`16..63`), `WF_TOK_STR`** | Scans forward/backward for raw source offsets as `__LINE__` line anchors (`1,501` punctuator anchors `raddbg`, `1,239` `lnk`, `807` `radbin`, `129` `lua33`, `40` `sqlite3`) |
| **PP** | `wf_pp_stringify_soa_cold` (`17190-17235`) & `wf_pp_pragma_ops_cold` (`14445`) | `WF_TOK_STR`, `WF_TOK_SPELL`, `WF_TOK_PP_NUMBER`, `WF_TOK_STRAY` | Reads raw `src` offset for stringizing, pasting, and `_Pragma(...)` |
| **PP -> LOWER** | `wf_restore_spelled_ints_range` (`203-224`, `#5448`) | `WF_TOK_SPELL` | Decodes raw `src` offset in `tile->data` back to `WF_TOK_INT` value before lowering (`107,110` `raddbg`, `8,535` `musl1336`, `7,087` `sqlite3`, `4,105` `lnk`, `3,806` `radbin`, `1,681` `shell`, `896` `lua33`) |
| **LOWER / OPT** | `wf_emit_str_lit_fast` (`c_wavefront_lower.c:7948-7974`), `wf_opt_copy_str_lit_leaf` (`c_wavefront_opt.c:1735`, `#5522`), stray rejection (`c_wavefront_lower.c:520`) | `WF_TOK_STR`, `WF_TOK_STRAY` | Reads raw `src` offset directly from `tile->data` |

---

## Part 2: Static `-O3 -march=znver5` Disassembly Audit (`9bd9f8e99`)

Full clean-loop excerpt in [wf_lex_tile_core_clean_loop.znver5.asm](wf_lex_tile_core_clean_loop.znver5.asm) (`wf_lex_tile_core` size `0xe7b` = `3,707 B`, zero `%fs:0x28` stack protector, zero ZMM spills in the clean loop; see [znver5_symbols.txt](znver5_symbols.txt)).

| Clean 64 B Iteration Sub-Region (`0x4cf740..0x4cf913`) | Static Insns | Stores | Notes |
|---|---:|---:|---|
| `load_lut_hi` + `prev_len` patch (`0x4cf740..0x4cf7d0`) | 32 | 1 | `movb %dil, (%r15,%r9)` (1-byte `out_len` patch) |
| `op_merge` common path (`0x4cf7d6..0x4cf857`) | 27 | 0 | `vpermt2b`, `vpermi2b`, `vptestmb`, `vmovdqu8 {k1}` |
| `compress` + `4×64B` stores (`0x4cf85c..0x4cf8e0`) | 25 | 4 | `2×vpcompressb`, `vpermb`, `vpsubb`, `vpbroadcastd`, `4×vmovdqu64` |
| — *of which 2nd `out_data` store + prep* (`0x4cf8bb`, `0x4cf8c8..0x4cf8d4`) | *4* | *1* | `vextracti128`, `vpmovzxbd`, `vpaddd`, `vmovdqu64 0x40(%r10,%rdi,4)` |
| `loop_tail` back-edge (`0x4cf8e6..0x4cf913`) | 12 | 0 | `addl`, `testl`, `testq`, `lzcntq`, loop-end compares |
| **Total clean taken 64 B iteration** | **96** | **5** | 4 ZMM stores = **`4.17%`** of clean iteration (`~1.2%–1.9%` of total `LEX` insns/emission) |
| Out-of-line dense tail `>32` / `>48` (`0x4cfb12..0x4cfb51`) | 11 | 1–2 | `cmpq $0x21; jae` already out of line |
| Split-op rewind (`0x4cfb56..0x4cfb5e`) | 4 | 0 | `decl %eax; xorl %ebx,%ebx; movl (%r10,%rax,4), %ebp; jmp` |

**Direct instruction cost of Experiment 1 (`if (ntok > 16u)`):**
- On `ntok <= 16`: removes `4` instructions (`vextracti128`, `vpmovzxbd`, `vpaddd`, `vmovdqu64`) and adds `2` (`cmpq $0x11, %rcx; jae`), saving **net `2` instructions** (`~0.57` cycles at `3.5` IPC, or `<= 1.0` cycle even at a full cycle per skipped store).
- On `ntok > 16`: executes the same `4` instructions out of line PLUS `cmpq`, taken `jae`, and unconditional `jmp` back (**net `+3` instructions added**).

---

## Part 3: Passive Current-`main` Software Census (`1,376/1,376` `.o` Parity, `0` Token Residual)

### 3.1 Emissions, `ntok` Distribution, Store Widths, and L1D Cache-Line Splits ([summary_emissions_stores.tsv](summary_emissions_stores.tsv))

| Workload | `lex_emit` | `<=16` (`%`) | `17..32` | `>32` (`>48`) | Mean / p50 / p99 | `in_tok_total` (Resid) | Vec Store MB | Live 6 B MB (`×`) | Kind Overwrite | L1D Lines / Emit | Exp 1 Skipped Stores (L1D Line Cut) |
|---|---:|---:|---:|---:|---|---:|---:|---:|---:|---:|---:|
| `sqlite3` | 57,271 | 44,552 (`77.79%`) | 12,656 | 63 (0) | 11.67 / 12 / 26 | 671,739 (`0`) | 14.665 | 4.030 (`3.64×`) | `5.49×` | 7.79 | 44,552 (`19.18%`) |
| `shell` | 14,339 | 11,273 (`78.62%`) | 2,992 | 74 (20) | 11.16 / 11 / 29 | 163,747 (`0`) | 3.677 | 0.982 (`3.74×`) | `5.74×` | 7.66 | 11,273 (`19.28%`) |
| `lua33` | 13,380 | 10,712 (`80.06%`) | 2,665 | 3 (1) | 11.14 / 11 / 25 | 150,382 (`0`) | 3.426 | 0.902 (`3.80×`) | `5.74×` | 7.71 | 10,712 (`19.70%`) |
| `musl1336` | 52,948 | 30,279 (`57.19%`) | 21,581 | 1,088 (298) | 14.75 / 15 / 42 | 784,479 (`0`) | 13.643 | 4.707 (`2.90×`) | `4.34×` | 7.12 | 30,279 (`13.29%`) |
| `radbin` | 58,085 | 54,100 (`93.14%`) | 3,831 | 154 (6) | 9.68 / 9 / 24 | 565,449 (`0`) | 14.880 | 3.393 (`4.39×`) | `6.61×` | 7.74 | 54,100 (`22.98%`) |
| `lnk` | 71,868 | 66,938 (`93.14%`) | 4,793 | 137 (4) | 9.93 / 10 / 23 | 717,826 (`0`) | 18.407 | 4.307 (`4.27×`) | `6.45×` | 7.76 | 66,938 (`22.98%`) |
| `raddbg` | 320,419 | 307,156 (`95.86%`) | 13,057 | 206 (17) | 8.95 / 8 / 21 | 2,883,510 (`0`) | 82.042 | 17.301 (`4.74×`) | `7.15×` | 7.82 | 307,156 (`23.69%`) |
| `dense_punct` | 10,696 | 87 (`0.81%`) | 331 | 10,278 (9,791) | 57.33 / 59 / 63 | 612,925 (`0`) | 4.023 | 3.678 (`1.09×`) | `1.12×` | 11.48 | 87 (`0.12%`) |
| `mixed_density` | 24,496 | 15,307 (`62.49%`) | 2,029 | 7,160 (2,203) | 18.35 / 6 / 55 | 448,982 (`0`) | 6.870 | 2.694 (`2.55×`) | `3.49×` | 8.52 | 15,307 (`14.00%`) |

*(Full 65-bin `ntok` histogram in [summary_ntok_hist.tsv](summary_ntok_hist.tsv). `sqlite3` without `-DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION` gives `lex_emit = 58,386`, `in_tok_total = 681,548`, `out16_entry_total = 1,435` — exact match to `c4a534a18` and `972214c8`.)*

### 3.2 `LEX -> INTERN` Handoff Residency: 48 KiB L1D vs 1 MiB L2 ([summary_residency.tsv](summary_residency.tsv))

| Workload | Handoffs | `use_raw` % | Max Seg Tokens | Max Seg (6 B/tok) | Tokens in `<= 6 KiB` | Tokens in `<= 24 KiB` | **Tokens in `<= 48 KiB` (L1D!)** | Tokens in `48–288 KiB` (L2) | `> 288 KiB` Calls |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| `sqlite3` | 864 | 92.06% | 31,421 | 184.1 KiB | 10.51% | 29.49% | **54.15%** | 45.85% | 0 |
| `shell` | 706 | 100.00% | 26,734 | 156.6 KiB | 21.54% | 40.73% | **71.66%** | 28.34% | 0 |
| `lua33` | 985 | 83.89% | 7,981 | 46.8 KiB | 37.27% | 80.71% | **100.00%** | 0.00% | 0 |
| `musl1336` | 11,595 | 62.89% | 26,730 | 156.6 KiB | 63.45% | 77.33% | **82.98%** | 17.02% | 0 |
| `radbin` | 1,595 | 82.98% | 17,140 | 100.4 KiB | 27.19% | 63.74% | **78.85%** | 21.15% | 0 |
| `lnk` | 1,591 | 99.90% | 20,939 | 122.7 KiB | 22.51% | 54.28% | **73.26%** | 26.74% | 0 |
| `raddbg` | 2,603 | 83.24% | 49,166 | **288.1 KiB** | 9.03% | 20.97% | **28.53%** | 59.53% (+11.93% at 288.0–288.1 KiB) | 7 (all `<= 288.1 KiB`) |
| `dense_punct` | 20 | 100.00% | 49,006 | 287.1 KiB | 0.07% | 0.07% | 0.07% | 99.93% | 0 |
| `mixed_density` | 17 | 100.00% | 49,130 | 287.9 KiB | 0.09% | 0.09% | 1.75% | 98.25% | 0 |

*(The 7 `raddbg` handoffs above `49,152` tokens peak at `49,166` = `288.1 KiB` because the final 64B emission before `count >= limit` can overshoot `49,152` by up to `63` tokens; 100% of all handoffs stay within `28.1%` of Zen 5's `1,024 KiB` L2.)*

### 3.3 Experiment 1: `H = (ntok > 16)` Branch Entropy, Sequence Predictability, and Zen 5 Ceiling ([summary_exp1_branch.tsv](summary_exp1_branch.tsv))

*Note: Software predictor columns (`static_nt`, `bimodal2`, `lhist4/8/12`) are deterministic sequence-predictability bounds on the exact `H = (ntok > 16)` bit stream, not hardware Zen 5 TAGE measurements.*

| Workload | `>16` % | `swaps` (from low) | `P(H\|L)` / `P(H\|H)` | $H(Y)$ / $H(Y_t\|Y_{t-1})$ bits | `static_nt` / `bimodal2` / `lhist12` Misses (`lhist12` %) | Opt Save (`1.0c` / `2-ins`) M cyc | Break-Even Miss % (`25.6c` / `35c`) | Modeled `lhist12` Penalty (`25.6c`) / Net M cyc |
|---|---:|---:|---|---:|---|---:|---:|---:|
| `sqlite3` | 22.21% | 14,514 | 16.6% / 42.9% | 0.764 / **0.724** | 12,719 / 13,160 / **13,671 (`23.87%`)** | 0.045 / 0.015 | **3.04% / 2.22%** | 0.350 / **`-0.305`** |
| `shell` | 21.38% | 3,525 | 16.7% / 42.5% | 0.749 / **0.725** | 3,066 / 3,025 / **3,229 (`22.52%`)** | 0.011 / 0.004 | **3.07% / 2.25%** | 0.083 / **`-0.071`** |
| `lua33` | 19.94% | 3,410 | 17.5% / 36.0% | 0.721 / **0.728** | 2,668 / 2,929 / **2,997 (`22.40%`)** | 0.011 / 0.004 | **3.13% / 2.29%** | 0.077 / **`-0.066`** |
| `musl1336` | **42.81%** | 12,229 | 24.0% / 73.6% | 0.985 / **0.815** | 22,669 / 13,221 / **10,424 (`19.69%`)** | 0.030 / **`-0.002`** | **2.23% / 1.63%** | 0.267 / **`-0.237`** |
| `radbin` | 6.86% | 5,150 | 4.9% / 35.2% | 0.361 / **0.328** | 3,985 / 3,709 / **3,785 (`6.52%`)** | 0.054 / 0.028 | **3.64% / 2.66%** | 0.097 / **`-0.043`** |
| `lnk` | 6.86% | 6,993 | 5.4% / 28.9% | 0.361 / **0.340** | 4,930 / 5,042 / **5,071 (`7.06%`)** | 0.067 / 0.034 | **3.64% / 2.66%** | 0.130 / **`-0.063`** |
| `raddbg` | 4.14% | 18,961 | 3.1% / 28.4% | 0.249 / **0.227** | 13,263 / 11,912 / **11,687 (`3.65%`)** | 0.307 / 0.164 | **3.74% / 2.74%** | 0.299 / **`+0.008`** (`-0.102` at `35c`) |
| `dense_punct` | **99.19%** | 152 | 0.0% / 100.0% | 0.068 / 0.000 | 10,609 / 2 / 13 (`0.12%`) | 0.0001 / **`-0.009`** | 0.03% / 0.02% | 0.0003 / **`-0.0002`** (`-0.009` insns) |
| `mixed_density` | 37.51% | 7,434 | 24.3% / 59.6% | 0.955 / **0.865** | 9,189 / 10,951 / **2,274 (`9.28%`)** | 0.015 / 0.001 | **2.44% / 1.79%** | 0.058 / **`-0.043`** |

### 3.4 Experiment 2: 16-Bit Span Overflows, Offset-Retaining Tokens, and Live Read/Write Traffic Balance ([summary_exp2_spans_traffic.tsv](summary_exp2_spans_traffic.tsv))

| Workload | `out16_entry` (`diff_file` / `same_file>64K`) | Tile Single-Base Fails (`>64K` Splits) | Tile Spans (Meta KiB) | Split-Op Rewinds | Kept Raw Offsets After `INTERN` (`%`) | Stock Live Wr MB | **Exp 2A Live Wr MB (`Δ`)** | Stock / Exp 2A `INTERN` Rd MB | Exp 2B Live Wr MB | Live Punct/Spell Consumer Hits (`dec_blk_p` / `float` / `pp_sp` / `pp_ch` / `pp_ln` / `spell`) |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|---|
| `sqlite3` | 1,366 (1,438 / 113) | 11,523 (33) | 897 (7.0) | 695 | 373,089 (**55.56%**) | 3.881 | **4.037 (`+4.02%`)** | 1.234 / **1.351** | 3.816 | `8,422 / 89 / 7 / 0 / 40 / 7,087` |
| `shell` | 633 (763 / 79) | 1,375 (3) | 709 (5.5) | 107 | 92,596 (**56.56%**) | 0.939 | **0.988 (`+5.17%`)** | 0.294 / **0.333** | 0.933 | `1,642 / 18 / 398 / 72 / 3 / 1,681` |
| `lua33` | 417 (543 / 0) | 0 (0) | 985 (7.7) | 68 | 79,045 (**52.57%**) | 0.887 | **0.910 (`+2.63%`)** | 0.287 / **0.309** | 0.859 | `139 / 7 / 180 / 0 / 129 / 896` |
| `musl1336` | 2,092 (2,254 / 0) | 485 (2) | 11,596 (90.6) | 268 | 400,746 (**51.94%**) | 4.621 | **4.748 (`+2.74%`)** | 1.931 / 1.662 | 4.295 | `87,210 / 3,658 / 0 / 0 / 0 / 8,535` |
| `radbin` | 12,687 (13,765 / 274) | 1,175 (7) | 1,599 (12.5) | 211 | 298,704 (**52.89%**) | 3.326 | **3.403 (`+2.31%`)** | 1.084 / **1.144** | 3.289 | `800 / 241 / 1,353 / 7 / 807 / 3,806` |
| `lnk` | 16,919 (18,088 / 274) | 3,479 (10) | 1,598 (12.5) | 310 | 381,781 (**53.24%**) | 4.213 | **4.317 (`+2.48%`)** | 1.362 / **1.448** | 4.161 | `902 / 244 / 1,874 / 5 / 1,239 / 4,105` |
| `raddbg` | 23,507 (27,349 / 279) | **162,588** (192) | 2,790 (21.8) | 779 | 1,647,108 (**57.19%**) | 16.466 | **17.310 (`+5.12%`)** | 5.388 / **5.789** | **16.967** | `19,977 / 1,562 / 4,288 / 243 / 1,501 / 107,110` |
| `dense_punct` | 10 (10 / 0) | 0 (0) | 20 (0.2) | 204 | 387,473 (**63.22%**) | 3.354 | **3.678 (`+9.67%`)** | 0.902 / **1.226** | 3.150 | `0 / 0 / 0 / 0 / 0 / 0` |
| `mixed_density` | 10 (10 / 0) | 14,786 (18) | 35 (0.3) | 346 | 270,159 (**60.17%**) | 2.511 | **2.694 (`+7.29%`)** | 0.715 / **0.898** | 2.441 | `0 / 0 / 0 / 0 / 0 / 0` |

*Note on `out16_entry` columns:* `out16_entry` counts strict unsigned 16-bit overflow/underflow relative to `wf_lex_tile_core`'s entry `pos` (`last_start < entry_pos || last_start - entry_pos > 65535`). `diff_file` counts all emissions whose `cur_src_start != entry_src_start` (slightly exceeding `out16_entry` when an `#include` file's linear arena offset happens to land within `+64 KiB` of `entry_pos`, while still breaking single-file base identity); `same_file>64K` counts overflows while still in the same file. *Legend for last column:* `dec_blk_p` = punctuator slots read in `wf_intern_decimal_block`; `float` = `wf_fixup_float_at_cold` hits; `pp_sp` = `wf_pp_space_flag_at`/`_str_` punctuator hits; `pp_ch` = `#5448` `wf_pp_spell_char_src_cold` preceding-punctuator reads; `pp_ln` = `wf_pp_resolve_inv_soff` + `wf_pp_phase2_case_e_cold` punctuator `__LINE__` anchors; `spell` = `#5448` `wf_restore_spelled_ints_range` tokens decoded from raw source offset.

---

## Part 4: Bottom-Up Zen 5 Reconciliation with Published 9700X Records & Remaining 9700X Gate

All Zen 5 hardware cycle and IBS0 rows below come directly from previously published Ryzen 7 9700X (`benchpress`, CPU 2) records (`100.00%` PMC running share, zero throttle):

| Metric (9700X Zen 5 Published Records) | `sqlite3.c` | `raddbg_main.c` | Published Source |
|---|---:|---:|---|
| Combined `LEX + INTERN + PP` warm cycles | `18.077 M` (`9.475 + 3.626 + 4.976`) | `68.472 M` (`25.842 + 20.330 + 22.300`) | [`wavefront-4961-ceiling-review-2026-12-17/stages`](../wavefront-4961-ceiling-review-2026-12-17/stages) |
| `#5221` Decision Target (`>= 10%` of `LEX+INTERN+PP`) | **`>= 1.81 M` cyc** | **`>= 6.85 M` cyc** | `#5221` issue body |
| `wf_lex_tile_core` total (`cycles:u` / zero-skid `IBS0`) | `3.845 M` / `3.161 M` | `11.721 M` / `11.687 M` | [`wavefront-5483-v35a-lex-census-2026-12-18/summary_part1_pc_exact.txt`](../wavefront-5483-v35a-lex-census-2026-12-18/summary_part1_pc_exact.txt) |
| Entire `comp_store_5221` region (`VPCOMPRESSB` + `VPERMB` + all 4 stores, zero-skid `IBS0`) | **`0.535 M`** (`1.131 M` w/ skid) | **`2.470 M`** (`5.217 M` w/ `2.1×` skid) | [`wavefront-5483-v35a-lex-census-2026-12-18`](../wavefront-5483-v35a-lex-census-2026-12-18) |
| **`kB1_stock` vs `kB2_tokmask`** (deleting **ALL compression + ALL 4 64B stores**!) | `5.825 M -> 5.668 M` (**`0.157 M`**, `0.86%` of FE) | `14.241 M -> 12.654 M` (**`1.587 M`**, `2.32%` of FE) | [`wavefront-5483-v35a-lex-census-2026-12-18/summary_part3_microbench.tsv`](../wavefront-5483-v35a-lex-census-2026-12-18/summary_part3_microbench.tsv) |
| **`kB3_compact_vpermt`** (Exp 2B `sp_v` + block base, **before** any `INTERN` decode!) | `6.266 M` (**`+7.6%` SLOWER** than `kB1_stock`) | `15.118 M` (**`+6.2%` SLOWER** than `kB1_stock`) | [`wavefront-5483-v35a-lex-census-2026-12-18/summary_part3_microbench.tsv`](../wavefront-5483-v35a-lex-census-2026-12-18/summary_part3_microbench.tsv) |
| **Exp 1 optimistic ceiling** (`1.0c/skip`, `0` bmiss; current `main` `9bd9f8e99`) | **`<= 0.045 M`** (`0.25%` of FE) | **`<= 0.307 M`** (`0.45%` of FE) | This census (`summary_exp1_branch.tsv`) |
| **Exp 1 realistic `2-ins` ceiling** (`3.5` IPC, `0` bmiss; current `main`) | **`<= 0.015 M`** (`0.08%` of FE) | **`<= 0.164 M`** (`0.24%` of FE) | This census (`summary_exp1_branch.tsv`) |
| **Exp 2A (`uint16_t` side stream)** live write delta (`LEX + INTERN`) | **`+4.02%` MORE writes** (`+156.1 kB`) + **`+9.5%` MORE `INTERN` reads** | **`+5.12%` MORE writes** (`+843.8 kB`) + **`+7.4%` MORE `INTERN` reads** | This census (`summary_exp2_spans_traffic.tsv`) |

### Optional Remaining 9700X-Only Hardware Gate (Not Executed Here)
Per Comment 3 and Comment 4, the sole hardware PMC not yet directly recorded on `benchpress` (Ryzen 7 9700X) is `de_dis_dispatch_token_stalls1.store_queue_rsrc_stall` (`r4ae`) isolated to `WF_STG_LEX`. Because `#5483`'s `kB1_stock` vs `kB2_tokmask` already proved on the same 9700X that deleting **all 4 64B stores and all compression** frees at most `0.157 M` (`sqlite3`) / `1.587 M` (`raddbg`), even a nonzero STQ stall share cannot rescue Experiment 1 or Experiment 2. If a session still wishes to confirm `r4ae` on `benchpress` under `exclusive.sh`, run (using `buster-wf --perf-stages` with event `r4ae` swapped into Pass 3, or `perf stat -e cycles:u,instructions:u,r4ae:u,r229:u` on `wf_lex_tile_core` via `kB1_stock` vs `kB2_tokmask`):

```sh
EXCLUSIVE_OWNER=<owner> EXCLUSIVE_TITLE="Wavefront #5221 LEX store_queue_rsrc_stall check" \
  EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/5221 \
  ~/buster-fast-bench/exclusive.sh taskset -c 2 \
  perf stat -e cycles:u,instructions:u,r4ae:u,r229:u -- ./v35a_lex_microbench sqlite3.c kB1_stock 160 0
```

---

## Part 5: Reproduction

From a checkout of `buster14a/buster` at `9bd9f8e9945c72db6929cae1dd58139028408736` on any Linux x86-64 AVX-512 host (with the pinned `buster-corpus`, `lua-5.4.8`, and `tools/ci/fetch-raddebugger.sh` checkout):

```sh
set -euo pipefail
RECORD="$PWD" # path to this measurement record
sha256sum -c "$RECORD/SHA256SUMS"

WORK=/tmp/repro-5221
rm -rf "$WORK" && mkdir -p "$WORK/stock_src" "$WORK/inputs"
git -C "$BUSTER" archive 9bd9f8e9945c72db6929cae1dd58139028408736 \
    'src/buster/compiler/c_wavefront*' src/buster/compiler/host_isa.h src/buster/base.h \
    'tools/wavefront/wf_cc*' 'tools/wavefront/wf_cli*' tools/wavefront/wf_manifest.c \
    | tar -xf - -C "$WORK/stock_src"
cp -a "$WORK/stock_src" "$WORK/probe_src"
(cd "$WORK/probe_src" && patch -p1 < "$RECORD/patches/probe_5221.patch")

clang -O3 -march=native -fno-strict-aliasing -fno-stack-protector -Wall -Wextra -Werror -static \
    -Wl,--wrap=__register_frame_info -Wl,--wrap=__deregister_frame_info -Wl,-e,wf_cc_start \
    -I"$WORK/stock_src/src" "$WORK/stock_src/tools/wavefront/wf_cc.c" -o "$WORK/stock-native"
clang -O3 -march=native -fno-strict-aliasing -fno-stack-protector -Wall -Wextra -Werror -static \
    -Wl,--wrap=__register_frame_info -Wl,--wrap=__deregister_frame_info -Wl,-e,wf_cc_start \
    -I"$WORK/probe_src/src" "$WORK/probe_src/tools/wavefront/wf_cc.c" -o "$WORK/probe-native"

clang -std=c17 -O2 -Wall -Wextra -Werror "$RECORD/scripts/gen_dense_fixtures.c" -o "$WORK/gen_dense_fixtures"
"$WORK/gen_dense_fixtures" "$WORK/inputs/dense_punct.c" "$WORK/inputs/mixed_density.c"
bash "$BUSTER/tools/ci/fetch-raddebugger.sh" "$WORK/inputs/raddebugger"
mkdir -p "$WORK/inputs/raddebugger/build"

bash "$RECORD/scripts/run_census.sh" "$WORK"
clang -std=c17 -O2 -Wall -Wextra -Werror "$RECORD/scripts/analyze_census.c" -lm -o "$WORK/analyze_census"
"$WORK/analyze_census" "$WORK/raw_counts.txt" "$WORK"
```

### Licensing & Provenance
The observation patch ([patches/probe_5221.patch](patches/probe_5221.patch)) contains context from `buster14a/buster` (`9bd9f8e9945c72db6929cae1dd58139028408736`), copyright 2026 David Gonzalez Martin, under `Apache-2.0 WITH LLVM-exception`. The added probe header and C analysis/generator tools use the same license. No binaries or corpus sources are included.

---
Agent session: 693425c5-841b-467e-95ed-d2368d98a311 (Google Antigravity conversation ID; no share URL is exposed)
Model: Google / Gemini Neon (XHigh)
