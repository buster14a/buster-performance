# Wavefront `#5309` — 64-bit / `u32` / Sub-32 Constant Folding, Literal Packing, Constant Indexes & Bitfield Stores (9700X Verification)

Complete Ryzen 7 9700X (`benchpress`) verification, parity, `.text`/mop census, `--perf-stages 5`, 3-placement paired cold compile A/B, and generated-program runtime speed A/B for [`buster14a/buster#5309`](https://github.com/buster14a/buster/issues/5309) (Part of [`#4961`](https://github.com/buster14a/buster/issues/4961), incorporating the [`#5245`](https://github.com/buster14a/buster/issues/5245) Part 2 handoff from [`3b929f529`](../wavefront-5276-5245-5278-funcbody-census-2026-12-18)).

## Summary of Changes

- Strictly outside `.text.wf_hot_be`: `wf_eval_expr` is **100% byte-identical** to `origin/main` (`10,263` B, SHA-256 `7acdbde6e970677422c7234afcca360e6a3a1b63bf701fec568ee870093f7feb`; `raw/out/wf_hot_be_check.txt`), respecting the `3b929f529` negative rule.
- Unified C17 LP64 32/64-bit integer `IMM op IMM` constant folder (`wf_fold_int_binop_impl`) called from `wf_expr_binop_io_cold` and `wf_fold_const_binop_cold` (covers `i8..u64` and `_Bool`, refuses pointer immediates, preserves usual arithmetic conversions and shift promoted-left types, guards all UB — div/mod by `0`, `INT32_MIN/-1`, `INT64_MIN/-1`, negative or `>= width` shifts — via runtime fallback).
- Shared `wf_disp_fits32`, `wf_imm_to_u64`, and `wf_pack_or_emit_i64` helpers in `c_wavefront_c17_cold.c`, fixing 64-bit unsigned `WF_VAL_IMM` sign-extension in `wf_emit_scalar_cast_cold` and `wf_emit_unary_op`, folding 64-bit unary `-`/`~` in `wf_expr_unary_io_cold`, and guarding 64-bit `RI` paths in `wf_emit_binop_slow` and `wf_emit_assign_op` against `uint32_t` immediates with bit 31 set.
- `uint32_t` and sign-extended-32-bit-fitting 64-bit literal `WF_VAL_IMM` packing in `wf_expr_rare_atom_warm` and `wf_leaf_slow`.
- Constant enum and folded-expression subscript displacement folding in `wf_expr_postfix_slow_io_cold` and `wf_emit_index_complex`, guarded by `#5310`'s `wf_disp_fits32` + `wf_emit_wide_addr_cold`.
- `wf_emit_bitfield_store_imm_cold` for `<= 32`-bit constant bitfield stores (zero scratch push/pop or runtime shifts; preserves storage access width, neighbor bits, and assignment value).
- New 31-function value regression fixture `tests/wavefront/values/fold64.c` + `fold64_main.c` wired into `check.sh` (with `objdump -d` assertions and tile targets `16..80`), `wf_gates.c` (`san` sweep), and `docs/commands/wavefront.md`.

## Provenance & Hygiene

- **Base (`origin/main`):** `46bb39a4f08dba3b5a96c359d0ce1ffec1acf281`
- **Head (`wf-5309-fold-64bit-imm`):** `c8663b0d821cb1742f172f61e74a4dc0cd23e3c2`
- **Host:** `benchpress` (AMD Ryzen 7 9700X, kernel `6.18.50-2-lts`, CPU 2 pinned, `cpu10/online=0`, `governor=performance`), Clang `23.1.4` (`-O3 -march=znver5 -fno-strict-aliasing -Wall -Wextra -Werror`), every command serialized under per-command `exclusive.sh` (`45` locked holds, `0` busy/settle warnings; `raw/locks/`).
- **`wf_bench --self-test`:** `7/7` JSON reader + `2/2` `--pair` state checks PASS (`raw/out/wf_bench_selftest.txt`).
- **Hot-section check:** `.text.wf_hot_be` `10,263 B -> 10,263 B` (`wf_hot_be_byte_identical=YES`); `wf_expr_binop_io_cold` shrank `0x649 -> 0x60e` (`-59 B`), `wf_expr_rare_atom_warm` shrank `0x22d -> 0x200` (`-45 B`), `wf_fold_const_binop_cold` shrank `0x2e5 -> 0x72` (`-627 B`); `nm -u head/wf_cc.o` has `0` unexpected glibc symbols (`raw/out/wf_hot_be_check.txt`, `raw/out/nm/`).
- **Static checks:** `single_return check` 0 violations; `style check` 0 failures (`style self-test` 18/18); `changes --self-test` 730/730; `costs --self-test` 178/178; `build.sh check-call-graph --config Release` PASS (`0` cycles, `test-call-graph` 38/38).
- **Binary SHA-256 manifest:** `raw/out/bin_sha256.txt`.

## Gates & Link-and-Run Runtime Parity

- **All `9/9` `wf_gates` PASS** (`raw/out/gates/`): `build` (30.32s), `self` (6.92s, incl. `fold64` + `objdump -d` assertions + tile `16..80`), `tile` (0.19s), `ctest` (220/220, 0.33s), `sqlite` (1.30s), `lua` (0.48s), `musl` (1,336/1,336, 0.11s), `rad` (5/5 + 8/8, 6.18s), `san` (ASan+UBSan + `BUSTER_WF_CHECK_LABELS=1` across 17 value fixtures incl. `fold64` + corpora, 0.51s).
- **3-linker runtime parity (`raw/out/parity/runtime_parity.tsv`):**
  - `bfd_head`, `lld_head`, `bld_head`, `lld_base`, `bld_base` vs `bfd_base`: **`15/15` byte-equal** across `sqlite3_shell` (3 SQL workloads), `lua33` (6 scripts), `musl_run`, `radbin` (`--rdi`, `--breakpad`), `lnk` (`/BREPRO` `windows.exe`, `windows.rdi`), and `raddbg` (`--bin --rdi`).
  - `c-testsuite` (`buster-ld`): **`220/220` PASS** (`base` and `head`).
  - SQLite `speedtest1 --verify`: identical verification hash `1248168 a7fa3957840af6d608d53fcdd57a125b35385b9d1e813739` (`raw/out/parity/speedtest1_verify_{base,head}.txt`).

## `.text` Size Reduction & `IMM/IMM` Census (`summary/text_and_census.tsv`)

`rec_by_forms.IMM/IMM` drops to **`0` (`-100.0%`)** on every single one of the 7 corpora, saving **`-329,292 B` (`-321.6 KB`)** of `.text` across the 8 corpora (`-2,198 B` / `-31.24%` on `fold64.o`):

| Corpus | Objs | `.text` base -> head (B) | `Δ .text` (B) | `Δ .text` (%) | `IMM/IMM` base -> head | `rec_by_ev.binop` base -> head |
|---|---:|---:|---:|---:|---:|---:|
| **`raddbg`** | 1 | `5,505,761 -> 5,321,038` | **`-184,723`** | **`-3.355%`** | `1,978 -> 0` | `8,321 -> 5,941` (`-2,380`) |
| **`lnk`** | 1 | `1,762,571 -> 1,711,992` | **`-50,579`** | **`-2.870%`** | `162 -> 0` | `2,639 -> 2,475` (`-164`) |
| **`radbin`** | 1 | `1,096,968 -> 1,066,306` | **`-30,662`** | **`-2.795%`** | `36 -> 0` | `1,516 -> 1,479` (`-37`) |
| **`sqlite3`** | 1 | `1,567,056 -> 1,541,790` | **`-25,266`** | **`-1.612%`** | `148 -> 0` | `1,239 -> 1,036` (`-203`) |
| **`shell`** | 1 | `503,828 -> 489,798` | **`-14,030`** | **`-2.785%`** | `53 -> 0` | `262 -> 208` (`-54`) |
| **`musl`** | 1,336 | `1,201,388 -> 1,187,734` | **`-13,654`** | **`-1.137%`** | `107 -> 0` | `6,190 -> 6,054` (`-136`) |
| **`ctest`** | 220 | `135,890 -> 129,861` | **`-6,029`** | **`-4.437%`** | — | — |
| **`lua`** | 33 | `418,055 -> 413,706` | **`-4,349`** | **`-1.040%`** | `882 -> 0` | `1,825 -> 902` (`-923`) |
| `fold64` | 1 | `7,037 -> 4,839` | `-2,198` | `-31.235%` | — | — |

## Hardware-Counter `--perf-stages 5` (`summary/perf_stages.tsv`, `100.00%` Running Share)

All **5/5** corpora win on total compile cycles, `FUNC_BODY` cycles, `ENCODE` cycles, `FUNC_BODY` L1I misses (`-36.2%..-48.5%`), and total emitted mops (`-1.82%..-4.36%`):

| Corpus | Mops base -> head (`Δ`) | Total cyc base -> head (`Δ%`) | `FUNC_BODY` cyc (`ΔM`, `Δ%`) | `ENCODE` cyc (`ΔM`, `Δ%`) | `FUNC_BODY` L1I miss (K) | `FUNC_BODY` `BE_STAL` (M) |
|---|---:|---:|---:|---:|---:|---:|
| **`raddbg`** | `932,868 -> 892,227` (**`-40,641`, `-4.36%`**) | `154.653 -> 152.072` (**`-1.67%`**) | **`-1.025 M` (`-1.76%`)** | **`-0.167 M` (`-3.55%`)** | `1,018.98 -> 642.91` | `43.589 -> 41.868` |
| **`lnk`** | `323,330 -> 312,061` (**`-11,269`, `-3.49%`**) | `54.361 -> 53.845` (**`-0.95%`**) | **`-0.478 M` (`-2.19%`)** | **`-0.036 M` (`-2.42%`)** | `466.57 -> 297.73` | `7.933 -> 7.831` |
| **`radbin`** | `194,837 -> 188,040` (**`-6,797`, `-3.49%`**) | `41.331 -> 41.139` (**`-0.46%`**) | **`-0.192 M` (`-1.59%`)** | **`-0.028 M` (`-3.19%`)** | `237.57 -> 146.81` | `5.969 -> 5.967` |
| **`sqlite3`** | `303,876 -> 298,331` (**`-5,545`, `-1.82%`**) | `43.033 -> 42.024` (**`-2.34%`**) | **`-0.708 M` (`-3.38%`)** | **`-0.047 M` (`-2.94%`)** | `293.33 -> 151.10` | `5.485 -> 5.329` |
| **`shell`** | `85,986 -> 83,346` (**`-2,640`, `-3.07%`**) | `14.625 -> 14.343` (**`-1.93%`**) | **`-0.163 M` (`-2.71%`)** | **`-0.012 M` (`-2.38%`)** | `99.27 -> 59.50` | `2.117 -> 2.146` |

## 3-Placement Paired Cold Compile-Only A/B (`wf_bench --cpu 2 --reps 15 --repeat 2 --pair`, `summary/ab_compile_3place.tsv`)

Placements: `WF_PAD_BYTES={0, 1040, 2096}`. **5/7** corpora improve (`-0.02%` to `-0.41%`); remaining 2 are within noise (`+0.04%` / `+0.12%`):

| Corpus | `p0` ratio | `p1040` ratio | `p2096` ratio | `med3` base (ms) | `med3` head (ms) | `med3` delta (after itself) | `med3` ratio (after other) |
|---|---:|---:|---:|---:|---:|---:|---:|
| **`lua33`** | `1.0035` | `0.9919` | `0.9959` | `7.845` | `7.813` | **`-0.41%`** | `1.0030` |
| **`musl1336`** | `0.9967` | `0.9923` | `0.9973` | `25.342` | `25.221` | **`-0.33%`** | `1.0032` |
| **`raddbg`** | `1.0011` | `0.9958` | `0.9990` | `34.194` | `34.208` | **`-0.10%`** | `0.9993` |
| **`radbin`** | `1.0045` | `0.9927` | `0.9995` | `8.985` | `8.973` | **`-0.05%`** | `0.9999` |
| **`sqlite3`** | `1.0008` | `0.9952` | `0.9998` | `8.365` | `8.353` | **`-0.02%`** | `0.9989` |
| `shell` | `1.0004` | `0.9959` | `1.0013` | `3.163` | `3.167` | `+0.04%` | `0.9982` |
| `lnk` | `1.0025` | `0.9944` | `1.0012` | `11.577` | `11.544` | `+0.12%` | `1.0006` |

## Generated-Program Runtime Speed Paired A/B (`summary/ab_runtime.tsv`)

Compiled with `base` vs `head` `buster-wf-cc-p0`, linked identically (`clang -no-pie`), run via `wf_bench --cpu 2 --pair` (`reps=11` `speedtest1 --size 5 --journal wal --testset mix1` on `/dev/shm`; `reps=15` Lua 5-script suite). **5/6** workloads run faster (`speedtest1` **`-1.37%`**, `lua_calls` **`-1.49%`**), all well within the `<= 2%` gate:

| Workload | Base med (ms) | Head med (ms) | Ratio (after itself) | Delta (after itself) | Ratio (after other) |
|---|---:|---:|---:|---:|---:|
| **`speedtest1`** | `299.950` | `295.845` | `0.9863` | **`-1.37%`** | `0.9873` |
| **`lua_calls`** | `0.613` | `0.604` | `0.9851` | **`-1.49%`** | `0.9892` |
| **`lua_arithmetic`** | `0.534` | `0.532` | `0.9965` | **`-0.35%`** | `1.0021` |
| **`lua_strings`** | `0.261` | `0.260` | `0.9982` | **`-0.18%`** | `1.0009` |
| **`lua_tables`** | `0.545` | `0.544` | `0.9985` | **`-0.15%`** | `1.0041` |
| `lua_closures` | `0.233` | `0.235` | `1.0079` | `+0.79%` | `0.9960` |
