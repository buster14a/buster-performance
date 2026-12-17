# Wavefront 0C Single-Thread Censuses (`#5313`, `#5215`+`#5220`, `#5270`, `#5274`)

Four measurement-only single-thread censuses run on `benchpress` (AMD Ryzen 7 9700X, CPU 2, under `~/buster-fast-bench/exclusive.sh` per run) against clean `buster` `main` commit [`bbaa943bf05dca3a8f22c621fcd3e82b39dbc44d`](https://github.com/buster14a/buster/commit/bbaa943bf05dca3a8f22c621fcd3e82b39dbc44d) built with Clang 23.1.4 (`-O3 -march=znver5`). Zero production changes were made to `buster14a/buster`; every probe and runtime arm was verified **100% SHA-256 byte-identical** to stock `main` across all compiled object files (including all 1,374 `.o` files across the 7 corpora in Sub-Census 4D and Pass 1 + Pass 2 forced stream expansion in Sub-Census 4C).

## Executive GO / NO-GO Verdicts

| Sub-Census | Issue(s) | Measured Ceiling (Stock Release `bbaa943b`) | Verdict | Exact Next Action / Finding |
|---|---|---|---|---|
| **4A** | [`#5313`](https://github.com/buster14a/buster/issues/5313) (vs `#5238`, `#5223`, `#5304`) | `memmove`: `4.97 M` cyc (`3.06%`, `22.01 MB`, `123,675` calls) on `raddbg`; `0.87 M` (`1.94%`) on `radbin`; `1.04 M` (`1.81%`) on `lnk`; `0.30 M` (`0.68%`) on `sqlite3` | **GO — re-prioritize by cycles, not bytes** | **#1 on `raddbg` (`24.62%` / `1.22 M` cyc) is 38,873 tiny 3–4 B copies in `wf_init_flat_2d_struct_array_cold` + `wf_init_flat_struct_array_avx512` (`0.69%` of bytes!)** — trivially inlineable. `#5223`/`#5304` (`wf_inl_store_body` + `try_defer`) is `19.9%` (`0.99 M`) on `raddbg`, `38.6%` (`0.34 M`) on `radbin`, `40.3%` (`0.42 M`) on `lnk`. PP tiny copies (`6–11 B` avg) are `15.7%` (`0.78 M`) on `raddbg`, **`49.1%` (`0.43 M`) on `radbin`**, **`43.5%` (`0.45 M`) on `lnk`**. `#5238` (`wf_build_elf`) is only **`14.3%` (`0.71 M`) on `raddbg`** (half of `STAGE_ELF_WRITE`'s `~1.31 M`; non-`memmove` `wf_build_elf` is only `0.54 M`) and `1.9%–3.3%` on `radbin`/`lnk`. `wf_grow_*` reallocs add `13.7%` (`0.68 M`) on `raddbg` (`0%` on `radbin`/`lnk`). |
| **4B** | [`#5215`](https://github.com/buster14a/buster/issues/5215) + [`#5220`](https://github.com/buster14a/buster/issues/5220) | Stock `T1M` (`wf_intern_batch_t1_2w` + `resolve` + `24_entry`): `14.34 M` cyc on `raddbg` (`#5322` proved `+4.58 M` cold Zydis `T1M` slice) | **`#5215` control (`2 MiB` `shift=15`, dedup OFF): GO as new baseline**<br>**`#5220` dedup: CATEGORICAL NO-GO** | **New control baseline: `2 MiB` unity `T1M` (`shift=15`, dedup OFF)** beats `4 MiB` (`shift=16`) in **9/9 (corpus × placement)** after-itself `wf_bench --pair` cells: `raddbg` **`-1.94%`** (`-0.67 ms`, `-2.16 M` u+k cyc), `radbin` **`-1.59%`** (`-0.15 ms`, `-1.51 M` cyc), `lnk` **`-1.50%`** (`-0.18 ms`, `-0.89 M` cyc), `sqlite3` `0.00%` untouched, saving `-2,048 KiB` `AnonHugePages` with `0` grows (caveat: `raddbg` reaches `44,467 / 45,875` = `96.9%` of 70% grow limit; check 75% threshold in any PR). **`#5220` within-block dedup regresses EVERY corpus in ALL 12/12 cells** (`+2.33%` `raddbg`, `+1.73%` `radbin`, `+1.72%` `lnk`, **`+1.81%` `sqlite3`**; `INTERN` `+17%` to `+26%` slower) despite detecting `35%–62%` repeats and cutting `SWPF MAB` by `72%–90%` (`L2D` misses did not drop; `+10.2 M` insns & `+101 K` bmiss on `raddbg`). |
| **4C** | [`#5270`](https://github.com/buster14a/buster/issues/5270) | `wf_pp_compile_tmpl_complex_cold`: **`7.58%` (`2.99 M` cyc)** on `lua33`, `3.46%` (`1.55 M`) on `radbin`, `2.78%` (`1.60 M`) on `lnk`, `1.91%` (`3.10 M`) on `raddbg`, `1.08%` (`0.47 M`) on `sqlite3`, `0.33%` (`0.38 M`) on `musl1336` | **Cand. A (lazy 2nd-use): HARD NO-GO**<br>**Cand. B (AVX-512 param scan): NO-GO alone (`8–12%`)**<br>**Cand. C (`NESTED_FUNC` fast composition + `pdep` cache): GO** | **Cand. A fails `1-shot_share > s/C` by `5×–21×` on all 4 corpora**: `U=1` is only `9.7%–20.8%` of `compile_tsc`, while matched direct stream expansion `s/C` is **`1.034` (`lua33`), `1.430` (`raddbg`), `0.966` (`sqlite3`), `2.004` (`musl1336`)**. **Cand. B** averages `1.00` ZMM iter/scan (`3.8%–11.9%` of `compile_tsc`, `<=0.36 M` cyc on Lua). **True prize (`57%–94%` of `compile_tsc`; `94.2%` / `~2.82 M` on Lua, `78.7%` / `~2.44 M` on `raddbg`)** is `NESTED_FUNC` symbolic template composition (plus `12.6%` Lua `cm=3` bailouts on `op_arith*` and `cc=7–9` redundant `__MATHCALL*` recompiles on `sqlite3`/`raddbg`). |
| **4D** | [`#5274`](https://github.com/buster14a/buster/issues/5274) | `wf_emit_call_full_cold` + `scan_args_slow` + `expr_call_slow`: **`4.40 M` cyc (`2.71%`)** on `raddbg`, `1.41 M` (`2.45%`) on `lnk`, `0.57 M` (`1.27%`) on `radbin`, `0.23 M` (`0.53%`) on `sqlite3`, `0.17 M` (`1.14%`) on `shell`, `<0.20%` on `lua33`/`musl1336` | **GO — direct GP + `<=16B` struct + SSE warm lane with non-leaf args (skip `_Bool`, indirect, variadic)** | Existing `slow_lane2` already handles all-leaf struct/FP calls (`2,663` on `raddbg`), but **`87.9%` (`11,446 / 13,019`) of `full_cold` escapes have `>=1` non-leaf arg** (`6,156` have 1; `4,007` have 2). A direct `<=6` GP + `<=16B` struct lane supporting non-leaf args covers **`53.3%`** of `raddbg`, **`52.0%`** of `lnk`, **`42.4%`** of `radbin`; adding SSE args/ret raises coverage to **`66.5%` on `raddbg` (`8,662 / 13,019`)**, `56.5%` on `lua33`, `53.4%` on `musl1336`, and removes `>70%` of `wf_call_scan_args_slow_cold`. `_Bool` adds only `1` call on `raddbg` (`+0.0%`). Bounded prize: `~1.5–2.2 M` cyc on `raddbg`, `~0.5–0.7 M` on `lnk`. |

---

## Provenance & Verification

Full machine, toolchain, and binary hashes are in [`provenance.txt`](provenance.txt). Key facts:

- **Host:** `benchpress` — AMD Ryzen 7 9700X (8-Core, SMT=1, CPU 2 pinned via `taskset -c 2` / `wf_bench --cpu 2`, governor `performance`, boost `1`, THP `always`, defrag `madvise`, Linux `6.18.50-2-lts`, 62 GiB RAM).
- **Toolchain:** Clang 23.1.4 (`7a941dfb2877a0b8cf30323fefa85ad019e0b0f5`), `-O3 -march=znver5 -fno-strict-aliasing -Wall -Wextra -Werror`.
- **Base commit:** `buster14a/buster` `main` @ `bbaa943bf05dca3a8f22c621fcd3e82b39dbc44d` (zero edits to production repo; all experiments ran in disposable copies under `~/buster-fast-bench/0c-censuses-agy/`).
- **Locking & load hygiene:** Every individual build/bench/perf run acquired and released `~/buster-fast-bench/exclusive.sh` per run with pre/post `/proc/loadavg` and top-5 `ps` recorded in `raw/`.
- **Bit-identity verification:**
  - Stock `buster-wf-cc` vs `buster-wf-cc-g` `.text` SHA-256 identical (`b0971bbf8cb665389a644689e6e514a7c11b23e08969c2ee90a73795c16805ba`, see [`raw/4a/text_identity.txt`](raw/4a/text_identity.txt)).
  - 4A `buster-wf-cc-mm`: 4/4 corpora SHA-256 byte-identical (`raddbg`, `radbin`, `lnk`, `sqlite3`).
  - 4B `buster-wf-cc-4b-p0` & `buster-wf-cc-4b-stats`: 4/4 arms × 4/4 corpora SHA-256 byte-identical.
  - 4C `buster-wf-census4c`: Pass 1 and Pass 2 (forced direct stream expansion on top-level 1-shots) 100% SHA-256 byte-identical on `sqlite3`, `raddbg`, `lua33` (33/33), and `musl1336` (1,336/1,336).
  - 4D `buster-wf-census4d`: 100% SHA-256 byte-identical across all 7 corpora (1,374/1,374 `.o` files).

### Stock Release 7-Corpus Reference (`summary_stock_7corpus_cycles.tsv`)

Measured on stock Release `buster-wf-cc` (`perf stat -r 10` + flat `perf record -e cycles:u -c 25013`):

| Corpus | `cycles:u` | `cycles:k` | `insns:u` | Wall (ms) | `memmove` | `wf_pp_compile_tmpl_complex_cold` | `wf_emit_call_full_cold` | `wf_expr_call_slow_cold` | `wf_intern_batch_t1_2w` |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| `raddbg` | `162.38 M` | `25.27 M` | `491.92 M` | `35.01` | `3.06%` (`4.97 M`) | `1.91%` (`3.10 M`) | `1.64%` (`2.66 M`) | `0.81%` (`1.32 M`) | `4.27%` (`6.93 M`) |
| `radbin` | `44.87 M` | `9.01 M` | `130.74 M` | `9.75` | `1.94%` (`0.87 M`) | `3.46%` (`1.55 M`) | `0.89%` (`0.40 M`) | `0.38%` (`0.17 M`) | `2.19%` (`0.98 M`) |
| `lnk` | `57.67 M` | `9.74 M` | `157.14 M` | `12.25` | `1.81%` (`1.04 M`) | `2.78%` (`1.60 M`) | `1.84%` (`1.06 M`) | `0.61%` (`0.35 M`) | `2.13%` (`1.23 M`) |
| `sqlite3` | `43.44 M` | `3.39 M` | `97.16 M` | `8.40` | `0.68%` (`0.30 M`) | `1.08%` (`0.47 M`) | `0.53%` (`0.23 M`) | `<0.20%` | `1.74%` (`0.76 M`) |
| `shell` | `15.20 M` | `2.24 M` | `35.00 M` | `3.03` | `0.70%` (`0.11 M`) | `1.76%` (`0.27 M`) | `0.88%` (`0.13 M`) | `0.26%` (`0.04 M`) | `1.68%` (`0.26 M`) |
| `lua33` | `39.45 M` | `4.35 M` | `93.93 M` | `7.69` | `2.46%` (`0.97 M`) | **`7.58%` (`2.99 M`)** | `<0.20%` | `<0.20%` | `0.62%` (`0.25 M`) |
| `musl1336` | `114.08 M` | `28.62 M` | `301.53 M` | `26.07` | `5.49%` (`6.26 M`) | `0.33%` (`0.38 M`) | `<0.20%` | `<0.20%` | `0.61%` (`0.70 M`) |

*(Entries marked `<0.20%` were below the top-65 symbol cutoff in flat `perf report`. `raddbg` also shows `wf_call_scan_args_slow_cold` at `0.26%` / `0.42 M` cyc.)*

---

## Sub-Census 4A — `#5313` Out-of-Line `memmove` Attribution

### Methodology Note (AMD Zen 5 LBR vs DWARF Callee-Order)

On AMD Zen 5 (`benchpress`), `perf record -e cycles:u --call-graph lbr` fails at the PMU (`PMU Hardware or event type doesn't support branch stack sampling`; recorded in [`raw/4a/lbr_raddbg.txt`](raw/4a/lbr_raddbg.txt)). Because `buster-wf-cc` and `buster-wf-cc-g` produce **bit-identical `.text` sections** (`b0971bbf...`, VA `0x402000`), we collected `--call-graph dwarf,8192 -c 25013` on `buster-wf-cc-g` across 20–35 reps per unity unit and extracted 100% of direct callers of `memmove` (a leaf function whose return address sits at `(%rsp)`) via `perf report --no-children -S memmove,memcpy -g graph,0.001,callee` and `perf script -F period,ip,sym` (`scripts/parse_memmove_cg.py`). Byte and call counts came from applying Claude's `mm.patch` return-address counter (`scripts/mm.patch`) on `buster-wf-cc-mm`.

### Category Rollup by Cycles (`summary_4a_categories.tsv`)

| Category | `raddbg` `% mm cyc` (`M cyc`) | `radbin` `% mm cyc` (`M cyc`) | `lnk` `% mm cyc` (`M cyc`) | Target Issue(s) |
|---|---:|---:|---:|---|
| **Global flat-struct initializers** (`wf_init_flat_2d_struct_array_cold` + `avx512` + `raw_bytes`) | **`26.06%` (`1.295 M`)** | `0.00%` (`0.000 M`) | `0.00%` (`0.000 M`) | New finding (`c_wavefront_lower.c:10911,11499,11507`) |
| **Deferred inline/lazy body store** (`wf_inl_store_body` + `try_defer_inline_lazy_cold`) | **`19.92%` (`0.990 M`)** | **`38.60%` (`0.336 M`)** | **`40.31%` (`0.421 M`)** | `#5223` / `#5304` |
| **Preprocessor tiny copies** (`stringify_soa`, `exec_tmpl_slow`, `expand_stream`, `spell_tok`, `compile_tmpl*`, `copy_spliced`, `hs_union_two`) | `15.67%` (`0.779 M`) | **`49.06%` (`0.427 M`)** | **`43.48%` (`0.454 M`)** | PP small-copy inlining |
| **ELF emission (`wf_build_elf`)** | `14.28%` (`0.710 M`) | `1.90%` (`0.017 M`) | `3.34%` (`0.035 M`) | `#5238` (`ELF_WRITE`) |
| **Table growth reallocs (`wf_grow_*_cold`)** | `13.72%` (`0.682 M`) | `0.00%` (`0.000 M`) | `0.00%` (`0.000 M`) | Unity initial capacity sizing |
| **Lazy tile slice (`wf_lazy_prepare_tile_slice_cold`)** | `4.21%` (`0.209 M`) | `2.22%` (`0.019 M`) | `5.52%` (`0.058 M`) | `#5223` / `#5304` |
| **Tile carry-forward (`wf_compile_memory`)** | `3.65%` (`0.181 M`) | `1.27%` (`0.011 M`) | `0.84%` (`0.009 M`) | `#5223` / tile boundary |
| **Other** | `1.60%` (`0.080 M`) | `6.96%` (`0.061 M`) | `6.52%` (`0.068 M`) | Misc |

### Top Direct Callers on `raddbg_main.c` (`22.014 MB`, `123,675` calls, `4.969 M` flat `memmove` cyc; `1,807` DWARF samples)

| Caller | `% mm cyc` | Scaled `M cyc` | Calls (`%`) | Bytes (`%`) | Avg B/call |
|---|---:|---:|---:|---:|---:|
| `wf_inl_store_body` | `19.20%` | `0.954` | `6,402` (`5.18%`) | `7,958,680` (`36.15%`) | `1,243.2` |
| `wf_init_flat_2d_struct_array_cold` | **`17.04%`** | **`0.847`** | **`27,014` (`21.84%`)** | `116,406` (`0.53%`) | **`4.3`** |
| `wf_build_elf` | `14.28%` | `0.710` | `3,918` (`3.17%`) | `2,211,079` (`10.04%`) | `564.3` |
| `wf_grow_ident_tables_cold` | `7.69%` | `0.382` | `11` (`0.01%`) | `1,585,152` (`7.20%`) | `144,104.7` |
| `wf_init_flat_struct_array_avx512` | **`7.58%`** | **`0.377`** | **`11,859` (`9.59%`)** | `35,577` (`0.16%`) | **`3.0`** |
| `wf_pp_stringify_soa_cold` | `7.36%` | `0.366` | `5,963` (`4.82%`) | `37,484` (`0.17%`) | `6.3` |
| `wf_lazy_prepare_tile_slice_cold` | `4.21%` | `0.209` | `3,456` (`2.79%`) | `153,905` (`0.70%`) | `44.5` |
| `wf_pp_exec_tmpl_slow_cold` | `3.87%` | `0.192` | `8,920` (`7.21%`) | `79,888` (`0.36%`) | `9.0` |
| `wf_compile_memory` | `3.65%` | `0.181` | `130` (`0.11%`) | `3,386,420` (`15.38%`) | `26,049.4` |
| `wf_pp_expand_stream_cold` | `1.66%` | `0.082` | `6,722` (`5.44%`) | `666,224` (`3.03%`) | `99.1` |
| `wf_store_raw_bytes_scalar_array`\* | `1.44%` | `0.072` | `6` (`0.00%`) | `1,267,972` (`5.76%`) | `211,328.7` |

*\*`wf_store_raw_bytes_scalar_array` is inlined into `wf_lower_global_decl` in the non-`-g` `mm` binary (`6` calls, `1.268 MB`); `-g` DWARF inline attribution resolves it to `wf_store_raw_bytes_scalar_array`.*

**Key settling conclusions for `#5313` vs `#5238` vs `#5223`/`#5304`:**
1. **Bytes alone misled by `>30×` on `raddbg`**: `wf_init_flat_2d_struct_array_cold` (`c_wavefront_lower.c:11499,11507`) and `wf_init_flat_struct_array_avx512` (`c_wavefront_lower.c:10911`) account for only **`0.69%` of copied bytes** (`152 KB`), yet execute **`38,873` out-of-line `memmove` calls of `3–4 B` each**, burning **`24.62%` (`~1.22 M` cycles)** of all `raddbg` `memmove` cycles — the **#1 single cycle bucket**, trivially eliminable with inline `<=8 B` stores.
2. **`#5238` (`ELF_WRITE`) vs `#5223`/`#5304`**: On `raddbg`, `wf_build_elf`'s `memmove` is `0.71 M` cyc (`14.3%`) and `wf_build_elf`'s own body is `0.54 M` cyc (sum `1.25 M`, accounting for all of `STAGE_ELF_WRITE`'s `~1.31 M`, proving **>55% of `STAGE_ELF_WRITE` is bulk buffer `memmove`**, not symtab/reloc packing!). On `radbin` and `lnk`, `wf_build_elf` is only `0.017 M` (`1.9%`) and `0.035 M` (`3.3%`). Meanwhile `#5223`/`#5304` (`wf_inl_store_body`) is `0.99 M` (`19.9%`) on `raddbg` and **`12–20×` larger than `wf_build_elf`** on `radbin` (`0.34 M`, `38.6%`) and `lnk` (`0.42 M`, `40.3%`).
3. **Preprocessor tiny copies (`6–11 B` avg)** in `wf_pp_stringify_soa_cold`, `wf_pp_exec_tmpl_slow_cold`, `wf_pp_spell_tok_cold`, `wf_pp_expand_stream_cold` are the **#1 bucket on `radbin` (`49.1%`, `0.43 M`) and `lnk` (`43.5%`, `0.45 M`)**, and `#3` on `raddbg` (`15.7%`, `0.78 M`).
4. **`wf_grow_*_cold` table reallocs** (`~4.01 MB`, `13.7%` / `0.68 M` cyc) occur ONLY on `raddbg` (`0%` on `radbin`/`lnk`) because unity initial capacities fit `radbin`/`lnk` and overflow on `raddbg`.

---

## Sub-Census 4B — `#5215` + `#5220` 2×2 `T1M` Runtime Control

### Experimental Design (Zero Code-Placement Shift Between Arms)

- Single binary per placement (`buster-wf-cc-4b-p{0,1040,2096}`) with runtime CLI toggles `--t1m-unity-shift {16|15}` (`4 MiB` vs `2 MiB` unity `T1M`) and `--t1m-dedup {0|1}` (`#5220` within-block AVX-512 `vpconflictd` repeat dedup over register-resident `vb[0..5]` with exact 32B `_mm256_cmpeq_epi64_mask` verification and **100% bit-exact miss & promotion order preservation**).
- Verified 3 genuine intra-page code placements (`mod 4096`) in `raw/4b/nm_4b_p*.txt`:
  - `p0`: `wf_intern_batch_t1_2w` @ `0x461e40` (`+0x000`), `dedup` @ `0x462340`
  - `p1040`: `wf_intern_batch_t1_2w` @ `0x462280` (**`+1088 B`**), `dedup` @ `0x462780`
  - `p2096`: `wf_intern_batch_t1_2w` @ `0x462680` (**`+2112 B`**), `dedup` @ `0x462b80`
- Measured via after-itself `wf_bench --pair --reps 15/21 --repeat 2` (`#5266`) across all 3 placements, cold `perf stat -r 10` (core + faults + Zen 5 `L2D` `r00f864`/`r000864` & `SWPF` `r000152`/`r000252`), warm `--perf-stages 5` (with `--unity` on RAD), and exact table/THP accounting (`smaps_rollup` `AnonHugePages`).

### Complete 2×2 Results (`summary_4b_t1m_2x2.tsv`)

| Corpus | Arm (`T1M`, dedup) | Slab / `AnonHuge` | Grows / Evict / InitMiss | Leaders / RepHits / FalseCol | Cold `cycles:u` / `cycles:k` | Warm `INTERN` cyc (`insns`, `bmiss`, `L2Dmiss`, `SWPF_MAB`) | `wf_bench --pair` after-itself (`p0` / `p1040` / `p2096`) | **Med3 Self Ratio** |
|---|---|---:|---:|---:|---:|---|---:|---:|
| **`raddbg`** | `4 MiB`, OFF | `6.0M` / `51.2M` | `0` / `1,858` / `40,877` | — | `161.71M` / `25.56M` | `20.59M` (`64.99M`, `117K`, `118.4K`, `45.7K`) | `34.69 / 34.63 / 34.64 ms` | `1.0000` |
| **`raddbg`** | **`2 MiB`, OFF** | **`4.0M` / `49.2M`** | `0` / `6,228` / `45,042` | — | **`160.44M` / `24.67M`** | **`20.50M`** (`65.96M`, `140K`, `187.8K`, `44.5K`) | **`33.98 / 33.97 / 33.96 ms`** | **`0.9806` (`-1.94%`)** |
| **`raddbg`** | `4 MiB`, ON | `6.0M` / `51.2M` | `0` / `1,858` / `40,877` | `242K` / `380K` / `36` | `166.74M` / `24.95M` | `25.85M` (`75.16M`, `218K`, `121.2K`, **`12.6K`**) | `35.43 / 35.44 / 35.46 ms` | `1.0233` (`+2.33%`) |
| **`raddbg`** | `2 MiB`, ON | `4.0M` / `49.2M` | `0` / `6,228` / `45,042` | `242K` / `379K` / `51` | `165.28M` / `24.54M` | `26.56M` (`76.16M`, `236K`, `187.0K`, **`12.5K`**) | `35.07 / 35.09 / 35.04 ms` | `1.0116` (`+1.16%`) |
| **`radbin`** | `4 MiB`, OFF | `6.0M` / `26.6M` | `0` / `193` / `17,813` | — | `44.56M` / `8.97M` | `4.59M` (`12.96M`, `43K`, `47.2K`, `16.6K`) | `9.62 / 9.61 / 9.62 ms` | `1.0000` |
| **`radbin`** | **`2 MiB`, OFF** | **`4.0M` / `24.6M`** | `0` / `683` / `18,257` | — | **`44.05M` / `7.98M`** | `4.80M` (`13.05M`, `49K`, `49.3K`, `16.0K`) | **`9.47 / 9.46 / 9.47 ms`** | **`0.9841` (`-1.59%`)** |
| **`radbin`** | `4 MiB`, ON | `6.0M` / `26.6M` | `0` / `193` / `17,813` | `40.1K` / `23.1K` / `11` | `45.04M` / `8.55M` | `5.62M` (`14.19M`, `66K`, `45.7K`, **`4.4K`**) | `9.78 / 9.80 / 9.79 ms` | `1.0173` (`+1.73%`) |
| **`radbin`** | `2 MiB`, ON | `4.0M` / `24.6M` | `0` / `683` / `18,257` | `40.1K` / `23.0K` / `18` | `45.00M` / `8.01M` | `5.93M` (`14.28M`, `69K`, `47.3K`, **`4.3K`**) | `9.64 / 9.66 / 9.65 ms` | `1.0028` (`+0.28%`) |
| **`lnk`** | `4 MiB`, OFF | `6.0M` / `26.6M` | `0` / `260` / `21,022` | — | `57.84M` / `9.85M` | `5.70M` (`15.82M`, `52K`, `56.5K`, `20.7K`) | `12.13 / 12.10 / 12.14 ms` | `1.0000` |
| **`lnk`** | **`2 MiB`, OFF** | **`4.0M` / `24.6M`** | `0` / `965` / `21,664` | — | **`57.68M` / `9.13M`** | `5.80M` (`15.94M`, `57K`, `57.3K`, `20.7K`) | **`11.94 / 11.94 / 11.96 ms`** | **`0.9850` (`-1.50%`)** |
| **`lnk`** | `4 MiB`, ON | `6.0M` / `26.6M` | `0` / `260` / `21,022` | `53.8K` / `30.0K` / `12` | `58.48M` / `9.46M` | `6.80M` (`17.35M`, `79K`, `54.7K`, **`5.2K`**) | `12.32 / 12.32 / 12.35 ms` | `1.0172` (`+1.72%`) |
| **`lnk`** | `2 MiB`, ON | `4.0M` / `24.6M` | `0` / `965` / `21,664` | `53.8K` / `29.8K` / `22` | `58.34M` / `8.79M` | `7.08M` (`17.48M`, `86K`, `51.3K`, **`5.3K`**) | `12.17 / 12.17 / 12.19 ms` | `1.0040` (`+0.40%`) |
| **`sqlite3`**\* | `1 MiB`, OFF | `2.0M` / `12.3M` | `0` / `371` / `7,179` | — | `43.48M` / `3.56M` | `3.65M` (`10.43M`, `33K`, `29.2K`, `10.7K`) | `8.40 / 8.39 / 8.39 ms` | `1.0000` |
| **`sqlite3`**\* | `1 MiB`, ON | `2.0M` / `12.3M` | `0` / `371` / `7,179` | `34.8K` / `16.8K` / `14` | `43.75M` / `3.16M` | `4.41M` (`11.32M`, `49K`, `29.3K`, **`1.1K`**) | `8.55 / 8.53 / 8.55 ms` | **`1.0181` (`+1.81%`)** |

*\*`sqlite3` is a non-unity small-table control (`init_shift=14`, `1 MiB` `T1M` inside a `2 MiB` hot slab); `--t1m-unity-shift` does not change `sqlite3`.*

**Key mechanistic conclusions for `#5215` and `#5220`:**
1. **Winning control baseline = `2 MiB` unity `T1M` (`shift=15`, dedup OFF).** It wins **9/9** unity corpus × placement cells (`-1.94%` `raddbg`, `-1.59%` `radbin`, `-1.50%` `lnk`), saves `-2,048 KiB` `AnonHugePages` (1 full 2 MiB THP zero-fill, cutting `cycles:k` by `-0.73 M` to `-0.99 M`), cuts `cycles:u` by `-0.16 M` to `-1.27 M`, and even cuts `raddbg` warm `INTERN BE_STAL` by `-9.25 M` slots (`55.15 M` -> `45.90 M`) despite `+69 K` warm `L2D` misses from `6,228` home evictions.
   - **Why `#5266` after-itself was essential:** In all 9 unity cells, naive `after other` showed `m2_off` at `1.0035`–`1.0079` due to THP freelist handover between 3-THP and 2-THP processes, whereas true `after itself` revealed the real `-1.35%` to `-2.05%` win (zero IQR overlap in every cell). On `sqlite3` (same 2 MiB slab in both arms), `after itself` == `after other` to `0.001`.
   - **Headroom caveat for `#5215`:** On `raddbg`, `final_used = 44,467` vs `grow_limit = 45,875` (`96.9%` of 70% load); a slightly larger unity TU (>45,875 medium idents) would trigger a `2 MiB -> 4 MiB` grow unless the grow threshold is raised (e.g., 75% = `49,152`) or verified. Any future `#5215` exact front cache MUST beat this **`2 MiB` (`shift=15`, dedup OFF)** baseline net of cache maintenance cost!
2. **`#5220` within-block dedup is a CATEGORICAL NO-GO:** Even with an exact register-only `vpconflictd` implementation preserving exact miss/promotion order (verified bit-exact `init_misses`, `home_evictions`, `probe_steps`), cutting `SWPF MAB` matches by `72%–90%` and `SWPF L1D` hits by `52%–57%` produced **zero reduction in `L2D` misses** (`118.4K -> 121.2K` on `raddbg`; `29.24K -> 29.25K` on `sqlite3`), while adding `+10.17 M` instructions (`+16.0` insns/lookup) and `+101 K` branch misses on `raddbg`, regressing all 4 corpora (`+1.72%` to `+2.33%` cold wall, `+17%` to `+26%` `INTERN` cycles).

---

## Sub-Census 4C — `#5270` 3-Way Complex-Template Census

Measured across `Lua 33`, `musl 1,336`, `sqlite3.c`, and `raddbg_main.c` (`summary_4c_complex_tmpl.tsv`), keying downstream use counts `U` by the batch template cache key `(name, def_hash)` to preserve cross-unit hits, timing complex compile `C`, first execution `E1`, and AVX-512 nested-call param-scan (`c_wavefront_pp.c:12367-12385`) via fenced `rdtsc` in Pass 1, and forcing direct stream expansion `s` (`wf_pp_phase2_case_e_cold`) on all top-level 1-shot complex macros in Pass 2 (100% SHA-256 bit-identical on both passes).

### Use Histogram `U`, Rejections, Param-Scan Cost, and Direct `s/C` Break-Even Test

| Metric | `lua33` | `musl1336` | `sqlite3` | `raddbg` |
|---|---:|---:|---:|---:|
| Stock `wf_pp_compile_tmpl_complex_cold` (`M cyc` / `%`) | **`2.990 M` (`7.58%`)** | `0.376 M` (`0.33%`) | `0.469 M` (`1.08%`) | **`3.101 M` (`1.91%`)** |
| Total `compile_tmpl` calls / batch hits / clean / **complex** | `1,488` / `746` / `306` / **`436`** | `2,377` / `1,839` / `429` / **`109`** | `579` / `0` / `387` / **`192`** | `1,598` / `0` / `811` / **`754`** |
| Distinct complex `(name, def_hash)` keys (`batch_saved` unit-1→`U>=2`) | `408` (`29`) | `109` (`17`) | `143` (`0`) | `649` (`0`) |
| Complex compiles by `U`: `1` / `2` / `3..7` / `>=8` | `122` / `62` / `141` / `111` | `15` / `27` / `31` / `36` | `42` / `13` / `55` / `82` | `167` / `92` / `159` / `336` |
| **`compile_tsc` share by `U`**: `U=1` / `U=2` / `U=3..7` / `U>=8` | **`20.8%`** / `15.9%` / `38.1%` / `25.2%` | **`9.7%`** / `18.8%` / `30.1%` / `41.5%` | **`11.8%`** / `5.5%` / `28.6%` / `54.2%` | **`17.1%`** / `9.8%` / `21.9%` / `51.2%` |
| **Matched 1-shots (`n`)**: `C` mean (med) / `E1` mean / **`s` mean (med)** | `n=73`: `4,786` (`1,672`) / `338` / **`4,950` (`2,280`)** | `n=15`: `2,554` (`2,014`) / `155` / **`5,117` (`3,458`)** | `n=35`: `1,106` (`380`) / `200` / **`1,068` (`304`)** | `n=134`: `1,830` (`1,254`) / `294` / **`2,617` (`1,102`)** |
| **Candidate A break-even (`1-shot %` vs `s/C` mean)** | `20.8%` vs **`103.4%`** (**FAIL `5.0×`**) | `9.7%` vs **`200.4%`** (**FAIL `20.7×`**) | `11.8%` vs **`96.6%`** (**FAIL `8.2×`**) | `17.1%` vs **`143.0%`** (**FAIL `8.4×`**) |
| **Candidate B nested param-scans** (`scans` / `zmm_iters` / **`% compile_tsc`**) | `4,205` / `4,206` / **`11.91%`** | `151` / `151` / **`3.79%`** | `498` / `494` / **`8.76%`** | `1,984` / `2,034` / **`8.15%`** |
| **Reject: `NESTED_FUNC`** (compiles / **`% compile_tsc`**) | `344` (**`94.2%`**) | `69` (**`57.4%`**) | `122` (**`81.4%`**) | `516` (**`78.7%`**) |
| Reject: `HAS_PASTE` (compiles / `% compile_tsc`) | `3` (`0.3%`) | `16` (`22.1%`) | `14` (`5.7%`) | `119` (`13.8%`) |
| Reject: `NESTED_OBJ_UNCACHED` (compiles / `% compile_tsc`) | `48` (`3.4%`) | `10` (`6.0%`) | `18` (`5.6%`) | `24` (`2.4%`) |
| Reject: `OUTER_MAC_SINGLE` (compiles / `% compile_tsc`) | `35` (`0.6%`) | `7` (`2.0%`) | `29` (`4.4%`) | `79` (`2.3%`) |

**Key conclusions for `#5270`:**
1. **Candidate A (lazy compile on 2nd use) is decisively KILLED**: direct stream expansion `s` is already slower than complex compile `C` (`s/C = 1.03–2.00` on `lua33`/`raddbg`/`musl1336`, `0.97` on `sqlite3`), AND `79%–90%` of `compile_tsc` belongs to `U>=2` macros that would pay `s + C` instead of `C + E1`.
2. **Candidate B (nested-call AVX-512 param scan)** averages `1.000` ZMM iteration per scan and accounts for only `3.8%–11.9%` of `compile_tsc` (`<=0.36 M` cyc on `lua33`, `<=0.25 M` on `raddbg`) — too small as a standalone fix.
3. **Candidate C (`NESTED_FUNC` is `57%–94%` of all complex-compile cycles!)**: trivial clean-path rejections (`OUTER_MAC_SINGLE`, `NESTED_OBJ_UNCACHED`, `STACK_LIMIT_128=0`) are only `4%–10%` of `compile_tsc`. The real **`~2.4–2.8 M` cyc prize** on `lua33` and `raddbg` sits in:
   - **Direct symbolic template composition for `NESTED_FUNC`** (avoiding full `wf_pp_expand_stream_cold` allocation/hideset machinery when composing a macro body whose nested callees already have compiled templates),
   - **Early bailout for uncompilable `cm=3` mega-macros**: on `lua33`, just **`13` macros** (`op_arithK`, `op_arithI`, `op_arith`, ...) burn **`12.6%` (`365 K` ticks)** of all complex-compile time and STILL fall back to `cm=3`,
   - **Redundant `macro_gen` invalidation**: on `sqlite3` and `raddbg`, glibc `<bits/mathcalls.h>` re-compiles `__MATHCALL*` **`7–9` times** in one TU (`45.4%` of `sqlite3` `compile_tsc`!).

---

## Sub-Census 4D — `#5274` Cold-Call Escape Reason Census (All 7 Corpora)

Measured across all 7 corpora (`1,374/1,374` bit-identical `.o` files; `summary_4d_cold_calls.tsv`). Note that `wf_expr_call_slow_cold` already contains two all-leaf fast lanes (`lane1_var_leaf` for variadic GP leaf calls, `lane2_st_fp_leaf` for `<=16B` struct & SSE leaf calls) before calling `wf_emit_call_full_cold`.

### 7-Corpus Escape Counts, Candidate Lane Coverage, and Stock Cycle Bounds

| Corpus | Stock Cold-Call Cyc (`full` + `scan` + `slow`) | `direct_hot` (`fast` / `lane1` / `lane2`) | `full_cold` (`scan_slow`) | `ST_LE16_GP` | `SSE_ARG` / `RET` | `_Bool` | `NONLEAF` | **Cov: GP+St** | **Cov: GP+St+SSE** | **Cov: +`_Bool`** | Indirect | Variadic |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| **`raddbg`** | **`4.40 M`** (`2.66`+`0.42`+`1.32`) | `34,803` (`18,892`/`331`/`2,663`) | **`13,019`** (`7,670`) | `8,712` (`66.9%`) | `1,728`/`505` | `1` | `11,446` (`87.9%`) | **`53.3%`** (`6,938`) | **`66.5%`** (`8,662`) | `66.5%` (`8,663`) | `2.9%` (`379`) | `10.5%` (`1,369`) |
| **`lnk`** | **`1.41 M`** (`1.06`+`<0.1`+`0.35`) | `12,463` (`7,246`/`95`/`819`) | **`4,317`** (`1,871`) | `2,740` (`63.5%`) | `5`/`0` | `13` | `3,318` (`76.9%`) | **`52.0%`** (`2,243`) | **`52.1%`** (`2,248`) | `52.1%` (`2,250`) | `4.6%` (`200`) | `11.8%` (`509`) |
| **`radbin`** | **`0.57 M`** (`0.40`+`<0.1`+`0.17`) | `7,872` (`4,882`/`79`/`532`) | **`2,379`** (`1,206`) | `1,226` (`51.5%`) | `5`/`0` | `1` | `1,877` (`78.9%`) | **`42.4%`** (`1,008`) | **`42.6%`** (`1,013`) | `42.6%` (`1,014`) | `7.4%` (`176`) | `19.3%` (`458`) |
| **`sqlite3`** | `0.23 M` (`0.23`+`<0.1`+`<0.1`) | `12,865` (`12,173`/`212`/`9`) | `696` (`201`) | `17` (`2.4%`) | `51`/`23` | `0` | `586` (`84.2%`) | `2.4%` (`17`) | `11.4%` (`79`) | `11.4%` (`79`) | `36.4%` (`253`) | `52.3%` (`364`) |
| **`shell`** | `0.17 M` (`0.13`+`<0.03`+`0.04`) | `4,620` (`3,784`/`212`/`8`) | `721` (`225`) | `0` (`0.0%`) | `16`/`19` | `0` | `651` (`90.3%`) | `0.0%` (`0`) | `4.3%` (`31`) | `4.3%` (`31`) | `15.4%` (`111`) | `80.3%` (`579`) |
| **`lua33`** | `<0.15 M` (`<0.20%` each) | `4,352` (`4,020`/`88`/`11`) | `248` (`139`) | `0` (`0.0%`) | `106`/`75` | `0` | `185` (`74.6%`) | `0.0%` (`0`) | **`56.5%`** (`140`) | `56.5%` (`140`) | `6.9%` (`17`) | `36.7%` (`91`) |
| **`musl1336`** | `<0.30 M` (`<0.20%` each) | `6,469` (`4,909`/`26`/`264`) | `1,367` (`321`) | `8` (`0.6%`) | `732`/`388` | `0` | `748` (`54.7%`) | `0.3%` (`4`) | **`53.4%`** (`730`) | `53.4%` (`730`) | `10.2%` (`139`) | `6.2%` (`85`) |

**Top exact combinations on `raddbg` (`13,019` calls, `7,670` `scan_args_slow`):**
1. `ST_LE16_GP + NONLEAF_ARG`: `4,720` (`36.25%`, `3,348` slow scans)
2. `ST_LE16_GP + NONLEAF_ARG + ST_RET_LE16`: `1,989` (`15.28%`, `1,345` slow scans)
3. `SSE_ARG + NONLEAF_ARG + ST_RET_LE16`: `857` (`6.58%`, `616` slow scans)
4. `VARIADIC + NONLEAF_ARG`: `597` (`4.59%`, `174` slow scans)
5. `ST_LE16_GP + SRET_GT16 + NONLEAF_ARG`: `556` (`4.27%`, `376` slow scans)
6. `SRET_GT16 + NONLEAF_ARG`: `511` (`3.93%`, `327` slow scans)
7. `SSE_ARG + SSE_RET + NONLEAF_ARG`: `378` (`2.90%`, `191` slow scans)

**Key conclusions for `#5274`:**
1. **Exact prize bound:** Total cold-call cycles (`wf_emit_call_full_cold` + `wf_call_scan_args_slow_cold` + `wf_expr_call_slow_cold`) are **`4.40 M` cyc** on `raddbg` (`2.71%`), **`1.41 M` cyc** on `lnk` (`2.45%`), **`0.57 M` cyc** on `radbin` (`1.27%`), and `<=0.30 M` on all other 4 corpora.
2. **Exact winning scope:** Extending `wf_expr_call_slow_cold`'s warm lane to handle **1–2 non-leaf arguments** (e.g., `str8_lit(...)`, `a->b`, `f32` expressions) for **direct `<=6` GP + `<=16B` GP1/GP2 struct + SSE float/double args/ret** captures **`66.5%` of `raddbg`** (`8,662 / 13,019`, including `>70%` of `scan_args_slow`), **`52.1%` of `lnk`**, **`42.6%` of `radbin`**, **`56.5%` of `lua33`**, and **`53.4%` of `musl1336`** — giving a realistic net prize of **`~1.5–2.2 M` cycles on `raddbg`** and **`~0.5–0.7 M` on `lnk`**.
3. **Explicit exclusions:** Do NOT add `_Bool` (`+1` call on `raddbg`, `+3` across all 7 corpora), indirect calls (`2.9%` on `raddbg`), variadic (`10.5%` on `raddbg`), or `>16B` sret (`15.9%`, heavy stack-copy semantics) to the warm lane.

---

## Files in This Record

- [`provenance.txt`](provenance.txt) — Machine, kernel, Clang 23.1.4, commit `bbaa943b`, and SHA-256 of all built binaries.
- [`summary_stock_7corpus_cycles.tsv`](summary_stock_7corpus_cycles.tsv) — 7-corpus stock Release `perf stat` and flat `perf record` symbol cycle table.
- [`summary_4a_memmove.tsv`](summary_4a_memmove.tsv), [`summary_4a_categories.tsv`](summary_4a_categories.tsv) — Sub-Census 4A caller bytes, call counts, and direct-caller cycles.
- [`summary_4b_t1m_2x2.tsv`](summary_4b_t1m_2x2.tsv) — Sub-Census 4B 2×2 matrix across all 4 corpora and 3 code placements.
- [`summary_4c_complex_tmpl.tsv`](summary_4c_complex_tmpl.tsv) — Sub-Census 4C 4-corpus complex-template histogram, rejection reasons, param scans, and 1-shot `s/C` timings.
- [`summary_4d_cold_calls.tsv`](summary_4d_cold_calls.tsv) — Sub-Census 4D 7-corpus cold-call escape reasons, coverage, and stock cycle cross-check.
- `scripts/` — All disposable patches (`mm.patch`, `apply_4{b,c,d}.py`, `probe_4{c,d}.h`), runners (`run_4*.sh`), and deterministic parsers (`parse_memmove_cg.py`, `summarize_0c.py`, `generate_summaries.py`).
- `raw/4a/`, `raw/4b/`, `raw/4c/`, `raw/4d/` — Complete raw `perf stat`, `perf report`, `wf_bench --pair` (`.txt` and `.raw`), `--perf-stages`, `nm` placement maps, bit-identity logs, and probe TSV dumps.
- [`SHA256SUMS`](SHA256SUMS) — Checksums of every file in this record.
