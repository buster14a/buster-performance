# Wavefront `#5320` Step 0 — 7-Corpus Static Constant-Table Census & Hardware Cycle Attribution (9700X)

Measurement record for [buster14a/buster#5320](https://github.com/buster14a/buster/issues/5320) (*Wavefront: pre-lex AVX-512 direct raw-byte constant-table parser bypassing LEX/INTERN/PP/STRUCT for static numeric and Zydis-style lookup tables*), evaluated on stock `main` (`972214c823a577a34f2f395fe4cd633c82a9c16e`) on `benchpress` (AMD Ryzen 7 9700X, pinned to CPU 2, no SMT sibling online, exclusive lock per individual run, `loadavg` 0.08–0.21, zero competing processes >1% CPU).

## Verdict: STOP (Tier A) / PIVOT (Tier B)

Both proposed pre-lex raw-byte bypass tiers **fail their Step 0 Decision Gates by large margins** on hardware counters. Per the gate-first contract in `#5320`, **zero production parser edits** are made to `buster14a/buster`.

| Gate | Requirement (`#5320`) | Measured Result (Ryzen 7 9700X, CPU 2) | Verdict |
|---|---|---|---|
| **Tier A — Corpus cycle share** | Pure macro-free numeric/hex/signed-int static arrays (`>= 32` elems) account for `>= 3%` of total compile cycles on `>= 2` corpora | Max across all 7 corpora: `raddbg` `+0.72%` warm FE5 (`+1.35%` cold total — 96% already in `WF_TOK_RAW_BYTES`); `sqlite3` `+0.45%` warm (`+0.42%` cold); `musl1336` `+0.47%` cold user; `shell`/`radbin`/`lnk`/`lua33` `< 0.2%` | **FAIL (STOP)** |
| **Tier A — `sqlite3.c` cycles** | `>= 1.5 M` cycles on `sqlite3.c` | `+0.19 M` warm FE5 cycles (`+0.18 M` cold user / `+0.19 M` cold total, `+0.47 M` insns) across all 17 qualifying tables (`17,851` tokens, `105 KB`) — **7.9× below gate** | **FAIL (STOP)** |
| **Tier A — `raddbg_main.c` cycles** | `>= 5.0 M` cycles on `raddbg_main.c` | `+1.10 M` warm FE5 (`+2.37 M` cold user / `+2.52 M` cold total) even when deleting **all 29** tables (`6.41 MB`), of which **99.2% (`6.36 MB`) is already decoded by stock `WF_TOK_RAW_BYTES`** (`+1.01 M` warm FE5 in the 6 font tables, almost entirely `LEX` `+0.93 M`); the 23 non-`RAW_BYTES` tables cost `+0.02 M` insns (`0.00%`) — **4.5× below gate (total) / >20× below (residual)** | **FAIL (STOP)** |
| **Tier B — Raw macro-free tokens & cycles** | Raw macro-free flat enum-struct tables hold `>= 500 K` tokens (`>= 10 M` combined `LEX..FILE_SCOPE` cycles) on `raddbg_main.c` | **Only 2 tables** (`encoder_instruction_lookup` + `REG_LOOKUP`) = **`13,437` tokens** (`0.36%` of TU, `47.8 KB` raw), costing `+0.80 M` insns (`+0.16%`, `~0.25 M` cycles) — **37× below token gate / ~40× below cycle gate**. **98.7%** (`1,029,146` / `1,042,583` tokens) of `raddbg`'s flat struct tables expand `#define` macros! | **FAIL (PIVOT)** |

### Key Pivot Discovery (Zydis Macro-Bearing Tables = `~23.5 M` Cycles / `~15.5%` of `raddbg_main.c`)

Although raw pre-lex macro-free Tier B fails decisively, stubbing Zydis's **macro-bearing** tables directly quantifies where `raddbg_main.c`'s table compile time actually goes:

- **19 Zydis macro-bearing flat struct tables** (`9.34 MB` raw, `1,028,450` expanded tokens = `27.7%` of TU) cost **`+18.45 M` warm FE5 cycles (`+12.20%` of `151.19 M` `SUM_STAGES`; `+19.42 M` cold user / `+21.09 M` cold total cycles, `+4.01 ms`, `+91.77 M` insns)**!
- **`OPERAND_DEFINITIONS[]`** (`1.71 MB` raw, `239,935` tokens = `6.5%` of TU — **not** flat: nested `{ 16, 16, 16 }` sub-arrays + nested `.reg = { ... }` union designators + `15,894` `ZYAN_FALSE`/`ZYAN_TRUE` object macros) costs another **`+5.05 M` warm FE5 cycles (`+3.34%`, `+30.72 M` insns)**, of which **`+3.05 M` cycles (`+22.80 M` insns)** are spent in `FILE_SCOPE`'s scalar `general_step`!
- **Combined (`flat19 + OPERAND_DEFINITIONS`) = `~23.50 M` warm FE5 cycles (`~15.5%` of `raddbg_main.c`)**, split by stage as:
  1. **`INTERN`: `~+7.94 M` cyc (`39%` of `raddbg`'s entire `INTERN` stage!)** — single largest pre-lowering bottleneck, re-interning ~500 long uppercase macro/enum names (`ZYDIS_NOTMIN`, `ZYAN_FALSE`, `ZYDIS_MNEMONIC_*`, `ZYDIS_WIDTH_*`, `ZYDIS_FILTER`, `ZYDIS_INVALID`) over 560,000 times.
  2. **`FILE_SCOPE`: `~+6.96 M` cyc (`41%` of `FILE_SCOPE`)** — `+3.91 M` in flat struct tables (owned by `#5234` `wf_init_flat_struct_array_avx512`) + `+3.05 M` in `OPERAND_DEFINITIONS` (currently falls back to `general_step`).
  3. **`PP`: `~+4.14 M` cyc (`18.7%` of `PP`)** — driven by `ZYDIS_NOTMIN(x)` (`+2.09 M`) and `ZYDIS_FILTER`/`ZYDIS_DEFINITION`/`ZYDIS_INVALID` (`+1.42 M`).
  4. **`LEX`: `~+3.62 M` cyc (`14.2%` of `LEX`)**.
  5. **`STRUCT`: `~+0.84 M` cyc (`40%` of `STRUCT`)**.

**Recommended Pivot:** Keep flat-struct lowering (`+3.91 M` cyc) owned by `#5234`, consider extending `#5234` (or a follow-up) to nested-subarray/union-designator struct tables like `OPERAND_DEFINITIONS` (`+3.05 M` `FILE_SCOPE` cyc), and target the `~+7.94 M` `INTERN` hotspot (which benefits Zydis AND all macro/enum-heavy C code without table-specific raw-source parsers) rather than a raw macro-free pre-lex bypass.

---

## 1. Probe Bit-Identity Verification (1,374 / 1,374 Objects)

The census probe (`scripts/probe_5320.h`, applied via `scripts/apply_probe_5320.py` to an isolated copy of `main` @ `972214c8` on `benchpress`) records every static/global array initializer with zero behavioral changes. Every `.o` file produced across all 7 corpora was verified **100% SHA-256 byte-identical** against stock `buster-wf-cc`:

| Corpus | Units | Object Size / Check | SHA-256 (`raw/census_run.log`) |
|---|---:|---:|---|
| `sqlite3.c` | 1 | 2,118,824 B | `1b69db751b10492eb9095f652c317edc72f2738db545692ac38410c018eea89c` (BIT_ID OK) |
| `shell.c` | 1 | 743,064 B | `9c9166df81ef0a91d2ab1c6e7179267c00f6061e1108d3bdd6ae05c941409fff` (BIT_ID OK) |
| `raddbg_main.c` | 1 | 9,607,640 B | `39946a7b9c566ca3bedf9024e710d2d4c4f9f90afbc18492236a4a729430976b` (BIT_ID OK) |
| `radbin_main.c` | 1 | 1,651,920 B | `5cb85008a9a683ed3c94c3d7bbb98cb8dbe4ebbdfae6a24b7a32ab4eef97b270` (BIT_ID OK) |
| `lnk.c` | 1 | 2,434,120 B | `d6c2c475291a01f942e43fa39f51b957a2dfc3d1c24af098a4e10dd3e6807b5d` (BIT_ID OK) |
| `Lua 33` | 33 | 33 / 33 units | 100% byte-identical (`cmp` per `.o`) |
| `musl 1,336` | 1,336 | 1,336 / 1,336 units | 100% byte-identical (`cmp` per `.o`) |

---

## 2. 7-Corpus Static Constant-Table Census (`summary_corpora.tsv`)

### Tier A — Pure Numeric/Hex/Signed-Int Static Arrays (`>= 32` Elements, Zero Directives/Splices/Macros/Idents)

| Corpus | Total Exp Toks | Tier A Tables | Tier A Elems | Raw Src B | Already in `WF_TOK_RAW_BYTES` | Residual Raw B | Residual Post-PP Toks | % of TU Exp Toks | Rejected Scalar `>= 32` (Toks) |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| `raddbg` | 3,713,633 | 29 | 1,278,546 | 6,411,950 | 1,267,972 (99.17%) | 52,272 | 21,137 | 0.569% | 14 (4,100) |
| `radbin` | 950,847 | 9 | 853 | 4,817 | 0 (0.00%) | 4,817 | 1,703 | 0.179% | 9 (3,264) |
| `lnk` | 1,123,004 | 10 | 840 | 4,673 | 0 (0.00%) | 4,673 | 1,564 | 0.139% | 7 (3,135) |
| `sqlite3` | 689,267 | 17 | 8,695 | 105,162 | 0 (0.00%) | 105,162 | 17,851 | 2.590% | 11 (4,470) |
| `shell` | 199,002 | 2 | 512 | 1,637 | 0 (0.00%) | 1,637 | 1,023 | 0.514% | 1 (255) |
| `lua33` | 557,191 | 1 | 256 | 923 | 225 (87.89%) | 110 | 61 | 0.011% | 2 (4,330) |
| `musl1336` | 5,021,699 | 25* | 6,458 | 36,931 | 0 (0.00%) | 36,931 | 13,892 | 0.277% | 25 (171,872)† |

\* `musl1336` Tier A has 25 compiled instances across 24 unique definitions (`atomic.h:261` `debruijn32` appears in 2 units).  
† `musl1336`'s rejected scalar `>= 32` tables (`171,872` tokens) are dominated by `iconv.c` (`gb18030`, `big5`, `ksc`, `jis0208`, `rev_jis`, `hkscs`, `legacy_chars` = `~133 K` tokens) and `ctype/` (`iswpunct`, `iswalpha`, `wcwidth` = `~25 K` tokens), which use `#include "..."` directives inside `{ ... }` (e.g. `static const unsigned short gb18030[126][190] = { #include "gb18030.h" };`). Even stubbing all 7 `iconv.c` `#include`-body tables saves only `+0.44 M` warm cycles (`0.32%` of `musl1336`).  
‡ On `raddbg`, `c_wavefront_lex.c` (`wf_lex_try_raw_bytes_cold`) already decodes `99.17%` of the 6 large `U8` font/icon arrays at 160 B/iter AVX-512; the ~2,000 leading elements left as residual tokens in `rd_icon_font_bytes__data` / `lnx_wm_icon_file_bytes__data` / `lnx_sh_logo_file_bytes__data` come from the lexer's 4,096-token probe cadence (`c_wavefront_lex.c:3806`) and cost `< 0.22 M` cycles across `INTERN..FILE_SCOPE` combined.

### Tier B — Flat & Non-Flat Struct Tables (`>= 32` Elements)

| Corpus | All `FLAT_STRUCT` (n / Toks / % TU) | **Tier B Raw Macro-Free** (`0` macros, `0` expr ops) | Flat Struct Macro-Bearing (`macT > 0`) | `STRUCT_OTHER` Nested/Designator/Ptr (n / Toks / % TU) |
|---|---:|---:|---:|---:|
| `raddbg` | 22 / 1,042,583 (28.07%) | **2 / 13,437 (0.362%)** (`47.8 KB`) | **20 / 1,029,146 (27.71%)** (`9.34 MB`) | 35 / 377,151 (10.16%) |
| `radbin` | 0 / 0 (0.00%) | 0 / 0 (0.000%) | 0 / 0 (0.00%) | 2 / 8,294 (0.87%) |
| `lnk` | 0 / 0 (0.00%) | 0 / 0 (0.000%) | 0 / 0 (0.00%) | 1 / 1,852 (0.16%) |
| `sqlite3` | 0 / 0 (0.00%) | 0 / 0 (0.000%) | 0 / 0 (0.00%) | 3 / 6,922 (1.00%) |
| `shell` | 1 / 1,817 (0.91%) | 1 / 1,817 (0.913%) (`4.6 KB`) | 0 / 0 (0.00%) | 1 / 264 (0.13%) |
| `lua33` | 0 / 0 (0.00%) | 0 / 0 (0.000%) | 0 / 0 (0.00%) | 1 / 263 (0.05%) |
| `musl1336` | 0 / 0 (0.00%) | 0 / 0 (0.000%) | 0 / 0 (0.00%) | 0 / 0 (0.00%) |

**Why Zydis fails raw pre-lex macro-free Tier B (make-or-break check):**
- **`ISTR_DEFINITIONS_{EVEX,LEGACY,VEX,MVEX,XOP,3DNOW}`** (6 tables, `5.78 MB` raw, `487,376` exp toks): every row invokes function-like macro `#define ZYDIS_NOTMIN(x) , x` 15–20× (~144 K calls total) plus object macros `ZYAN_FALSE`/`ZYAN_TRUE` (~66 K uses).
- **`encoder_instructions[]`** (1 table, `2.62 MB` raw, `323,554` exp toks): uses `15,618` `ZYAN_FALSE`/`ZYAN_TRUE` object macros (`13,815` + `1,803`) plus `107,114` raw enum constants and bitwise-OR chains (`ZYDIS_WIDTH_16 | ZYDIS_WIDTH_32 | ZYDIS_WIDTH_64`).
- **`FILTERS_*`** (12 2D tables, `1.07 MB` raw, `217,520` exp toks): every entry expands `ZYDIS_FILTER(type, id)`, `ZYDIS_DEFINITION(enc, id)`, or `ZYDIS_INVALID`.
- **`OPERAND_DEFINITIONS[]`** (1 table, `1.71 MB` raw, `239,935` exp toks): classified `STRUCT_OTHER_1D` (not flat: contains nested `{ 16, 16, 16 }` sub-arrays and nested `.reg = { ... }` union designators) plus `15,894` `ZYAN_FALSE`/`ZYAN_TRUE` macros (`15,791` + `103`) and `40,240` raw enums.
- **Only 2 Zydis tables are raw macro-free:** `encoder_instruction_lookup[]` (`10,758` toks, `32.5 KB`) and `REG_LOOKUP[]` (`2,679` toks, `15.2 KB`).

*(Probe caveat: in `raw/raddbg.tsv`, `raw_macro_idents` was undercounted for `FILTERS_REX_W` and `ISTR_DEFINITIONS_MVEX` because `zydis.c` `#undef`s `ZYDIS_FILTER`/`ZYDIS_INVALID` at L14800 and `ZYDIS_NOTMIN` at L46162 ahead of tile lowering. Classification used exact PP-time `exp_toks_macro == 0`, so zero tables were misclassified; static source scans confirmed `FILTERS_REX_W` contains 1,369 `ZYDIS_FILTER` + 1,036 `ZYDIS_INVALID` (+ `ZYDIS_DEFINITION`) and `ISTR_DEFINITIONS_MVEX` contains 6,105 `ZYDIS_NOTMIN` + 2,650 `ZYAN_FALSE` + 199 `ZYAN_TRUE`.)*

---

## 3. Exact Hardware Cycle & Instruction Attribution (Ryzen 7 9700X, CPU 2)

Each variant replaces qualifying table bodies `{ ... }` with `{0}` while making outer array bounds explicit (`[]` -> `[N]`) in an isolated `/dev/shm` copy/symlink tree so `sizeof(...)`, symbols, and function bodies compile identically (`FUNC_BODY` instruction delta is `0.00%` to `-0.04%` across all 13 variants).

### 3.1 Warm `--perf-stages 5` Stage Deltas (`Base - Stubbed`, Pass 1, M cycles & M insns)

| Base -> Stubbed Variant | `LEX` (M cyc) | `INTERN` (M cyc) | `PP` (M cyc) | `STRUCT` (M cyc) | `FILE_SCOPE` (M cyc) | **`FE5` Total (M cyc)** | `% SUM_STAGES` | `FUNC_BODY` (M cyc) | `SUM_STAGES` (M cyc) | **`FE5` Insns (M)** | `% Total Insns` |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| **`sqlite3_base` (BASE)** | `9.45` | `3.64` | `4.97` | `0.32` | `1.68` | **`20.05`** | `100.0%` | `20.33` | `42.23` | `45.56` | `100.0%` |
| Δ `sqlite3_no_tierA` (17 tables) | `+0.09` | `+0.06` | `+0.02` | `+0.02` | `+0.00` | **`+0.19`** | **`+0.45%`** | `-0.02` | `+0.17` | `+0.47` | `+0.48%` |
| **`shell_base` (BASE)** | `4.59` | `1.24` | `1.44` | `0.09` | `0.64` | **`8.00`** | `100.0%` | `5.85` | `14.51` | `18.44` | `100.0%` |
| Δ `shell_no_tierA` (2 tables) | `+0.01` | `+0.01` | `-0.03` | `+0.00` | `+0.01` | **`-0.01`** | **`-0.05%`** | `-0.04` | `-0.05` | `+0.02` | `+0.07%` |
| Δ `shell_no_tierB` (`aQrfUWidth`) | `+0.02` | `+0.01` | `-0.01` | `+0.00` | `+0.01` | **`+0.03`** | **`+0.21%`** | `+0.01` | `+0.04` | `+0.08` | `+0.21%` |
| **`raddbg_base` (BASE)** | `25.46` | `20.36` | `22.19` | `2.10` | `16.93` | **`87.04`** | `100.0%` | `58.08` | `151.19` | `299.58` | `100.0%` |
| Δ `raddbg_no_tierA_all29` (29 tables, 6.41 MB) | `+0.87` | `+0.09` | `+0.05` | `+0.00` | `+0.08` | **`+1.10`** | **`+0.72%`** | `+0.18` | `+1.29` | `+2.72` | `+0.55%` |
| Δ `raddbg_no_tierA_rawbytes6` (6 font tables, 6.40 MB) | `+0.93` | `+0.00` | `-0.00` | `+0.01` | `+0.07` | **`+1.01`** | **`+0.67%`** | `+0.18` | `+1.21` | `+2.61` | `+0.53%` |
| Δ `raddbg_no_tierA_resid23` (23 non-RB tables, 8 KB) | `-0.12` | `-0.04` | `-0.02` | `+0.00` | `-0.02` | **`-0.20`** | **`-0.13%`** | `-0.22` | `-0.42` | `+0.02` | `+0.00%` |
| Δ `raddbg_no_tierB_raw_macrofree` (2 tables, 13.4 K toks) | `-0.39` | `-0.23` | `+0.09` | `+0.08` | `+0.07` | **`-0.39`** | **`-0.26%`** | `-1.05` | `-1.49` | `+0.80` | `+0.16%` |
| Δ `raddbg_no_zydis_flat20`* (19 Zydis flat tables, 9.34 MB) | `+3.10` | `+7.01` | `+3.77` | `+0.66` | `+3.91` | **`+18.45`** | **`+12.20%`** | `+0.81` | `+19.46` | `+91.77` | `+18.67%` |
| ↳ Δ `raddbg_no_zydis_istr_defs` (6 `ISTR_DEFS_*`) | `+2.05` | `+4.31` | `+2.09` | `+0.40` | `+1.70` | **`+10.54`** | **`+6.97%`** | `+0.29` | `+10.91` | `+49.64` | `+10.10%` |
| ↳ Δ `raddbg_no_zydis_enc_instr` (`encoder_instructions`) | `+0.83` | `+1.88` | `+0.34` | `+0.23` | `+1.29` | **`+4.56`** | **`+3.02%`** | `+0.18` | `+4.78` | `+24.06` | `+4.89%` |
| ↳ Δ `raddbg_no_zydis_filters` (12 2D `FILTERS_*`) | `+0.35` | `+1.02` | `+1.42` | `+0.19` | `+1.27` | **`+4.25`** | **`+2.81%`** | `+0.02` | `+4.26` | `+18.80` | `+3.82%` |
| Δ `raddbg_no_zydis_operand_defs` (`OPERAND_DEFINITIONS`) | `+0.52` | `+0.93` | `+0.37` | `+0.18` | `+3.05` | **`+5.05`** | **`+3.34%`** | `+0.27` | `+5.33` | `+30.72` | `+6.25%` |
| **`musl_iconv_base` (BASE, 1 unit)** | `0.73` | `0.28` | `0.12` | `0.08` | `0.26` | **`1.47`** | `100.0%` | `0.11` | `1.60` | `5.98` | `100.0%` |
| Δ `musl_iconv_stub` (7 `#include`-body tables, 133 K toks) | `+0.13` | `+0.13` | `+0.03` | `+0.07` | `+0.07` | **`+0.44`** | `+27.24%` (`0.32%` musl) | `+0.01` | `+0.44` | `+1.80` | `+27.72%` |

\* `raddbg_no_zydis_flat20` stubs all 19 macro-bearing `FLAT_STRUCT` tables in `zydis.c` (`1,028,450` tokens; excludes only the 696-token `map` in `window_manager.c`).

### 3.2 Cold Single-Process `buster-wf-cc` Deltas (`wf_bench --cpu 2 --reps 7 --perf-reps 5`; direct `perf stat -r 5` for `musl1336`)

| Corpus / Variant | Med Wall (ms) | Δ Wall (ms) | `cyc_u` (M) | `cyc_k` (M) | Total (M cyc) | Δ `cyc_u` | Δ Total | Δ Insns (M) |
|---|---:|---:|---:|---:|---:|---:|---:|---:|
| **`sqlite3_base`** | `8.364` | — | `42.76` | `2.94` | `45.70` | — | — | — |
| `sqlite3_no_tierA` | `8.335` | `+0.029` | `42.58` | `2.93` | `45.51` | `+0.18 M (+0.42%)` | `+0.19 M (+0.42%)` | `+0.45` |
| **`raddbg_base`** | `34.518` | — | `160.76` | `25.29` | `186.05` | — | — | — |
| `raddbg_no_tierA_all29` | `33.976` | `+0.542` | `158.39` | `25.14` | `183.53` | `+2.37 M (+1.47%)` | `+2.52 M (+1.35%)` | `+2.68` |
| `raddbg_no_tierA_rawbytes6` | `33.867` | `+0.651` | `157.69` | `24.73` | `182.42` | `+3.07 M (+1.91%)` | `+3.63 M (+1.95%)` | `+2.58` |
| `raddbg_no_tierB_raw_macrofree` | `34.873` | `-0.355` | `162.13` | `24.74` | `186.87` | `-1.37 M (-0.85%)` | `-0.82 M (-0.44%)` | `+0.80` |
| `raddbg_no_zydis_flat20` (19 tables) | `30.508` | **`+4.010`** | `141.34` | `23.62` | `164.96` | **`+19.42 M (+12.08%)`** | **`+21.09 M (+11.34%)`** | **`+90.86`** |
| **`musl1336_base`** (1,336 files) | `25.169` | — | `112.42` | `26.65` | `139.07` | — | — | — |
| `musl1336_no_tierA` (25 instances) | `25.456` | `-0.287` | `111.90` | `28.51` | `140.41` | `+0.52 M (+0.47%)` | `-1.34 M (-0.97%)` | `+0.68` |

*(Methodological note: `wf_bench.c:463` caps `perf stat`'s `pargv` at 256 arguments, which silently truncates the `perf stat` sub-invocation when passed 1,336 file paths in `raw/cold_perf_7.txt`. All `musl1336` cycle numbers above therefore use the untruncated direct `taskset -c 2 perf stat -r 5` measurements in `raw/cycle_attr/cold_musl1336_{base,no_tierA}.txt`, paired with `wf_bench --perf-reps 0` wall timings across all 1,336 files.)*

---

## 4. Files in This Record

- `README.md` — this summary and Step 0 gate verdict.
- `provenance.txt` — host, kernel, CPU, compiler, commit, binary SHA-256s, and bit-identity receipts.
- `summary_corpora.tsv` — 7-corpus Tier A and Tier B table/token/byte summary.
- `summary_cycle_attribution.tsv` — all 13 `--perf-stages` cycle and instruction deltas.
- `SHA256SUMS` — SHA-256 manifest of all record files.
- `raw/` — per-corpus full table TSVs (`raddbg.tsv`, `radbin.tsv`, `lnk.tsv`, `sqlite3.tsv`, `shell.tsv`, `lua33.tsv`, `musl1336.tsv`), `census_summary.txt`, `census_run.log`, baseline `perf_stages_*.txt`, `cold_perf_7.txt`, and `raw/cycle_attr/` (all 17 `--perf-stages` and 9 cold attribution logs with pre/post `loadavg` and top CPU processes).
- `scripts/` — `probe_5320.h`, `apply_probe_5320.py`, `run_census_7.sh`, `analyze_census_5320.py`, `run_perf_stages_baseline.sh`, `make_stub_5320.py`, `run_cycle_attribution_5320.sh`.
