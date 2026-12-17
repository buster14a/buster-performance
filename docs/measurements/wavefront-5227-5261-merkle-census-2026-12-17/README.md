# Wavefront Pre-Build Census for #5227 & #5261 (Incremental Function Reuse & VAESENC Merkle Cache)

- **Target issues**: [buster14a/buster#5227](https://github.com/buster14a/buster/issues/5227) (reuse unaffected functions after a shared header edit), [buster14a/buster#5261](https://github.com/buster14a/buster/issues/5261) (content-addressed VAESENC function-body Merkle cache)
- **Stock `buster` HEAD**: `e994f0063e567c44ce8ab0da8df041ca8ed90134` (zero production changes made to `buster14a/buster`)
- **Host**: `benchpress` — AMD Ryzen 7 9700X (Zen 5, 8C/16T), pinned to CPU 2 (`taskset -c 2`), sibling CPU 10 offline, `performance` governor (`amd-pstate-epp`), boost enabled, `perf_event_paranoid=-1`, Linux `6.18.50-2-lts`, Clang `23.1.4` (`-O3 -g -march=znver5 -fno-strict-aliasing`), every individual command serialized under `~/buster-fast-bench/exclusive.sh`
- **Parity & PMU integrity**: **1,373 / 1,373 (100.00%) SHA-256 byte-identical `.o` outputs** vs `buster-wf-cc-stock` on both `buster-wf-time` and `buster-wf-census` across all 6 corpora (`sqlite3`, `raddbg`, `radbin`, `lnk` same-second parity, `lua` 33 TUs, `musl` 1,336 TUs); **100.00% HW perf running share** on all 54 stage measurements and all 10 `VAESENC` microbenchmark arms (`64/64`).

---

## Executive Summary & Decision Gate Verdict

**VERDICT: `NO-GO` AS SCOPED** (conditional **`GO`** only if scope is explicitly expanded to include per-TU local-static `.data`/`.bss` replay, post-PP `__LINE__`/`__FILE__`/`__DATE__` hashing, and consulted-field hashing from `#5227` — and even then, full warm end-to-end compile speedup is hard-capped by Amdahl's Law at **`1.30x–2.01x`** because `48%–77%` of warm cycles sit in `LEX+INTERN+PP+STRUCT+FILE_SCOPE`).

| Decision Gate Criterion | Threshold | Measured Result (9700X, CPU 2) | Gate Verdict |
|---|---|---|---|
| **1. Untainted cacheable share of `FUNC_BODY+ENCODE` cycles** | `>= 85%` | **Strict (no `.rodata`)**: `29.11%–76.36%` (0/6 pass)<br>**Untainted + `.rodata` replay**: `sqlite3` **75.41%**, `raddbg` **60.82%**, `radbin` **55.77%**, `lnk` **79.85%**, `lua` **87.77%**, `musl` **89.09%** (2/6 pass; **0/4 large corpora pass**)<br>**+Post-PP `__LINE__`/`__FILE__`**: `sqlite3` **84.71%**, `raddbg` **71.07%**, `radbin` **62.47%**, `lnk` **83.29%** (still **0/4 large corpora pass** due to `LOCAL_STATIC` 7.6–23.9% & `__DATE__`/`__TIME__` 7.5–19.2%) | **FAIL** |
| **2. Invalidation & reuse stability** | Non-layout hdr `>= 80%` cyc; 1-fn edit `>= 98%` cyc | **Non-layout hdr (`hdr_a`, `hdr_b`)**: **100.00%** on all 5 multi-file corpora & `sqlite3` no-shift; **85.80%** on `sqlite3` `+1 line` shift (**6/6 pass**)<br>**1-fn body edits (50 sampled fns)**: `sameline` median **99.92%–99.99%** cyc (**6/6 pass**); `plus1line` median **98.15%–99.98%** cyc (**6/6 pass**; `sqlite3` p10 = `85.88%`)<br>**Pointer-passed struct append**: `#5227` consulted-field retains **94.91%–100.00%** vs `#5261` whole-struct **15.40%–88.21%** | **PASS** *(on hash stability; actual skip is still bounded by Gate 1 taint ceiling)* |
| **3. `VAESENC` hash + replay break-even** | `<= 15%` of `FUNC_BODY+ENCODE` AND projected `>= 4x` on `FUNC_BODY+ENCODE` | **Raw overhead (100% of fns)**: `sqlite3` **3.10%** warm / **8.37%** cold LLC (`2.213 MB`); `raddbg` **2.20%** warm / **5.09%** cold LLC (`6.987 MB`) -> overhead **PASSES**<br>**Projected `FUNC_BODY+ENCODE` speedup (untainted+`.rodata`)**: `sqlite3` **3.61x** warm / **3.03x** cold; `raddbg` **2.42x** warm / **2.26x** cold; `radbin` ~**2.12x** -> **`>= 4x` FAILS** unless local-static + post-PP replay is added | **PARTIAL (Overhead PASS / `>= 4x` FAIL under untainted-only)** |

### Three Key Architectural Findings

1. **Severe heavy-function taint skew kills naive untainted caching on large C programs.**
   By function count, 92–96% of functions in `sqlite3`, `raddbg`, `radbin`, and `lnk` are untainted (`+rodata`). By `FUNC_BODY+ENCODE` cycles, however, **20–44% of all lowering+encode work lives inside the 2–8% tainted mega-functions**:
   - `sqlite3`: `sqlite3VdbeExec` (`4.41%`, `LINE|LS|RO`), `sqlite3Pragma` (`1.98%`, `LS|RO`), `sqlite3_str_vappendf` (`1.16%`, `LS|RO`), `sqlite3WhereCodeOneLoopStart` (`1.05%`, `LS|RO`); total `LOCAL_STATIC` = **15.29%**, `LINE` = **14.20%**.
   - `raddbg`: **5 functions** (`0.20%` of fns!) expand `BUILD_TITLE_STRING_LITERAL` (`__DATE__`) and consume **19.15%** of all cycles (`rd_frame` 8.70%, `rd_window_frame` 6.08%, `cv2r_convert` 2.20%, `d2r_convert` 2.12%); `LOCAL_STATIC` = **23.88%**, `LINE` = **21.35%**, `FILE` = **12.57%**.
   - `radbin`: **2 functions** (`d2r_convert` 8.81%, `cv2r_convert` 8.79%) hold **17.59%** (`DATE_TIME`), `LOCAL_STATIC` = **17.28%**, `LINE` = **14.94%**.
   - `lnk`: `LINE` = **10.10%**, `LOCAL_STATIC` = **7.59%**, `DATE_TIME` = **7.45%**.
   - `lua`: `LOCAL_STATIC` = **12.23%** (including `luaV_execute` 9.97% which also has `LABEL_DATA` computed-goto jump tables!).
   - `musl`: `LOCAL_STATIC` = **6.48%**, `INLINE_ASM` = **4.43%** (`528` small syscall wrapper functions).
   - **`.rodata` blob replay is non-negotiable**: 15.3%–69.7% of cycles belong to functions that emit string/float/aggregate `.rodata` literals.

2. **`#5227` consulted-field hashing beats `#5261` whole-struct hashing by +10 to +84 percentage points on real struct-append edits.**
   Appending a field to a pointer-passed hot struct (`struct sqlite3`, `struct Arena`, `struct lua_State`, `struct _IO_FILE`) keeps **94.91%–100.00%** of cycles under consulted-field hashing (`#5227`) vs **15.40%–88.21%** under whole-struct hashing (`#5261`). Conversely, appending a field to a by-value struct (`struct String8` in RAD, changing SysV ABI from 2 registers to hidden `sret`) soundly invalidates **65.5%–82.2%** under *both* hashes.

3. **Real silent-miscompilation hazard found live in `#5261` cross-function dedup.**
   On `raddbg`, `vaesenc_bench`'s bit-exact self-check caught **1 duplicate Merkle group out of 2,515 functions** (`67,219` relocations) where `.text` and `.rodata` were bit-identical but relocations differed: `sha256_cpuid` (`fn_idx=454`) and `sha1_cpuid` (`fn_idx=457`), both flagged `LOCAL_STATIC | INLINE_ASM (0x50)`, share identical body tokens and signatures but point to distinct `.bss` local-static slots (`sym_slot=1617` vs `1625`). Content-addressed deduplication across distinct functions MUST NEVER merge `LOCAL_STATIC` functions; local-static replay must key by per-TU function identity and allocate fresh `.data`/`.bss` slots. All **2,316 untainted cacheable functions** in `raddbg` (including 13 untainted duplicate groups) and all **2,544 functions** in `sqlite3` verified **100% bit-exact** on `.text`, `.rodata`, and relocations.

---

## Measurement 1: Stage Baseline, Per-Function Profile & Taint Census

### 1A. Stock Warm Stage Breakdown (`buster-wf-time`, 5 reps HW perf, 100.00% running share)

`buster-wf-time` preserves identical machine-code sizes on `wf_eval_expr` (`0x10e8`) and `wf_lower_function_body_fast` (`0x0a09`) vs `buster-wf-stock` (`nm -S` in `provenance.txt`), with `rdtscp` probe overhead `0.31%–1.01%` calibrated linearly per corpus against uninstrumented `FUNC_BODY` and `ENCODE` HW perf cycles.

| Corpus | TUs | Emitted Fns | Warm Total (M) | Front-End + ELF (M) | `FUNC_BODY` (M) | `ENCODE` (M) | `FB+ENC` (M) | `FB+ENC` % | `rdtscp` Ovh | `min_running` |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| `sqlite3` | 1 | 2,544 | 42.733 | 20.620 | 20.520 | 1.593 | 22.113 | **51.75%** | 0.87% | 100.00% |
| `raddbg` | 1 | 2,515 | 152.627 | 89.243 | 58.646 | 4.738 | 63.384 | **41.53%** | 0.31% | 100.00% |
| `radbin` | 1 | 662 | 43.704 | 28.841 | 13.828 | 1.035 | 14.863 | **34.01%** | 0.35% | 100.00% |
| `lnk` | 1 | 1,720 | 55.903 | 31.225 | 23.061 | 1.617 | 24.678 | **44.14%** | 0.55% | 100.00% |
| `lua` | 33 | 1,088 | 37.615 | 28.712 | 8.416 | 0.488 | 8.903 | **23.67%** | 0.92% | 100.00% |
| `musl` | 1,336 | 2,924* | 99.690* | 76.560 | 21.157 | 1.973 | 23.130* | **23.20%** | 1.01% | 100.00% |

*\*`musl` note: `uninstr_ref=111.417M` (preamble-pool restores execute outside `WF_STG_*` buckets); 10 extra `wf_lower_function` calls (`0.045M` cyc) on TUs 912 & 930 come from refused preamble-capture attempts (`locking_getc`/`locking_putc`), yielding `23.085M` summed over the `2,924` real emitted functions.*

### 1B. Per-Corpus Payload Totals & Cacheable Tiers (% of Emitted Functions / % of `FUNC_BODY+ENCODE` Cycles)

| Corpus | Body Toks | `.text` (B) | Relocs | `.rodata` (B) | Local Static (B) | Strict Untainted (no `.rodata`) | **Untainted + `.rodata` Replay (Gate 1)** | +Post-PP (`LINE`/`FILE`) | +Local Static Replay | +`DATE_TIME` (excl. asm/lbl) |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| `sqlite3` | 545,275 | 1,537,189 | 15,090 | 27,235 | 16,471 | 81.09% / 48.25% | **92.81% / 75.41%** | 97.05% / 84.71% | 100.00% / 100.00% | 100.00% / 100.00% |
| `raddbg` | 1,460,649 | 5,291,517 | 67,219 | 144,347 | 51,243 | 79.60% / 29.11% | **92.09% / 60.82%** | 97.50% / 71.07% | 99.40% / 80.11% | 99.60% / 99.27% |
| `radbin` | 406,619 | 1,270,807 | 10,201 | 28,123 | 42,081 | 87.46% / 42.71% | **95.92% / 55.77%** | 96.98% / 62.47% | 98.64% / 79.54% | 98.94% / 97.14% |
| `lnk` | 559,193 | 1,885,176 | 15,180 | 36,341 | 35,241 | 81.92% / 47.18% | **96.10% / 79.85%** | 97.85% / 83.29% | 99.13% / 90.77% | 99.42% / 98.21% |
| `lua` | 196,032 | 406,580 | 5,238 | 9,942 | 1,652 | 70.68% / 54.14% | **98.62% / 87.77%** | 98.62% / 87.77% | 99.91% / 90.03% | 99.91% / 90.03% |
| `musl` | 298,971 | 1,198,584 | 9,376 | 2,704 | 4,600 | 76.03% / 76.36% | **79.58% / 89.09%** | 79.58% / 89.09% | 81.94% / 95.57% | 81.94% / 95.57% |

### 1C. Individual Taint Breakdown (Function Count & % of `FUNC_BODY+ENCODE` Cycles; Non-Disjoint)

| Corpus | `__LINE__` | `__FILE__` | `__COUNTER__` | `__DATE__`/`__TIME__` | `LOCAL_STATIC` | `RODATA` | `INLINE_ASM` | `LABEL_DATA` | `DEFERRED_REF` |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| `sqlite3` | 113 (14.20%) | 0 (0.00%) | 0 (0.00%) | 0 (0.00%) | 75 (15.29%) | 371 (43.63%) | 0 (0.00%) | 0 (0.00%) | 2 (0.12%) |
| `raddbg` | 163 (21.35%) | 153 (12.57%) | 0 (0.00%) | 5 (19.15%) | 53 (23.88%) | 489 (69.70%) | 10 (0.73%) | 0 (0.00%) | 1,706 (92.39%) |
| `radbin` | 8 (14.94%) | 7 (6.70%) | 0 (0.00%) | 2 (17.59%) | 14 (17.28%) | 72 (53.53%) | 7 (2.86%) | 0 (0.00%) | 386 (88.67%) |
| `lnk` | 35 (10.10%) | 31 (4.98%) | 0 (0.00%) | 5 (7.45%) | 25 (7.59%) | 290 (50.60%) | 10 (1.79%) | 0 (0.00%) | 1,243 (91.25%) |
| `lua` | 0 (0.00%) | 0 (0.00%) | 0 (0.00%) | 0 (0.00%) | 15 (12.23%) | 311 (35.03%) | 0 (0.00%) | 1 (9.97%) | 28 (12.16%) |
| `musl` | 0 (0.00%) | 0 (0.00%) | 0 (0.00%) | 0 (0.00%) | 69 (6.48%) | 123 (15.29%) | 528 (4.43%) | 0 (0.00%) | 614 (38.65%) |

---

## Measurement 2: Realistic Edit & Shared-Header Invalidation Simulation

All simulations compile the real edited source tree through `buster-wf-census` on CPU 2 against an unedited same-path baseline (`__FILE__` identical), with post-`.o` deterministic lazy-struct materialization so tile-boundary shifts cause **zero** false misses.

### 2A. Single-Function Body Edits (50 Stratified Sampled Active Functions × 2 Modes = 600 Compiles)

Each sampled function was edited with `(void)0;` (`sameline`, zero line-number shift) and `\n(void)0;` (`plus1line`, +1 line shift within that file). Every single sample was asserted non-no-op (`same_fn < tot_fns`).

| Corpus | `sameline` Fn% (p10 / med / p90) | `sameline` Cyc% (min / p10 / **med** / **p90**) | `plus1line` Fn% (p10 / med / p90) | `plus1line` Cyc% (min / p10 / **med** / **p90**) |
|---|---|---|---|---|
| `sqlite3` | 99.961 / 99.961 / 99.961 | 99.738 / 99.943 / **99.983** / **99.996** | 95.597 / 99.096 / 99.568 | 85.824 / 85.876 / **98.152** / **99.340** |
| `raddbg` | 99.960 / 99.960 / 99.960 | 99.065 / 99.944 / **99.992** / **99.998** | 99.682 / 99.960 / 99.960 | 92.974 / 98.804 / **99.975** / **99.995** |
| `radbin` | 99.849 / 99.849 / 99.849 | 99.332 / 99.782 / **99.967** / **99.990** | 99.849 / 99.849 / 99.849 | 94.289 / 99.411 / **99.963** / **99.990** |
| `lnk`* | 99.884 / 99.884 / 99.884 | 99.561 / 99.889 / **99.971** / **99.982** | 99.826 / 99.884 / 99.884 | 98.242 / 99.516 / **99.965** / **99.981** |
| `lua` | 99.908 / 99.908 / 99.908 | 99.590 / 99.773 / **99.924** / **99.975** | 99.908 / 99.908 / 99.908 | 99.590 / 99.773 / **99.924** / **99.975** |
| `musl` | 99.966 / 99.966 / 99.966 | 99.801 / 99.883 / **99.968** / **99.995** | 99.966 / 99.966 / 99.966 | 99.801 / 99.883 / **99.968** / **99.995** |

*\*On `lnk`, `1718/1720 = 99.884%` because wall-clock `__TIME__` at `lnk_config.c:1112` ticked after the 1-second boundary crossed during the 100-compile sweep.*

### 2B. Shared-Header Edit Scenarios: Whole-Struct (`#5261`) vs Consulted-Field (`#5227`) Retention

| Corpus | Scenario | Whole-Struct `#5261` (% fn / % cyc) | Consulted-Field `#5227` (% fn / % cyc) | Body-Only (% cyc) |
|---|---|---:|---:|---:|
| `sqlite3` | (a) Unused proto (no line shift) | 100.00% / **100.00%** | 100.00% / **100.00%** | 100.00% |
| `sqlite3` | (a) Unused proto (`+1 line` in amalgamation) | 95.56% / **85.80%** | 95.56% / **85.80%** | 85.80% |
| `sqlite3` | (b) Unused `#define` + `enum` (no line shift) | 100.00% / **100.00%** | 100.00% / **100.00%** | 100.00% |
| `sqlite3` | (b) Unused `#define` + `enum` (`+1 line`) | 95.56% / **85.80%** | 95.56% / **85.80%** | 85.80% |
| `sqlite3` | (c) Append field to `struct sqlite3` (ptr) | 22.44% / **15.40%** | 99.92% / **99.74%** | 100.00% |
| `sqlite3` | (d1) Edit C helper body (`sqlite3DbFree`) | 99.96% / **100.00%** | 99.96% / **100.00%** | 100.00% |
| `sqlite3` | (d2) Edit hot macro (`getVarint32`) | 99.88% / **99.75%** | 99.88% / **99.75%** | 99.75% |
| `raddbg` | (a) Unused proto (`base_strings.h`) | 100.00% / **100.00%** | 100.00% / **100.00%** | 100.00% |
| `raddbg` | (b) Unused `#define` + `enum` (`base_strings.h`) | 100.00% / **100.00%** | 100.00% / **100.00%** | 100.00% |
| `raddbg` | (c1) Append field to `struct String8` (by-value!) | 43.10% / **17.83%** | 53.56% / **20.33%** | 100.00% |
| `raddbg` | (c2) Append field to `struct Arena` (ptr) | 55.31% / **22.84%** | 100.00% / **100.00%** | 100.00% |
| `raddbg` | (d1) Edit C helper body (`arena_push`) | 99.96% / **99.95%** | 99.96% / **99.95%** | 99.95% |
| `raddbg` | (d2) Edit hot macro (`str8_lit`) | 90.97% / **45.43%** | 90.97% / **45.43%** | 45.43% |
| `radbin` | (a) / (b) Unused proto or `#define`+`enum` | 100.00% / **100.00%** | 100.00% / **100.00%** | 100.00% |
| `radbin` | (c1) Append field to `struct String8` (by-value!) | 58.46% / **33.38%** | 65.11% / **34.48%** | 100.00% |
| `radbin` | (c2) Append field to `struct Arena` (ptr) | 74.32% / **43.21%** | 100.00% / **100.00%** | 100.00% |
| `radbin` | (d1) Edit C helper body (`arena_push`) | 99.85% / **99.81%** | 99.85% / **99.81%** | 99.81% |
| `radbin` | (d2) Edit hot macro (`str8_lit`) | 92.75% / **63.10%** | 92.75% / **63.10%** | 63.10% |
| `lnk` | (a) / (b) Unused proto or `#define`+`enum` | 100.00% / **100.00%** | 100.00% / **100.00%** | 100.00% |
| `lnk` | (c1) Append field to `struct String8` (by-value!) | 38.31% / **25.73%** | 48.14% / **29.35%** | 100.00% |
| `lnk` | (c2) Append field to `struct Arena` (ptr) | 54.59% / **33.11%** | 100.00% / **100.00%** | 100.00% |
| `lnk` | (d1) Edit C helper body (`arena_push`) | 99.94% / **99.87%** | 99.94% / **99.87%** | 99.87% |
| `lnk` | (d2) Edit hot macro (`str8_lit`) | 93.08% / **70.11%** | 93.08% / **70.11%** | 70.11% |
| `lua` | (a) / (b) Unused proto or `#define`+`enum` (`lua.h`) | 100.00% / **100.00%** | 100.00% / **100.00%** | 100.00% |
| `lua` | (c) Append field to `struct lua_State` (ptr) | 44.85% / **36.45%** | 98.81% / **94.91%** | 100.00% |
| `lua` | (d1) Edit C helper body (`index2value`) | 99.91% / **99.35%** | 99.91% / **99.35%** | 99.35% |
| `lua` | (d2) Edit hot macro (`rawtt`) | 89.25% / **73.52%** | 89.25% / **73.52%** | 73.52% |
| `musl` | (a) / (b) Unused proto or `#define`+`enum` (`stdio.h`) | 100.00% / **100.00%** | 100.00% / **100.00%** | 100.00% |
| `musl` | (c) Append field to `struct _IO_FILE` (ptr) | 94.36% / **88.21%** | 99.32% / **98.28%** | 100.00% |
| `musl` | (d1) Edit `static __inline __syscall3` (93 TUs) | 96.82% / **99.30%** | 96.82% / **99.30%** | 99.30% |
| `musl` | (d2) Edit hot macro (`LOCK`) | 98.67% / **97.52%** | 98.67% / **97.52%** | 97.52% |

### 2C. 8-Mutation ABI & Semantic Soundness Suite (`logs/m2_hdr_soundness.log`)

**8 / 8 PASS** (100% miss on mutated target for both whole-struct and consulted-field hashes, 100% hit on `fn_control`, 100% `.o` byte parity vs stock):
`m1_struct_offset`, `m2_abi_int_to_float_same_sizeof`, `m3_bitfield_same_sizeof`, `m4_typedef_signedness`, `m5_enum_value`, `m6_callee_variadic`, `m7_pragma_pack`, `m8_string_literal`.

---

## Measurement 3: 9700X AVX-512 `VAESENC` Hash + Replay Microbenchmark

Real C AVX-512 4-lane `_mm512_aesenc_epi128` (non-XOR-folding lane-distinct finalizer avoiding the T1 XOR-cancellation trap) + live TU env-table dep folding + open-addressed lookup + `.text`/`.rodata` `memcpy` + relocation offset/symbol patching on the actual `WFMK v2` extracted function payloads of `sqlite3` (`2,544` fns, `1.78 MB` normalized tokens, `15,090` relocs) and `raddbg` (`2,515` fns, `5.93 MB` normalized tokens, `67,219` relocs), pinned to CPU 2 (`100.00%` perf running share on all 10 arms, `50` warm reps / `15` `clflushopt` cold-LLC reps).

### 3A. Hardware Cost Breakdown & Cache Footprint

| Corpus | Arm | Cycles (M) | Insns (M) | IPC | Cyc / Fn | Cyc / Tok | **% of Stock `FB+ENC`** | `RUN_PCT` |
|---|---|---:|---:|---:|---:|---:|---:|---:|
| **`sqlite3`** | 1. VAESENC body only (warm) | 0.112 | 0.174 | 1.56 | 43.9 | 0.205 | 0.50% | 100.00% |
| (`FB+ENC` = `22.113M`) | 2. VAESENC body + live dep fold (warm) | 0.210 | 0.472 | 2.25 | 82.7 | 0.386 | 0.95% | 100.00% |
| Footprint: **2.213 MB** all | 3. HT lookup + `.text`/`.rodata`/reloc replay (warm) | 0.257 | 0.524 | 2.04 | 101.2 | 0.472 | 1.16% | 100.00% |
| (`1.752 MB` untainted) | **4. Full hash + lookup + replay (warm)** | **0.685** | **1.008** | **1.47** | **269.2** | **1.256** | **3.10%** | **100.00%** |
| `uniq_vaes == uniq_sha == 2,536` | **5. Full hash + lookup + replay (cold LLC)** | **1.850** | **1.009** | **0.55** | **727.3** | **3.393** | **8.37%** | **100.00%** |
| **`raddbg`** | 1. VAESENC body only (warm) | 0.308 | 0.256 | 0.83 | 122.5 | 0.211 | 0.49% | 100.00% |
| (`FB+ENC` = `63.384M`) | 2. VAESENC body + live dep fold (warm) | 0.472 | 0.790 | 1.67 | 187.7 | 0.323 | 0.74% | 100.00% |
| Footprint: **6.987 MB** all | 3. HT lookup + `.text`/`.rodata`/reloc replay (warm) | 0.665 | 0.906 | 1.36 | 264.6 | 0.456 | 1.05% | 100.00% |
| (`4.222 MB` untainted) | **4. Full hash + lookup + replay (warm)** | **1.392** | **1.711** | **1.23** | **553.6** | **0.953** | **2.20%** | **100.00%** |
| `uniq_vaes == uniq_sha == 2,495` | **5. Full hash + lookup + replay (cold LLC)** | **3.229** | **1.749** | **0.54** | **1283.9** | **2.211** | **5.09%** | **100.00%** |

### 3B. Combined M1 + M3 Incremental Speedup Projection (100%-Unchanged Rebuild Ceiling)

Combining exact M1 cacheable cycle fractions with exact M3 `VAESENC` warm / cold-LLC hardware replay costs:

| Corpus | Cache Scope Tier | Cacheable `FB+ENC` % | Projected `FB+ENC` Speedup (warm / cold LLC) | Projected **End-to-End** Warm Speedup (warm / cold LLC) |
|---|---|---:|---:|---:|
| **`sqlite3`** | Untainted + `.rodata` replay (Gate 1 baseline) | 75.41% | **3.61x** / **3.03x** *(fails >= 4x)* | 1.60x / 1.53x |
| (`FE` = `48.25%`) | +Post-PP `__LINE__`/`__FILE__` hashing | 84.71% | 5.44x / 4.23x | 1.73x / 1.65x |
| | +Local-static `.data`/`.bss` replay | 100.00% | 32.28x / 11.95x | **2.01x** / **1.90x** |
| **`raddbg`** | Untainted + `.rodata` replay (Gate 1 baseline) | 60.82% | **2.42x** / **2.26x** *(fails >= 4x)* | 1.32x / 1.30x |
| (`FE` = `58.47%`) | +Post-PP `__LINE__`/`__FILE__` hashing | 71.07% | **3.21x** / **2.94x** *(fails >= 4x)* | 1.40x / 1.38x |
| | +Local-static `.data`/`.bss` replay | 80.11% | 4.53x / 4.00x | 1.48x / 1.45x |
| | +Post-PP `__DATE__` (same-day; excl. asm) | 99.27% | 34.17x / 17.17x | **1.68x** / **1.64x** |

---

## Receipt Inventory

- `provenance.txt`: host topology, CPU 2/10 state, governor/boost/THP/sysctl, Clang 23.1.4 version, `nm -S` hot-function sizes, SHA-256 of stock/probe binaries, corpus inputs, payload binaries, and stock `.o` files.
- `SHA256SUMS`: SHA-256 manifest of every file in this measurement record.
- `scripts/`:
  - `c_wavefront_merkle_census.h`: self-contained timing (`BUSTER_WF_MERKLE_TIME`) + taint/Merkle/payload (`BUSTER_WF_MERKLE_CENSUS`) probe header.
  - `make_probe_tree.py` & `census_5227_5261.patch`: reproducible probe generator + unified diff against `buster@e994f0063e567c44ce8ab0da8df041ca8ed90134`.
  - `vaesenc_bench.c`: standalone AVX-512 `VAESENC` hash + dep-fold + open-addressed lookup + `.text`/`.rodata`/reloc replay microbenchmark.
  - `run_m1_corpus.sh`, `run_m2_hdr.py`, `run_m2_singlefn.py`: exact runners for M1, M2B/2C, and M2A.
- `raw/`:
  - `m1_summary.tsv`: cross-corpus M1 summary table.
  - `m1_<corpus>_{time,census,deps}.tsv`: full per-function timing, taint/Merkle census, and dependency edge tables for all 6 corpora (`11,453` emitted functions total).
  - `m2_hdr.tsv`, `m2_singlefn_raw.tsv`, `m2_singlefn_summary.tsv`: all 35 shared-header edit runs and all 600 single-function edit runs.
  - `stock_o.sha256`: SHA-256 of all 1,373 stock `.o` outputs verified 100% byte-identical.
- `logs/`: full `perf-stages`, `vaesenc_bench`, soundness, M2 logs, and before/after `loadavg` + `ps` `.meta` files for every exclusive run.

---
Agent session: fe54a181-3160-47ba-a8ec-fc64c1cee78b (Google Antigravity conversation ID; no share URL is exposed)
Model: Google Antigravity (exact model identifier not exposed to the session)
