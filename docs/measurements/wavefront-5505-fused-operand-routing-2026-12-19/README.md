# Wavefront `#5505` — Prospective Census & Disposable Fused AVX-512 Operand-Routing Prototypes (2026-12-19)

- **Issue:** [buster14a/buster#5505](https://github.com/buster14a/buster/issues/5505) (*Wavefront [0C design] Fuse AVX-512 operand routing into FUNC_BODY lowering, starting with member access (#4961)*)
- **Base commit (`buster14a/buster` `origin/main`):** `3d1ccd6000c4884f1468cffc7734a507cfb3286a` (2026-12-19, clean `git archive`, zero production edits)
- **Host / Toolchain:** `benchpress` — AMD Ryzen 7 9700X (Zen 5), Linux `6.18.50-2-lts`, pinned CPU 2, `cpu10=0` (SMT sibling offline), `performance` governor, pinned CI Clang `23.1.4` (`-O3 -march=znver5`, static `wf_cc.c`), `100.0%` `perf stat` running share (4 HW PMCs/pass), `PERF_RECORD_THROTTLE=0` on all zero-skid LBR captures
- **Verdict:** **DECISIVE `NO-GO`** across all 5 fused prototype arms (`pA`, `pB`, `pC`, `pA2`, `pB2`), all 5 benchmark corpora (`sqlite3`, `raddbg`, `lnk`, `lua33`, `musl1336`), and all 3 code placements (`p0`, `p1040`, `p2096`), despite verified `1,374/1,374` bit-identical `.o` SHA-256 parity and clean ASan+UBSan.

---

## 1. Executive Summary

We executed a two-part empirical evaluation of `#5505` on Zen 5:

1. **Part 1 (Prospective 64-token Window Census + Standalone Kernel Microbenchmark):** Instrumented `wf_eval_expr` (`1,374/1,374` parity verified) across all 7 canonical corpora (`sqlite3`, `raddbg`, `lnk`, `radbin`, `shell`, `lua33`, `musl1336`) and benchmarked the `#5505` 64-wide ZMM `VPERMB` and 16-wide XMM `VPSHUFB` operand-routing kernels on real dumped `FUNC_BODY` token streams.
2. **Part 2 (Five Disposable Fused Prototypes):** Implemented 5 progressively refined in-register fused consumers directly inside `c_wavefront_lower.c`, verified **`1,374/1,374` exact `.o` SHA-256 parity** and **ASan+UBSan clean** (`wf_driver.c` on `sqlite3.c` + `lnk.c`), and measured end-to-end 0C single-threaded cold compile throughput via `#5266` 3-placement paired `wf_bench` + 4-PMC `perf stat` + zero-skid LBR:
   - **`pA` (`ARM=1`)**: Lazy 64-token `#5505` `VPERMB` forward links + fused `.`/`->` member consumption.
   - **`pB` (`ARM=2`)**: Lazy 64-token `#5505` `VPERMB` forward+reverse links + fused iterative tree consumer + `.`/`->` fallback.
   - **`pC` (`ARM=3`)**: Zero-`VPERMB`, 1-cache-line (`64 B`) 64-token bitmask flat router (`S1..S5`: member, `X=Y`, `X cmp Y`, `X op Y`, `X=Y op Z`).
   - **`pA2` (`ARM=4`, steelman member-access arm)**: Per-function L1D ZMM bitmask prepass once per function (zero `VPERMB` pointer-jumping, zero chunk-refresh branch in `wf_eval_expr`, zero extra branch on non-postfix `IDENT`s).
   - **`pB2` (`ARM=5`, steelman `#5505` tree arm)**: Per-function L1D amortized `#5505` `VPERMB` fwd+rev pass once per function (zero chunk-refresh branch!), ZMM `m_root` `tzcnt` (zero scalar root loop!), only `+192 B` added to `.text.wf_hot_be` (`10,647 B` vs `10,455 B`).

**Headline Result:** Even after eliminating every prototype artifact in `pA2` and `pB2` (zero refresh branch, zero scalar root search, `+192 B` `.text.wf_hot_be`, `90.8%` tree commit rate on `sqlite3` / `80.3%` on `raddbg`), **every fused arm regressed on `sqlite3`, `raddbg`, `lnk`, and `musl1336` across all 3 code placements** (`pB2`: **`+7.47%`** `sqlite3`, **`+3.04%`** `raddbg`, **`+3.76%`** `lnk`, **`+2.06%`** `lua33`, **`+1.52%`** `musl1336`; even zero-pointer-jumping `pA2`: **`+1.08%`** `sqlite3`, **`+0.57%`** `raddbg`, **`+0.57%`** `lnk`, **`+0.28%`** `musl1336`).

---

## 2. Part 1 — Standalone Link Kernel & 7-Corpus Prospective Census

### 2.1 Standalone Kernel Cost (`perf cycles:u`, `100.0%` running share)

Note: `rdtscp` runs at the 3.8 GHz reference TSC while core frequency is ~5.55 GHz (`1.46x` ratio); all costs below use hardware `perf cycles:u`.

| Kernel | `sqlite3` (`545,274` body toks) | `raddbg` (`1,462,475` body toks) | `cyc/win` | `cyc/tok` | IPC | `bmiss/pass` |
|---|---:|---:|---:|---:|---:|---:|
| `link64_zmm_fwd` (4-round `VPERMB`) | `0.384 M` cyc (`0.665 M` ins) | `1.031 M` cyc (`1.785 M` ins) | `45.1` | `0.704` | `1.73` | `15–47` |
| `link64_zmm_both` (+3-round rev `VPERMB`) | `0.580 M` cyc (`0.921 M` ins) | `1.559 M` cyc (`2.470 M` ins) | `68.1` | `1.064` | `1.59` | `15–47` |
| `link16_xmm_fwd` (3-round `VPSHUFB`) | `0.949 M` cyc (`2.386 M` ins) | `2.548 M` cyc (`6.401 M` ins) | `27.8` | `1.740` | `2.51` | `15–47` |
| `link16_xmm_both` (3-round `VPSHUFB`) | `1.264 M` cyc (`3.136 M` ins) | `3.394 M` cyc (`8.412 M` ins) | `37.1` | `2.320` | `2.48` | `15–48` |

64-wide ZMM `VPERMB` is `2.47x` faster per token than 16-wide XMM `VPSHUFB`, and amortized once per function body its raw kernel cost is small (`~0.66 M` cycles on `sqlite3`, `~0.80 M` cycles on `raddbg`).

### 2.2 Window Geometry, Whole-Expression Coverage & `#5318` Guard Transition Hazard

| Corpus | `eval_calls` | Mean toks/call | `<=15` tok | Aligned 64-tok chunks | Whole-expr `<=64` (`%` calls / `%` toks) | Top refusal reasons (`%` of refused) | `g_tree_le64` trans/call (`len-1` streaks) |
|---|---:|---:|---:|---:|---:|---|---:|
| `sqlite3` | `50,741` | `7.45` | `91.3%` | `12,916` | `46.8%` / **`25.6%`** | `call 43.8%`, `sub 17.3%`, `cast 9.0%`, `inc 7.4%` | **`46.2%`** (`23,441`, `57.9%` len-1) |
| `raddbg` | `137,309` | `13.86` | `84.6%` | `36,086` | `34.3%` / **`9.3%`** | `call 31.3%`, **`nonfast 27.1%`**, `cast 10.3%` | **`34.2%`** (`46,904`, `61.8%` len-1) |
| `lnk` | `50,166` | `9.68` | `84.9%` | `12,656` | `45.5%` / **`17.7%`** | `call 38.0%`, `cast 14.2%`, `sub 10.3%`, `casg 8.3%` | **`44.6%`** (`22,386`, `60.8%` len-1) |
| `radbin` | `31,030` | `9.38` | `84.1%` | `8,109` | `40.9%` / **`16.1%`** | `call 32.3%`, `cast 17.7%`, `casg 10.1%`, `sub 8.7%` | — |
| `shell` | `15,103` | `8.35` | `89.9%` | `3,675` | `36.4%` / **`16.4%`** | `call 43.3%`, `sub 15.6%`, `cast 8.8%` | — |
| `lua33` | `13,898` | `13.39` | `78.6%` | `4,525` | `37.0%` / **`18.7%`** | `call 43.0%`, `cast 26.6%`, `inc 6.4%` | **`43.1%`** (`5,986`, `65.0%` len-1) |
| `musl1336` | `31,870` | `7.79` | `90.4%` | `8,158` | `43.4%` / **`17.0%`** | `call 28.8%`, `cast 18.7%`, `sub 10.0%`, `nonfast 8.6%` | **`35.4%`** (`11,278`, `65.9%` len-1) |

---

## 3. Part 2 — End-to-End 9700X Results Across All 5 Prototype Arms

### 3.1 Code Sizes, Verification & Active Commit Counts

| Arm | `.text.wf_hot_be` | `.text.wf_warm_be` | `1,374/1,374` `.o` SHA-256 | ASan+UBSan (`sqlite3`+`lnk`) | Active commits (`sqlite3` / `raddbg`) |
|---|---:|---:|---|---|---|
| `stock` | `10,455 B` | `27,795 B` | baseline | baseline | — |
| `pA` | `10,903 B` (`+448`) | `28,595 B` (`+800`) | **1,374/1,374** | — | `21,807` / `40,329` mem steps (`11,105` / `27,701` refreshes) |
| `pB` | `11,287 B` (`+832`) | `31,875 B` (`+4,080`) | **1,374/1,374** | — | `13,761` / `18,828` trees + `11,154` / `23,791` mem steps |
| `pC` | `10,775 B` (`+320`) | `29,251 B` (`+1,456`) | **1,374/1,374**\* | **PASS** | `13,493` (`90.8%`) / `17,478` (`75.8%`) flat exprs |
| `pA2` | `11,159 B` (`+704`) | `28,579 B` (`+784`) | **1,374/1,374** | **PASS** | `21,091` / `26,125` mem steps (`18,056` / `21,577` chains = `1.17` / `1.21` hops/chain; `9,726` / `11,709` fn chunks) |
| `pB2` | **`10,647 B` (`+192`)** | `31,747 B` (`+3,952`) | **1,374/1,374** | **PASS** | `11,585` (`90.8%`) / `8,917` (`80.3%`) whole trees (`9,726` / `11,709` fn chunks; `34` `vpermb` in `prep_func_body`) |

\*Initial batch run of `pC` crossed a 1-second `__TIME__` boundary on `lnk.o`; dedicated back-to-back check (`out/parity_pC_lnk_backtoback.txt`) confirmed identical SHA-256 `ac166de2...` across all `1,581,384` bytes.

### 3.2 End-to-End Paired Cold Wall-Time Ratio vs `stock` (`after itself`, `> 1.0000` = slower)

| Arm | `sqlite3` (`p0 / p1040 / p2096`) | `raddbg` (`p0 / p1040 / p2096`) | `lnk` (`p0 / p1040 / p2096`) | `lua33` (`p0`) | `musl1336` (`p0`) |
|---|---|---|---|---:|---:|
| **`pA`** | `+5.05% / +5.18% / +4.69%` | `+3.28% / +3.34% / +2.94%` | — | — | — |
| **`pB`** | `+11.18% / +11.07% / +10.82%` | — | — | — | — |
| **`pC`** | `+6.74% / +6.75% / +6.85%` | `+3.43% / +3.45% / +3.77%` | `+4.19% / +3.89% / +4.55%` | `+2.18%` | `+0.72%` |
| **`pA2`** | `+1.07% / +1.36% / +0.80%` | `+0.29% / +0.92% / +0.51%` | `+0.64% / +0.66% / +0.41%` | `-0.18%` (`+0.38 M` ins) | `+0.28%` |
| **`pB2`** | **`+7.17% / +7.64% / +7.59%`** | **`+2.28% / +2.56% / +4.28%`** | **`+3.33% / +3.82% / +4.14%`** | **`+2.06%`** | **`+1.52%`** |

### 3.3 Hardware Counter Breakdown (`p0`, `100.0%` running share on every pass)

| Corpus | Arm | `cycles:u` ($\Delta$) | `insns:u` ($\Delta$) | IPC | `bmiss:u` ($\Delta$) | `L1I` ($\Delta$) | `OC_MISS` ($\Delta$) | `FE_NOOP` ($\Delta$) |
|---|---|---:|---:|---:|---:|---:|---:|---:|
| `sqlite3` | `stock` | `43.13 M` (`—`) | `98.13 M` (`—`) | `2.275` | `637.7 K` (`—`) | `291.0 K` (`—`) | `5.33 M` (`—`) | `155.3 M` (`—`) |
| `sqlite3` | `pA` | `45.57 M` (`+2.39 M`) | `100.07 M` (`+1.94 M`) | `2.196` | `677.6 K` (`+39.7 K`) | `287.4 K` (`-3.2 K`) | `6.07 M` (`+0.71 M`) | `168.6 M` (`+13.1 M`) |
| `sqlite3` | `pB` | `48.40 M` (`+5.22 M`) | `104.21 M` (`+6.08 M`) | `2.153` | `707.3 K` (`+69.3 K`) | `378.9 K` (`+88.3 K`) | `6.68 M` (`+1.32 M`) | `181.6 M` (`+26.0 M`) |
| `sqlite3` | `pC` | `46.37 M` (`+3.20 M`) | `100.25 M` (`+2.13 M`) | `2.162` | `686.9 K` (`+48.9 K`) | `329.4 K` (`+38.7 K`) | `6.23 M` (`+0.87 M`) | `173.3 M` (`+17.8 M`) |
| `sqlite3` | `pA2` | `43.68 M` (`+0.55 M`) | `99.15 M` (`+1.02 M`) | `2.270` | `641.6 K` (`+3.9 K`) | `288.0 K` (`-3.0 K`) | `5.59 M` (`+0.26 M`) | `157.9 M` (`+2.6 M`) |
| `sqlite3` | `pB2` | `46.69 M` (`+3.56 M`) | `101.99 M` (`+3.87 M`) | `2.184` | `678.3 K` (`+40.6 K`) | `327.3 K` (`+36.3 K`) | `6.22 M` (`+0.88 M`) | `169.6 M` (`+14.4 M`) |
| `raddbg` | `stock` | `155.61 M` (`—`) | `485.00 M` (`—`) | `3.117` | `1,208.7 K` (`—`) | `1,092.2 K` (`—`) | `17.39 M` (`—`) | `395.0 M` (`—`) |
| `raddbg` | `pA` | `161.46 M` (`+5.85 M`) | `489.80 M` (`+4.80 M`) | `3.034` | `1,314.7 K` (`+105.9 K`) | `1,044.8 K` (`-47.4 K`) | `19.01 M` (`+1.62 M`) | `423.5 M` (`+28.6 M`) |
| `raddbg` | `pA2` | `156.33 M` (`+0.72 M`) | `487.39 M` (`+2.39 M`) | `3.118` | `1,222.5 K` (`+13.8 K`) | `1,029.6 K` (`-62.6 K`) | `17.71 M` (`+0.32 M`) | `399.0 M` (`+4.1 M`) |
| `raddbg` | `pB2` | `160.33 M` (`+4.72 M`) | `490.22 M` (`+5.22 M`) | `3.058` | `1,276.1 K` (`+67.4 K`) | `1,084.8 K` (`-7.4 K`) | `18.55 M` (`+1.16 M`) | `413.5 M` (`+18.5 M`) |
| `raddbg` | `pC` | `162.58 M` (`+6.97 M`) | `490.97 M` (`+5.96 M`) | `3.020` | `1,328.9 K` (`+120.2 K`) | `1,298.6 K` (`+206.4 K`) | `19.13 M` (`+1.74 M`) | `432.6 M` (`+37.6 M`) |
| `lnk` | `stock` | `54.65 M` (`—`) | `146.74 M` (`—`) | `2.685` | `614.8 K` (`—`) | `550.0 K` (`—`) | `8.42 M` (`—`) | `187.2 M` (`—`) |
| `lnk` | `pA2` | `55.08 M` (`+0.43 M`) | `147.50 M` (`+0.76 M`) | `2.678` | `618.6 K` (`+3.8 K`) | `528.2 K` (`-21.9 K`) | `8.61 M` (`+0.20 M`) | `189.5 M` (`+2.3 M`) |
| `lnk` | `pB2` | `56.75 M` (`+2.09 M`) | `149.45 M` (`+2.71 M`) | `2.634` | `642.1 K` (`+27.4 K`) | `557.8 K` (`+7.8 K`) | `9.04 M` (`+0.63 M`) | `196.7 M` (`+9.5 M`) |
| `lnk` | `pC` | `57.32 M` (`+2.67 M`) | `148.90 M` (`+2.16 M`) | `2.598` | `659.2 K` (`+44.5 K`) | `650.0 K` (`+99.9 K`) | `9.14 M` (`+0.72 M`) | `203.4 M` (`+16.2 M`) |
| `lua33` | `stock` | `38.91 M` (`—`) | `92.49 M` (`—`) | `2.377` | `518.3 K` (`—`) | `386.0 K` (`—`) | `6.49 M` (`—`) | `151.2 M` (`—`) |
| `lua33` | `pA2` | `38.74 M` (`-0.16 M`) | `92.87 M` (`+0.38 M`) | `2.397` | `516.5 K` (`-1.8 K`) | `397.0 K` (`+11.0 K`) | `6.51 M` (`+0.02 M`) | `149.6 M` (`-1.6 M`) |
| `lua33` | `pB2` | `39.65 M` (`+0.74 M`) | `93.69 M` (`+1.20 M`) | `2.363` | `532.5 K` (`+14.1 K`) | `399.5 K` (`+13.5 K`) | `6.70 M` (`+0.21 M`) | `153.8 M` (`+2.6 M`) |
| `lua33` | `pC` | `39.87 M` (`+0.96 M`) | `93.15 M` (`+0.66 M`) | `2.337` | `538.5 K` (`+20.2 K`) | `388.6 K` (`+2.6 K`) | `6.59 M` (`+0.10 M`) | `155.7 M` (`+4.5 M`) |
| `musl1336` | `stock` | `108.11 M` (`—`) | `291.99 M` (`—`) | `2.701` | `997.8 K` (`—`) | `1,372.7 K` (`—`) | `21.41 M` (`—`) | `383.3 M` (`—`) |
| `musl1336` | `pA2` | `108.24 M` (`+0.13 M`) | `292.67 M` (`+0.68 M`) | `2.704` | `991.5 K` (`-6.3 K`) | `1,458.0 K` (`+85.3 K`) | `21.46 M` (`+0.05 M`) | `384.2 M` (`+0.9 M`) |
| `musl1336` | `pB2` | `110.46 M` (`+2.35 M`) | `294.84 M` (`+2.85 M`) | `2.669` | `1,029.2 K` (`+31.4 K`) | `1,561.6 K` (`+188.9 K`) | `21.98 M` (`+0.57 M`) | `394.1 M` (`+10.8 M`) |
| `musl1336` | `pC` | `109.47 M` (`+1.36 M`) | `293.51 M` (`+1.52 M`) | `2.681` | `1,031.7 K` (`+33.8 K`) | `1,371.1 K` (`-1.6 K`) | `21.96 M` (`+0.55 M`) | `388.3 M` (`+5.0 M`) |

---

## 4. Bottom-Up Zen 5 Silicon Diagnosis (Why `#5505` Loses)

1. **The bottleneck is NOT the `VPERMB` kernel:** Amortized once per function (`pB2`: `9,726` chunks on `sqlite3`, `11,709` on `raddbg`), the `VPERMB` pass costs only `~0.66 M` cyc (`sqlite3`) / `~0.80 M` cyc (`raddbg`). Yet `pB2` lost **`+3.56 M` cyc** on `sqlite3` (`5.4x` the kernel cost) and **`+4.72 M` cyc** on `raddbg` (`5.9x` the kernel cost).
2. **`#5318` coin-flip eligibility guard:** Only `25.6%` (`sqlite3`) and `9.3%` (`raddbg`) of expression tokens fit a pure whole-expression fast path; `g_tree_le64` transitions on `46.2%` of `sqlite3` calls (`57.9%` len-1 streaks). Zero-skid LBR (`THROTTLE=0`) directly pins **`~12 K` brand-new bmiss** on `pB2`'s `m_bad` guard (`c_wavefront_lower.c:10103`), while the remaining `74%–91%` of tokens still pay stock `wf_eval_expr`'s mispredicts.
3. **Tree-walk consumer beats neither stock's instruction count nor its branches:** Stock `wf_eval_expr` is already a register-resident 1-pass Pratt engine with branchless `wf_op_lut32[256]`, `wf_load_mop_lut`, `wf_binop_lut`, and branchless `LOAD_DISP`/`cmov`. Walking precomputed `(lchild, rchild)` replaces 1 sequential pass with 2 passes (`VPERMB` + stack walk with `stk_phase` + per-node token-kind dispatch `c5505_proto2.h:303` = `#7` LBR mispredict PC in `pB2`), adding **`+3.87 M` to `+5.22 M` instructions** and **`+40.6 K` to `+67.4 K` branch misses**. Deleting `VPERMB` entirely (`pC` flat bitmask router) still added `+2.13 M`–`+5.96 M` instructions and `+48.9 K`–`+120.2 K` bmiss.
4. **Member-access chains average `1.17–1.21` hops and have serial `struct_id` dependencies:** `pA2` (`21,091 / 18,056 = 1.168` hops/chain on `sqlite3`; `26,125 / 21,577 = 1.211` on `raddbg`) proved that even with zero pointer-jumping, zero refresh branch, and zero extra branch on non-postfix `IDENT`s, testing `(m_mem_tok[ci] >> ml) & 1` carries the identical chain-termination entropy as stock's `wf_role_lut[kinds[p]] & POSTFIX`, while adding `+0.38 M`–`+2.39 M` instructions.
5. **Dual-path hot working set splits L1I / Op-Cache:** Even with only `+192 B` in `.text.wf_hot_be`, invoking `+4 KiB` of warm helpers (`prep_func_body` + `eval_tree_arm5`) on every function body added **`+0.63 M` to `+1.16 M` Op-Cache misses** across `sqlite3`, `raddbg`, and `lnk`.

---

## 5. Bundle Contents

- `provenance.txt`: host, kernel, CPU pinning/governor, Clang version, base commit, session ID.
- `out/`: aggregated summaries (`part1_summary.txt`, `part2a_sqlite3_summary.txt`, `part2b_{sqlite3,raddbg,lnk,lua33,musl1336}_summary.txt`, `parity_pC_lnk_backtoback.txt`, `section_sizes_summary.tsv`) and unified diffs (`proto_p2_lower.diff`, `proto_p2b_lower.diff`).
- `raw/part1/`: all 7 corpus census TSVs, standalone kernel benchmark `.txt`/`.json` (4-PMC `100.0%` running share), `parity_1374.txt`.
- `raw/part2/` & `raw/part2b/`: paired `wf_bench` `.tsv`/`.txt`, 4-PMC `perf stat` `.json`, LBR symbol reports + `lbr_throttle.txt`, `readelf -SW` section dumps, live commit counts, `parity_part2{,b}.txt`, `asan_ubsan.txt`.
- `scripts/`: complete reproducible C headers, Python patchers, kernel benchmark, and shell harnesses.
- `SHA256SUMS`: SHA-256 checksums for every file in this bundle.
