# Wavefront `#5230` / `#5250` Empirical Diagnostic & Zen 5 LBR/IBS Decision Gate (2026-12-17)

Controlled Ryzen 7 9700X (`benchpress`) measurement gate settling **GO / PIVOT / NO-GO** for:
- **#5230** (stack-only local placement in the existing Wavefront lowerer),
- **#5250** (`<12 KB` direct-to-x86 `-O0-wf` dev-tier lowerer),
- **#5098** (`<=12 KB` direct-emit lowering core),
- **#5217 Track B** (optional fast `-O0` stencil tier), and
- **#5298** (Phase 1C single-tier `0C`) / **#5299 Track 2B** (post-floor ceiling breakers).

No second lowering tier was implemented and no temporary flags or instrumentation were merged into `buster14a/buster` `main`.

---

## Executive Verdict (Part C Decision Gate)

| Track / Issue | Verdict | Key Empirical Proof (Ryzen 7 9700X) |
|---|---|---|
| **#5230** (stack-only local placement) | **NO-GO (park/close)** | Cold 3-placement median compile gain is **`-0.56%` to `-2.40%`** (`-0.95%` to `-2.86%` even with compile-time DCE) vs `#5230`'s `>= 10%` gate; `FUNC_BODY` drops only **`-3.4%` to `-6.3%`** vs `>= 15%`. Runtime slowdown (`1.01×–1.10×` on loop/test workloads) wipes out the `0.008–0.527 ms` compile saving at **`0.08–21.7 ms`** break-even (net slower on `bench.sql`, Lua 5 short scripts, `radbin`, and `c-testsuite` 220u). |
| **#5250** (`<12 KB` direct-to-x86 dev tier) | **NO-GO under #2924 -> PIVOT** | **100% of `FUNC_BODY` branch mispredicts** classified via zero-skid Zen 5 IBS Op (`T+NT`) and LBR (`T`): unavoidable **Bucket B** (inherent C-token/AST dispatch) is **`73.6%`** on `sqlite3` and **`65.9%`** on `raddbg` (`69.7%` LBR on `Lua 33u`) — exceeding the `> 65%` PIVOT threshold! **Bucket B+C** is **`80.2%` (`sqlite3`) / `87.9%` (`raddbg`)**, leaving only **`12.7%` / `7.7%` Strict Bucket A** (`19.8%` / `12.1%` generous `A+A?`). Meanwhile `.text.wf_hot_be` is *already* `10.5 KB` and accounts for only **`16%–18%`** of IBS Fetch `IcMiss` (`40%–52%` comes from kept cold C17 escapes). Realistic `#5250` saving is **`-19.7%` FB+ENC (`-9.3%` Cold E2E)** on `sqlite3` and **`-15.3%` FB+ENC (`-5.1%` Cold E2E)** on `raddbg`. Even the **bottom-up physical floor** (`13.9–14.6M` on `sqlite3`, `40.9–41.6M` on `raddbg`) refutes `#5250`'s claimed `7–9M` / `20–26M` by **`1.5×–2.1×`** and caps `raddbg` Cold E2E at `-11.8%` (below the `15%–20%` GO gate). |
| **#5098** (direct-emit `<12 KB` lowerer) | **NO-GO (complete as already landed)** | `.text.wf_hot_be` is already `10,471 B`; `ENCODE` is only `1.56M / 46.55M` (`3.35%`) on `sqlite3` and `4.80M / 187.13M` (`2.56%`) on `raddbg`. Direct-emit cannot breach the Bucket B+C mispredict wall. |
| **#5217 Track B** (fast `-O0` stencil tier) | **NO-GO** | Fails both the `#2924` single-implementation bar and the compile-vs-runtime break-even test. |
| **#5298 Phase 1C** (single-tier `0C`) | **PIVOT / GO** | Directly attacks the measured Top-30 **Bucket B** mispredict sites inside the existing single lowerer: **`#5276`** (dense stmt-class dispatch: ~16% of `sqlite3` `FUNC_BODY` mispredicts), **`#5245`** (branchless atom/postfix & micro-stmt cleanup: ~12%–15%), **`#5277`** (1-deep op/operand cache shortening `kinds[p] -> wf_op_lut32 -> otop` chains), plus **bonus single-tier finding**: right-sizing `used_callee` per function instead of unconditional 4–5 callee pushes recovers `speedtest1`'s **`-2.2%` runtime win** in the default tier! |
| **#5299 Track 2B** (architectural bypasses) | **GO (primary E2E lever)** | Only architectural bypasses (`#5249` warm daemon, `#5289` `import_decls`, `#5288` `--run-tiered` lazy JIT, `#5253` fused in-memory link, `#5261` VAESENC function-body Merkle cache) bypass `LEX/INTERN/PP/FILE_SCOPE` and the Bucket B `FUNC_BODY` token-dispatch wall to deliver multi-× wall-time wins. |

---

## Environment & Provenance

- **Host:** `benchpress` — AMD Ryzen 7 9700X (8C/16T Zen 5, SMT off / isolated core via `wf_bench --pair`, `exclusive.sh` held per command, never across a series)
- **Base commit (`buster14a/buster`):** `972214c8` (clean `main`; disposable patch saved here as [`wf_stack_locals_5230.patch`](wf_stack_locals_5230.patch))
- **Compiler toolchain:** Staged Clang 23.1.4 (`--config Release`, `-O3 -march=znver5 -g`; 3 code placements `p0` / `p1040` / `p2096` for `buster-wf-cc`, plus `buster-wf-nopie` with `-fno-pie -no-pie -g` for zero-skid IBS/LBR attribution)
- **Profiler:** Linux `perf 7.2.9-1` with Zen 5 `ex_ret_brn_misp:u` + LBR (`-b`), `ibs_op/cnt_ctl=1/`, `ibs_fetch/swfilt=1/u`, `ic_cache_fill_l2:u`, `op_cache_hit_miss.op_cache_miss:u`
- **Date:** 2026-12-17 UTC

---

## Part A — Controlled `#5230` Experiment (`--wf-stack-locals`)

### Patch Design & Code-Size Impact (`nm_base_p0.txt`, `nm_toggle_p0.txt`, `nm_forced_p0.txt`)

[`wf_stack_locals_5230.patch`](wf_stack_locals_5230.patch) adds a runtime `--wf-stack-locals` toggle (and optional compile-time DCE `-DBUSTER_WF_FORCE_STACK_LOCALS=1`) to `c_wavefront_base.h`, `c_wavefront_lower.c`, `wf_cc.c`, and `wf_driver.c` that:
1. Forces every local variable and parameter into a fixed `[rbp - off]` frame slot (disabling `wf_callee_regs[0..4]` promotion in `wf_stmt_local_decl_warm`, parameter-to-callee-reg moves, and prologue/epilogue callee-saved register saves in `wf_lower_function`), and
2. Skips `tile->amp_mask[]` scanning and `wf_scan_addr_taken_cold` completely.

| Symbol (`buster-wf-cc-p0`) | `base` | `toggle` | `forced` (DCE) | Delta (`forced` vs `base`) |
|---|---:|---:|---:|---:|
| `wf_scan_addr_taken_cold` | 678 B | 678 B | *(deleted)* | `-678 B` |
| `wf_stmt_local_decl_warm` | 1,452 B | 1,452 B | 1,176 B | `-276 B` |
| `wf_lower_function` | 1,728 B | 1,752 B | 1,080 B | `-648 B` |
| `wf_lower_function_body_fast` | 2,569 B | 2,569 B | 2,569 B | `0 B` |
| `wf_eval_expr` | 4,328 B | 4,328 B | 4,328 B | `0 B` |
| `wf_eval_direct_call_hot` | 1,495 B | 1,495 B | 1,495 B | `0 B` |
| **Total change in lowered code** | — | `+24 B` | `-1,602 B` | `-1,602 B` |

### A.1 Cold Compile Wall Time — 3-Placement Paired Benchmark (`wf_bench --pair`, after-itself, 11 reps/pad)

Receipts: [`partA_wf_bench_pair_p0.txt`](partA_wf_bench_pair_p0.txt), [`partA_wf_bench_pair_p1040.txt`](partA_wf_bench_pair_p1040.txt), [`partA_wf_bench_pair_p2096.txt`](partA_wf_bench_pair_p2096.txt).

| Corpus | `base` 3-pad med (ms) | `toggle --wf-stack-locals` (ms) | Ratio (`p0` / `p1040` / `p2096`) | 3-pad med Δ | `forced` DCE (ms) | `forced` 3-pad med Δ | Same-bin `p0` (`off`→`on`) Δ |
|---|---:|---:|---|---:|---:|---:|---:|
| **`sqlite3`** | 8.371 | 8.168 | `0.9760 / 0.9801 / 0.9702` | **-2.40% (-0.203 ms)** | 8.121 | **-2.86% (-0.238 ms)** | -2.28% (-0.190 ms) |
| **`shell`** | 3.157 | 3.101 | `0.9815 / 0.9889 / 0.9821` | **-1.79% (-0.056 ms)** | 3.101 | **-1.71% (-0.054 ms)** | -1.50% (-0.047 ms) |
| **`raddbg`** | 34.357 | 33.830 | `0.9812 / 0.9928 / 0.9836` | **-1.64% (-0.527 ms)** | 33.803 | **-1.94% (-0.709 ms)** | -1.61% (-0.557 ms) |
| **`radbin`** | 9.588 | 9.469 | `0.9876 / 0.9983 / 0.9861` | **-1.24% (-0.119 ms)** | 9.457 | **-1.23% (-0.137 ms)** | -0.82% (-0.079 ms) |
| **`lnk`** | 12.094 | 11.877 | `0.9808 / 0.9931 / 0.9815` | **-1.85% (-0.217 ms)** | 11.863 | **-1.77% (-0.228 ms)** | -1.13% (-0.135 ms) |
| **`Lua 33u`** | 7.838 | 7.769 | `0.9866 / 0.9988 / 0.9839` | **-1.34% (-0.069 ms)** | 7.702 | **-1.74% (-0.136 ms)** | -1.21% (-0.095 ms) |
| **`musl 1,336u`** | 25.084 | 24.998 | `0.9878 / 1.0003 / 0.9944` | **-0.56% (-0.086 ms)** | 24.820 | **-0.95% (-0.294 ms)** | -0.63% (-0.159 ms) |

**Result vs `#5230` gate:** Every single corpus is **4×–18× below** `#5230`'s `>= 10%` cold compile gate, even with compile-time DCE.

### A.2 Warm `--perf-stages`, `mops`, `.text` Bytes, `insns/body-tok`, and Microarchitectural Counters

Receipts: [`partA_perf_stages_5tu.txt`](partA_perf_stages_5tu.txt), [`partA_batch_and_census.txt`](partA_batch_and_census.txt), [`partA_cold_perf_7corpora.txt`](partA_cold_perf_7corpora.txt), [`partA_runtime_rad_ctest.txt`](partA_runtime_rad_ctest.txt) (clean musl `.text` check).

| Corpus (`body_toks`) | Variant | Warm Total (`M cyc`) | `FUNC_BODY` (`M cyc`, Δ) | `ENCODE` (`M cyc`) | `ELF_WRITE` (`M cyc`) | `FB_INS` (`M`) | `insns / body-tok` | `FB_BMISS` (`K`) | `FB_L1I` (`K`) | `FB_FE_NOOP` (`M`) | `FB_BE_STAL` (`M`) | `mops` (Δ) | `.text` B (Δ) |
|---|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| **`sqlite3`** (`542,731`) | `base` | 42.291 | 20.409 | 1.561 | 0.203 | 45.827 | 84.44 | 366.35 | 147.16 | 92.814 | 5.746 | 303,876 | 1,537,189 |
| | `toggle_off` (ctrl) | 42.219 | 20.266 | 1.567 | 0.202 | 45.828 | 84.44 | 364.05 | 144.06 | 91.898 | 5.572 | 303,876 | 1,537,189 |
| | `toggle_on` | 41.121 | 19.210 (**-5.9%** / -5.2% sb) | 1.574 | 0.204 | 45.335 | 83.53 | 334.57 (-8.7%) | 134.88 | 84.340 | 5.670 | 302,281 (-0.52%) | 1,663,800 (**+8.24%**) |
| | `forced` | 41.035 | 19.116 (**-6.3%**) | 1.582 | 0.217 | 44.902 | 82.73 | 334.95 (-8.6%) | 139.60 | 84.704 | 5.606 | 302,281 (-0.52%) | 1,663,800 (+8.24%) |
| **`shell`** (`149,328`) | `base` | 14.463 | 5.863 | 0.504 | 0.136 | 14.740 | 98.71 | 90.77 | 57.08 | 25.715 | 2.150 | 85,986 | 440,753 |
| | `toggle_on` | 14.193 | 5.585 (**-4.7%**) | 0.508 | 0.134 | 14.638 | 98.03 | 83.14 (-8.4%) | 52.84 | 23.760 | 2.167 | 86,566 (+0.67%) | 477,354 (**+8.30%**) |
| | `forced` | 14.216 | 5.571 (**-5.0%**) | 0.507 | 0.137 | 14.536 | 97.34 | 83.50 (-8.0%) | 54.25 | 23.744 | 2.176 | 86,566 (+0.67%) | 477,354 (+8.30%) |
| **`raddbg`** (`1,456,631`) | `base` | 151.371 | 58.087 | 4.800 | 1.281 | 172.981 | 118.75 | 595.67 | 651.49 | 225.084 | 45.687 | 967,440 | 5,477,636 |
| | `toggle_on` | 149.216 | 56.031 (**-3.5%**) | 4.768 | 1.264 | 169.818 | 116.58 | 562.42 (-5.6%) | 642.57 | 218.368 | 44.291 | 960,123 (-0.76%) | 5,545,915 (**+1.25%**) |
| | `forced` | 148.987 | 56.086 (**-3.4%**) | 4.781 | 1.273 | 169.098 | 116.09 | 567.97 (-4.7%) | 711.43 | 216.711 | 43.837 | 960,123 (-0.76%) | 5,545,915 (+1.25%) |
| **`radbin`** (`405,818`) | `base` | 43.595 | 13.743 | 1.031 | 0.108 | 45.267 | 111.55 | 147.10 | 149.59 | 52.777 | 7.781 | 238,018 | 1,284,921 |
| | `toggle_on` | 43.345 | 13.282 (**-3.4%**) | 1.030 | 0.111 | 44.569 | 109.83 | 136.90 (-6.9%) | 148.13 | 50.288 | 7.935 | 236,258 (-0.74%) | 1,315,752 (**+2.40%**) |
| | `forced` | 43.150 | 13.205 (**-3.9%**) | 1.045 | 0.108 | 44.329 | 109.23 | 136.24 (-7.4%) | 158.62 | 49.636 | 8.058 | 236,258 (-0.74%) | 1,315,752 (+2.40%) |
| **`lnk`** (`554,197`) | `base` | 55.848 | 22.848 | 1.603 | 0.188 | 63.312 | 114.24 | 288.96 | 296.46 | 98.664 | 9.926 | 355,442 | 1,892,769 |
| | `toggle_on` | 55.010 | 21.849 (**-4.4%**) | 1.590 | 0.192 | 62.421 | 112.63 | 266.34 (-7.8%) | 285.48 | 92.793 | 9.994 | 348,603 (-1.92%) | 1,936,056 (**+2.29%**) |
| | `forced` | 54.707 | 21.842 (**-4.4%**) | 1.598 | 0.189 | 62.040 | 111.95 | 268.01 (-7.3%) | 317.00 | 93.481 | 9.718 | 348,603 (-1.92%) | 1,936,056 (+2.29%) |

**Batch corpora (`Lua 33u` and `musl 1,336u` — warm `--bench-batch` + cold `perf stat`):**

| Corpus (`body_toks`) | Variant | Warm batch (ms) | `lower+enc` (ms) | `elf+write` (ms) | Cold `cycles` / `cycles:u` (`M`) | Cold `insns:u` (`M`) | Cold `bmiss:u` (`K`) | Cold `L1I` (`K`) / `OC_MISS` (`M`) | `FE_NOOP` / `BE_STAL` (`M`) | `mops` (Δ) | `.text` B (Δ) |
|---|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| **`Lua 33u`** (`194,944`) | `base` | 7.121 | 2.225 | 0.113 | 44.28 / 39.63 | 94.17 | 528.8 | 1,449 / 6.46 | 152.34 / 38.70 | 86,536 | 406,580 |
| | `toggle_on` | 7.126 | 2.177 (-2.2%) | 0.114 | 43.57 / 39.05 | 93.85 | 514.2 (-2.8%) | 1,446 / 6.28 | 147.67 / 39.49 | 82,367 (-4.82%) | 438,941 (+7.96%) |
| | `forced` | 7.059 | 2.169 (-2.5%) | 0.112 | 43.17 / 38.71 | 93.71 | 509.0 (-3.7%) | — | — | 82,367 (-4.82%) | 438,941 (+7.96%) |
| **`musl 1,336u`** (`296,188`) | `base` | 23.633 | 6.373 | 1.853 | 141.61 / 113.28 | 301.55 | 1,041.5 | 5,779 / 20.37 | 371.65 / 136.03 | 274,670 | 1,198,584 |
| | `toggle_on` | 23.563 | 6.222 (-2.4%) | 1.871 | 138.40 / 111.03 | 301.38 | 1,009.3 (-3.1%) | 5,944 / 20.40 | 365.57 / 136.84 | 262,135 (-4.56%) | 1,238,852 (+3.36%) |
| | `forced` | 23.599 | 6.226 (-2.3%) | 1.944 | 137.88 / 111.33 | 301.11 | 1,009.2 (-3.1%) | — | — | 262,135 (-4.56%) | 1,238,852 (+3.36%) |

**Testing `#5230` comment 1's prediction:** Disabling callee-saved locals slightly **decreased** total `mops` on 6 of 7 corpora (`-0.52%` to `-4.82%`; `+0.67%` on `shell`) because eliminating 4–5 prologue `PUSH` + 4–5 epilogue `LOAD_DISP` mops per function outweighed added body `LOAD_DISP`/`STORE_DISP` mops. Meanwhile `.text` expanded **`+1.25%` to `+8.30%`** due to wider `[rbp - disp]` encodings, `ENCODE` stayed flat (`±0.8%`), and `FUNC_BODY` mispredicts dropped only **`-5.6%` to `-8.7%`** — yielding a real but tiny `-0.56%` to `-2.40%` cold compile speedup.

### A.3 Functional Correctness (`wf_gates`) & Generated-Code Runtime / Break-Even

- **Correctness (`partA_wf_gates_stack_locals.txt`):** Full **9/9 `wf_gates` PASS** in `40.89s` under `-DBUSTER_WF_FORCE_STACK_LOCALS=1`: `build`, `self`, `tile`, `ctest` (220/220), `sqlite` (sys0 + cli14 byte-equal vs clang -O0), `lua` (33u × 3 link orders × 5 scripts byte-equal), `musl` (1,336/1,336 + run set), `rad` (5/5 + 8/8 official tests byte-equal), `san` (ASan+UBSan + `BUSTER_WF_CHECK_LABELS`).
- **Paired Runtime Benchmarks (`partA_runtime_sqlite_lua.txt`, `partA_runtime_rad_ctest.txt`):** All outputs & verification hashes (`speedtest1`: `7557766 d92a981482b6a2f1d39e2dcd1688a3192e6c1042b9160681`, `radbin`: `6,524,896 B` `.rdi`, `radlink` `/BREPRO`, Lua & SQLite outputs) verified byte-equal.

| Workload | Compile Δ (`stack - base`) | `base` Run (ms) | `--wf-stack-locals` Run (ms) | `clang -O0` Run (ms) | Slowdown (`stack/base`) | Net `compile + run` Δ (ms) | Break-Even Runtime (ms) |
|---|---:|---:|---:|---:|---:|---:|---:|
| **SQLite `speedtest1 --size 25 --memdb`** | -0.203 ms | 712.512 | 697.002 | 617.000 | **0.9782×** *(2.2% faster!)* | -15.713 | N/A\* |
| **SQLite `bench.sql` (40K rows)** | -0.259 ms | 75.205 | 76.102 | 62.229 | **1.0119×** | **+0.638** *(slower)* | **21.71 ms** |
| **SQLite `short.sql` (1K smoke)** | -0.259 ms | 1.431 | 1.436 | 1.204 | **1.0035×** | -0.254 | 74.13 ms |
| **Lua 5 short gate scripts (sum)** | -0.069 ms | 2.209 | 2.295 | 2.362 | **1.0389×** | **+0.017** *(slower)* | **1.77 ms** |
| **Lua `arith_heavy`** | -0.069 ms | 33.711 | 35.691 | 38.133 | **1.0587×** | **+1.911** *(slower)* | **1.17 ms** |
| **Lua `calls_heavy` (`fib(28)`)** | -0.069 ms | 19.404 | 21.260 | 25.118 | **1.0957×** | **+1.787** *(slower)* | **0.72 ms** |
| **Lua `closures_heavy`** | -0.069 ms | 30.246 | 32.643 | 35.245 | **1.0793×** | **+2.328** *(slower)* | **0.87 ms** |
| **Lua `tables_heavy`** | -0.069 ms | 22.290 | 22.803 | 21.767 | **1.0230×** | **+0.444** *(slower)* | **3.00 ms** |
| **Lua `strings_heavy`** | -0.069 ms | 18.213 | 17.611 | 18.675 | **0.9669×** *(3.3% faster!)* | -0.671 | N/A\* |
| **RAD `radbin --rdi raddbg_ref`** | -0.119 ms | 678.449 | 712.904 | 566.560 | **1.0508×** | **+34.336** *(slower)* | **2.34 ms** |
| **RAD `radlink /BREPRO` (7 COFF)** | -0.217 ms | 1.948 | 1.958 | 1.749 | **1.0051×** | -0.207 | 42.27 ms |
| **`c-testsuite` 220u (batch + run all 220)** | -0.008 ms | 65.647 | 72.039 | — | **1.0974×** | **+6.384** *(slower)* | **0.08 ms** |

\* **Bonus single-tier finding:** Why were `speedtest1` (`0.9782×`) and `Lua strings_heavy` (`0.9669×`) *faster* with `--wf-stack-locals`? Because `base` unconditionally saves/restores 4–5 callee-saved registers in every function prologue/epilogue (`body_len > 32 ? 5 : 4` in `wf_lower_function`), even when a call-heavy function allocates 0–1 register locals, while `--wf-stack-locals` still keeps expression temporaries in scratch registers (`RAX..R11`). Fixing `used_callee` to save only the callee-saved registers actually allocated captures this `-2.2%` runtime win **inside the default single tier** without giving up register locals on loop-heavy workloads (`Lua` heavy geomean `1.0437×`, `radbin` `1.0508×`, `c-testsuite` `1.0974×`).
- **Implication for `#5250`:** `--wf-stack-locals` retains `wf_eval_expr`'s register temporaries and operand folding (`1.00×–1.10×`). A stripped single-accumulator `#5250` tier would incur a substantially larger slowdown (`~1.2×–2×`), pushing break-even even lower while delivering negligible net dev-loop benefit.

---

## Part B — Zen 5 LBR / IBS Op / IBS Fetch Attribution of `FUNC_BODY`

Captured on clean `main` (`972214c8`, `base/buster-wf-nopie`, `-O3 -march=znver5 -g`) across `sqlite3.c`, `raddbg_main.c`, and `Lua 33u`. Zen 5 macro-op fusion shifts `IbsOpRip` onto the fused `cmp`/`test` ahead of `jcc`; [`scripts/extract_partB_v2.py`](scripts/extract_partB_v2.py) normalizes fused `BrnRet=1` PCs forward onto their exact `jcc` PC (`31,963` aligned on `sqlite3`, `35,557` on `raddbg`) and symbolizes 100% of PCs via `llvm-symbolizer --output-style=JSON --inlines` + `objdump -d`. Stage validation matches `--perf-stages` within `0.6%` (`FUNC_BODY` share of all compile mispredicts: `57.95%` IBS / `57.09%` LBR vs `57.4%` `--perf-stages` on `sqlite3`; `48.1%` LBR vs `47.8%` on `raddbg`).

Reproducible 100%-coverage classification script: [`partB/classify_buckets.py`](partB/classify_buckets.py) -> [`partB/bucket_summary.txt`](partB/bucket_summary.txt), [`partB/ibsf_hot_vs_cold.tsv`](partB/ibsf_hot_vs_cold.tsv), [`partB/ceiling_model.txt`](partB/ceiling_model.txt).

### B.1 100% `FUNC_BODY` Branch-Mispredict Classification (IBS Op All-Branches [T+NT] & LBR [Taken])

| Corpus (`FUNC_BODY` PCs) | Bucket | IBS Op `misp` (T+NT) | IBS Share | LBR `misp` (Taken) | LBR Share |
|---|---|---:|---:|---:|---:|
| **`sqlite3.c`** (`1,053` PCs; `366.35K` HW misp) | **Strict A** (deleted by `#5250`) | 160 / 1,260 | **12.70%** | 1,967 / 14,722 | **13.36%** |
| | **Borderline A?** (fast-path shortcuts / combined guards) | 90 / 1,260 | 7.14% | 1,080 / 14,722 | 7.34% |
| | *Generous Upper Bound (`A + A?`)* | *250 / 1,260* | ***19.84%*** | *3,047 / 14,722* | ***20.70%*** |
| | **Bucket B** (inherent C-token / AST control flow) | 927 / 1,260 | **73.57%** | 10,820 / 14,722 | **73.50%** |
| | **Bucket C** (cold C17 escapes kept by `#5250`) | 83 / 1,260 | 6.59% | 855 / 14,722 | 5.81% |
| | ***Unavoidable Floor (`B + C`)*** | ***1,010 / 1,260*** | ***80.16%*** | ***11,675 / 14,722*** | ***79.30%*** |
| **`raddbg_main.c`** (`1,166` PCs; `595.67K` HW misp) | **Strict A** (deleted by `#5250`) | 32 / 414 | **7.73%** | 694 / 7,533 | **9.21%** |
| | **Borderline A?** (fast-path shortcuts / combined guards) | 18 / 414 | 4.35% | 289 / 7,533 | 3.84% |
| | *Generous Upper Bound (`A + A?`)* | *50 / 414* | ***12.08%*** | *983 / 7,533* | ***13.05%*** |
| | **Bucket B** (inherent C-token / AST control flow) | 273 / 414 | **65.94%** | 4,806 / 7,533 | **63.80%** |
| | **Bucket C** (cold C17 escapes kept by `#5250`) | 91 / 414 | 21.98% | 1,744 / 7,533 | 23.15% |
| | ***Unavoidable Floor (`B + C`)*** | ***364 / 414*** | ***87.92%*** | ***6,550 / 7,533*** | ***86.95%*** |
| **`Lua 33u`** (`894` PCs; 5 reps) | **Strict A** / **Borderline A?** / *`A+A?`* | *(26 IBS samp)* | *(3.9% / 7.7%)* | 715 / 228 / *943* | **14.28%** / 4.55% / ***18.84%*** |
| | **Bucket B** / **Bucket C** / ***`B+C`*** | *(23 / 0 / 23)* | *(88.5%)* | 3,490 / 573 / ***4,063*** | **69.72%** / 11.45% / ***81.16%*** |

**Cross-check with Part A:** Part A (`--wf-stack-locals`) deleted `amp_mask`, callee-saved reg promotion, and param-to-callee-reg placement — roughly ~60–70% of Strict Bucket A — and measured `-8.1%` (`sqlite3`) / `-5.6%` (`raddbg`) fewer `FUNC_BODY` HW mispredicts, matching Part B's `12.7%` / `7.7%` Strict Bucket A ceiling!

### B.2 Top 30 Mispredicted Branch PCs — `sqlite3.c` (`partB/top30_annotated_sqlite3.tsv`)

Top 30 = **53.49%** of all `FUNC_BODY` mispredicts: **26 Bucket B**, **2 Borderline A?**, and **only 2 Strict Bucket A** (`#29` and `#30`).

| # | PC | Function | IBS `misp` (T/NT) | IBS % (Cum) | LBR `misp` (%) | Bucket | C Source Location | C Statement / Condition |
|---:|---|---|---:|---:|---:|:---:|---|---|
| 1 | `0x4a3899` | `wf_lower_function_body_fast` | 97 (38/59) | 7.70% (7.7%) | 906 (6.15%) | **B** | `c_wavefront_lower.c:13603` | `if (k == WF_TOK_IDENT)` (stmt dispatch) |
| 2 | `0x4a42ec` | `wf_eval_expr` | 52 (27/25) | 4.13% (11.8%) | 662 (4.50%) | **B** | `c_wavefront_lower.c:7618` | `if (k == WF_TOK_IDENT)` (expr atom) |
| 3 | `0x4a44e1` | `wf_eval_expr` | 44 (20/24) | 3.49% (15.3%) | 416 (2.83%) | **B** | `c_wavefront_lower.c:7646` | `if ((wf_role_lut[k1] & ROLE_POSTFIX) == 0u) goto wf_infix;` |
| 4 | `0x4a44b2` | `wf_eval_expr` | 36 (27/9) | 2.86% (18.2%) | 455 (3.09%) | **B** | `c_wavefront_lower.c:7623` | `if (k1 == WF_TOK_LPAREN)` (direct call atom) |
| 5 | `0x4a4668` | `wf_eval_expr` | 34 (16/18) | 2.70% (20.9%) | 348 (2.36%) | **B** | `c_wavefront_lower.c:7758` | `if ((push_op \| otop) == 0u) break;` (expr end) |
| 6 | `0x4a3d3e` | `wf_lower_function_body_fast` | 32 (17/15) | 2.54% (23.4%) | 340 (2.31%) | **B** | `c_wavefront_lower.c:13716` | `else if (((k - KW_IF) & ~2u) == 0u)` (`if`/`while`) |
| 7 | `0x4a3af3` | `wf_lower_function_body_fast` | 30 (16/14) | 2.38% (25.8%) | 324 (2.20%) | **B** | `c_wavefront_lower.c:13603` | `else if (k == WF_TOK_RBRACE)` (`0x13` stmt dispatch) |
| 8 | `0x4a38d0` | `wf_lower_function_body_fast` | 27 (10/17) | 2.14% (27.9%) | 179 (1.22%) | **A?** | `c_wavefront_lower.c:13618` | `if (k1 == WF_TOK_ASSIGN && ...)` (micro-stmt shortcut) |
| 9 | `0x4a42f5` | `wf_eval_expr` | 22 (8/14) | 1.75% (29.7%) | 184 (1.25%) | **B** | `c_wavefront_lower.c:7618` | `if (k == WF_TOK_INT)` (`0x2` expr atom) |
| 10 | `0x4a3e84` | `wf_lower_function_body_fast` | 21 (6/15) | 1.67% (31.3%) | 135 (0.92%) | **B** | `c_wavefront_lower.c:13755` | `else if (k == WF_TOK_LPAREN)` (`0x10` stmt dispatch) |
| 11 | `0x4a50b6` | `wf_eval_expr` | 20 (9/11) | 1.59% (32.9%) | 162 (1.10%) | **B** | `c_wavefront_lower.c:7709` | `while ((wf_role_lut[kinds[p]] & ROLE_POSTFIX) != 0u)` |
| 12 | `0x4a4872` | `wf_eval_expr` | 20 (15/5) | 1.59% (34.5%) | 161 (1.09%) | **B** | `c_wavefront_lower.c:7805` | `if (tok == WF_TOK_ASSIGN)` (assign vs binary ALU) |
| 13 | `0x4a46ba` | `wf_eval_expr` | 20 (7/13) | 1.59% (36.1%) | 146 (0.99%) | **B** | `c_wavefront_lower.c:7784` | `if ((d_osp & 0x3fu) != 0u)` (op-stack pop depth) |
| 14 | `0x4a5568` | `wf_eval_direct_call_hot` | 18 (12/6) | 1.43% (37.5%) | 393 (2.67%) | **A?** | `c_wavefront_lower.c:5598` | `if ((ak1 - RPAREN) * (ak1 - COMMA) == 0u)` (1-tok arg fast path) |
| 15 | `0x4a3e7f` | `wf_lower_function_body_fast` | 17 (9/8) | 1.35% (38.9%) | 201 (1.37%) | **B** | `c_wavefront_lower.c:13755` | `else if (k == WF_TOK_KW_RETURN)` (`0x52` hoisted above `(`) |
| 16 | `0x4a55a8` | `wf_eval_direct_call_hot` | 16 (11/5) | 1.27% (40.2%) | 228 (1.55%) | **B** | `c_wavefront_lower.c:5622` | `if (ak1 == WF_TOK_RPAREN) goto wf_call_emit;` (arg `,` vs `)`) |
| 17 | `0x4a50c2` | `wf_eval_expr` | 16 (7/9) | 1.27% (41.4%) | 218 (1.48%) | **B** | `c_wavefront_lower.c:7714` | `if (pk == WF_TOK_ARROW \|\| pk == WF_TOK_DOT)` |
| 18 | `0x4a46b0` | `wf_eval_expr` | 15 (8/7) | 1.19% (42.6%) | 397 (2.70%) | **B** | `c_wavefront_lower.c:7781` | `while (otop > thresh)` (precedence climbing) |
| 19 | `0x4a556d` | `wf_eval_direct_call_hot` | 13 (8/5) | 1.03% (43.7%) | 213 (1.45%) | **B** | `c_wavefront_lower.c:5602` | `if (ak == WF_TOK_IDENT)` (call-arg atom) |
| 20 | `0x4a4306` | `wf_eval_expr` | 13 (3/10) | 1.03% (44.7%) | 209 (1.42%) | **B** | `c_wavefront_lower.c:7655` | `if ((wf_role_lut[k] & ROLE_UNARY) != 0u)` |
| 21 | `0x4a46df` | `wf_eval_expr` | 13 (7/6) | 1.03% (45.7%) | 166 (1.13%) | **B** | `c_wavefront_lower.c:7793` | `if ((op_packed & 0x180u) == 0u)` (binop vs unary/sc) |
| 22 | `0x4a43a6` | `wf_eval_expr` | 13 (10/3) | 1.03% (46.7%) | 125 (0.85%) | **B** | `c_wavefront_lower.c:7666` | `k1 == WF_TOK_IDENT && ...` (`(type)` cast lookahead) |
| 23 | `0x4a4ef4` | `wf_eval_expr` | 13 (6/7) | 1.03% (47.8%) | 123 (0.84%) | **B** | `c_wavefront_lower.c:7934` | `if ((push_op & 0x80u) != 0u)` (short-circuit `&&`/`\|\|`/`?:`) |
| 24 | `0x4a4640` | `wf_eval_expr` | 12 (7/5) | 0.95% (48.7%) | 128 (0.87%) | **B** | `c_wavefront_lower.c:7744` | `d_osp >= 0x01000000u` (paren depth check) |
| 25 | `0x4a3bd4` | `wf_lower_function_body_fast` | 11 (8/3) | 0.87% (49.6%) | 210 (1.43%) | **B** | `c_wavefront_lower.c:13684` | `fr.kind == 1` (`}` closing `if`) |
| 26 | `0x4a4f63` | `wf_eval_expr` | 11 (7/4) | 0.87% (50.5%) | 84 (0.57%) | **B** | `c_wavefront_lower.c:7977` | `if (otop != 0u)` (push op onto stack) |
| 27 | `0x4a467c` | `wf_eval_expr` | 10 (7/3) | 0.79% (51.3%) | 165 (1.12%) | **B** | `c_wavefront_lower.c:7760` | `if (push_op < 0x100000u)` (regular infix vs `,`/`:`/`?`) |
| 28 | `0x4a3bdb` | `wf_lower_function_body_fast` | 10 (7/3) | 0.79% (52.1%) | 158 (1.07%) | **B** | `c_wavefront_lower.c:13684` | `kinds[p] == WF_TOK_KW_ELSE` (`} else`) |
| 29 | `0x49eaae` | `wf_is_addr_taken_slow_cold` | 9 (4/5) | 0.71% (52.8%) | 92 (0.62%) | **A** | `c_wavefront_lower.c:8168` | `if (at_ids[i] == id)` (addr-taken table lookup) |
| 30 | `0x4a57b4` | `wf_eval_direct_call_hot` | 9 (4/5) | 0.71% (53.5%) | 72 (0.49%) | **A** | `c_wavefront_lower.c:5691` | `if (call_dst != WF_REG_RAX)` (register targeting) |

### B.3 Top 30 Mispredicted Branch PCs — `raddbg_main.c` (`partB/top30_annotated_raddbg.tsv`)

Top 30 = **48.07%** of all `FUNC_BODY` mispredicts: **24 Bucket B**, **3 Bucket C**, **2 Borderline A?**, and **only 1 Strict Bucket A** (`#10` `wf_scan_addr_taken_cold`).

| # | PC | Function | IBS `misp` (T/NT) | IBS % (Cum) | LBR `misp` (%) | Bucket | C Source Location | C Statement / Condition |
|---:|---|---|---:|---:|---:|:---:|---|---|
| 1 | `0x4a42ec` | `wf_eval_expr` | 16 (9/7) | 3.86% (3.9%) | 274 (3.64%) | **B** | `c_wavefront_lower.c:7618` | `if (k == WF_TOK_IDENT)` (expr atom) |
| 2 | `0x4a3899` | `wf_lower_function_body_fast` | 15 (8/7) | 3.62% (7.5%) | 318 (4.22%) | **B** | `c_wavefront_lower.c:13603` | `if (k == WF_TOK_IDENT)` (stmt dispatch) |
| 3 | `0x4a44e1` | `wf_eval_expr` | 10 (4/6) | 2.42% (9.9%) | 189 (2.51%) | **B** | `c_wavefront_lower.c:7646` | `if ((wf_role_lut[k1] & ROLE_POSTFIX) == 0u) goto wf_infix;` |
| 4 | `0x4a4668` | `wf_eval_expr` | 10 (7/3) | 2.42% (12.3%) | 125 (1.66%) | **B** | `c_wavefront_lower.c:7758` | `if ((push_op \| otop) == 0u) break;` |
| 5 | `0x4a50b6` | `wf_eval_expr` | 10 (6/4) | 2.42% (14.7%) | 87 (1.15%) | **B** | `c_wavefront_lower.c:7709` | `while ((wf_role_lut[kinds[p]] & ROLE_POSTFIX) != 0u)` |
| 6 | `0x4a467c` | `wf_eval_expr` | 10 (1/9) | 2.42% (17.1%) | 69 (0.92%) | **B** | `c_wavefront_lower.c:7760` | `if (push_op < 0x100000u)` |
| 7 | `0x4a46b0` | `wf_eval_expr` | 9 (4/5) | 2.17% (19.3%) | 178 (2.36%) | **B** | `c_wavefront_lower.c:7781` | `while (otop > thresh)` |
| 8 | `0x4a42f5` | `wf_eval_expr` | 9 (6/3) | 2.17% (21.5%) | 83 (1.10%) | **B** | `c_wavefront_lower.c:7618` | `if (k == WF_TOK_INT)` |
| 9 | `0x4a44b2` | `wf_eval_expr` | 8 (5/3) | 1.93% (23.4%) | 216 (2.87%) | **B** | `c_wavefront_lower.c:7623` | `if (k1 == WF_TOK_LPAREN)` |
| 10 | `0x49e6c4` | `wf_scan_addr_taken_cold` | 8 (3/5) | 1.93% (25.4%) | 106 (1.41%) | **A** | `c_wavefront_lower.c:12404` | `while (bits != 0u)` (`amp_mask` scan) |
| 11 | `0x4a4fcf` | `wf_eval_expr` | 6 (0/6) | 1.45% (26.8%) | 43 (0.57%) | **B** | `c_wavefront_lower.c:7753` | `while (ik == WF_TOK_RPAREN && ...)` |
| 12 | `0x4232c6` | `wf_init_local_mem_cold` | 6 (3/3) | 1.45% (28.3%) | 24 (0.32%) | **C** | `c_wavefront_lower.c:9469` | `t_is_st` struct aggregate-init check |
| 13 | `0x4a3af3` | `wf_lower_function_body_fast` | 5 (1/4) | 1.21% (29.5%) | 120 (1.59%) | **B** | `c_wavefront_lower.c:13603` | `else if (k == WF_TOK_RBRACE)` |
| 14 | `0x4a50e3` | `wf_eval_expr` | 5 (2/3) | 1.21% (30.7%) | 100 (1.33%) | **B** | `c_wavefront_lower.c:7717` | `is_arr` (`->` vs `.` check) |
| 15 | `0x41ef65` | `wf_call_scan_args_slow_cold` | 5 (5/0) | 1.21% (31.9%) | 93 (1.23%) | **B** | `c_wavefront_c17_cold.c:3206` | `while (bits != 0u)` (comma scan in multi-arg call) |
| 16 | `0x4a512c` | `wf_eval_expr` | 5 (3/2) | 1.21% (33.1%) | 89 (1.18%) | **B** | `c_wavefront_lower.c:959` | `if (c->full_key == fkey)` (`wf_member_lookup`) |
| 17 | `0x4a49fd` | `wf_eval_expr` | 5 (3/2) | 1.21% (34.3%) | 74 (0.98%) | **A?** | `c_wavefront_lower.c:7853` | fast ALU/CMP eligibility guard |
| 18 | `0x41de81` | `wf_emit_call_full_cold` | 5 (1/4) | 1.21% (35.5%) | 59 (0.78%) | **C** | `c_wavefront_c17_cold.c:3438` | `single_tok ? kinds[as] : 0u` (struct-by-val call) |
| 19 | `0x4a3d3e` | `wf_lower_function_body_fast` | 5 (1/4) | 1.21% (36.7%) | 57 (0.76%) | **B** | `c_wavefront_lower.c:13716` | `if`/`while` stmt dispatch |
| 20 | `0x41ef7f` | `wf_call_scan_args_slow_cold` | 5 (2/3) | 1.21% (37.9%) | 49 (0.65%) | **B** | `c_wavefront_c17_cold.c:3214` | `if (pdepths[cm] == arg_pd && bdepths[cm] == arg_bd)` |
| 21 | `0x49efde` | `wf_stmt_local_decl_warm` | 5 (1/4) | 1.21% (39.1%) | 44 (0.58%) | **B** | `c_wavefront_lower.c:13373` | `if (pk == WF_TOK_STAR)` (pointer decl) |
| 22 | `0x4a5568` | `wf_eval_direct_call_hot` | 5 (2/3) | 1.21% (40.3%) | 41 (0.54%) | **A?** | `c_wavefront_lower.c:5598` | 1-token call-arg fast path |
| 23 | `0x4a38c7` | `wf_lower_function_body_fast` | 4 (1/3) | 0.97% (41.3%) | 103 (1.37%) | **B** | `c_wavefront_lower.c:13614` | `if (wf_bind_sym_kind(lb) == WF_SYM_TYPEDEF)` |
| 24 | `0x4a43c3` | `wf_eval_expr` | 4 (3/1) | 0.97% (42.3%) | 67 (0.89%) | **B** | `c_wavefront_lower.c:7666` | cast lookahead `ROLE_AFTER_TDEF` |
| 25 | `0x4a4644` | `wf_eval_expr` | 4 (4/0) | 0.97% (43.2%) | 65 (0.86%) | **B** | `c_wavefront_lower.c:7744` | `ik == WF_TOK_RPAREN` |
| 26 | `0x4a46df` | `wf_eval_expr` | 4 (2/2) | 0.97% (44.2%) | 62 (0.82%) | **B** | `c_wavefront_lower.c:7793` | `if ((op_packed & 0x180u) == 0u)` |
| 27 | `0x4a4872` | `wf_eval_expr` | 4 (1/3) | 0.97% (45.2%) | 58 (0.77%) | **B** | `c_wavefront_lower.c:7805` | `if (tok == WF_TOK_ASSIGN)` |
| 28 | `0x41d8fb` | `wf_emit_call_full_cold` | 4 (2/2) | 0.97% (46.1%) | 50 (0.66%) | **C** | `c_wavefront_c17_cold.c:3300` | `if ((astart >> 6) == (rparen_pos >> 6))` |
| 29 | `0x4a4f63` | `wf_eval_expr` | 4 (0/4) | 0.97% (47.1%) | 49 (0.65%) | **B** | `c_wavefront_lower.c:7977` | `if (otop != 0u)` |
| 30 | `0x41ef75` | `wf_call_scan_args_slow_cold` | 4 (4/0) | 0.97% (48.1%) | 39 (0.52%) | **B** | `c_wavefront_c17_cold.c:3209` | `if (cm >= rparen_pos)` |

### B.4 IBS Fetch L1I & Op-Cache Attribution (`partB/ibsf_hot_vs_cold.tsv`)

| Corpus | Tier | Funcs | Code Size | IBS Uops % | IBS Misp % | IBSF `IcMiss` % | IBSF `OcMiss` % | IBSF `Lat` % |
|---|---|---:|---:|---:|---:|---:|---:|---:|
| **`sqlite3`** | 1. Hot BE core (`.text.wf_hot_be`, ALREADY `<12 KB`) | 4 | 10,471 B | 62.63% | 73.10% | **18.05%** | 31.72% | **14.51%** |
| | 2. Warm helpers (decl/ctrl/sc/direct-call/addr-taken) | 19 | 9,993 B | 19.46% | 14.37% | 24.96% | 26.99% | 23.38% |
| | 3. Slow core expr/type (`a[i]`, unary, binop, `parse_type`) | 9 | 17,217 B | 8.04% | 6.27% | 17.27% | 14.63% | 16.71% |
| | 4. **Cold C17 escapes KEPT by `#5250`** | 106 | 128,790 B | 9.87% | 6.27% | **39.72%** | 26.65% | **45.40%** |
| **`raddbg`** | 1. Hot BE core (`.text.wf_hot_be`, ALREADY `<12 KB`) | 4 | 10,471 B | 35.58% | 53.86% | **16.27%** | 23.96% | **13.78%** |
| | 2. Warm helpers | 19 | 9,993 B | 13.58% | 15.46% | 17.33% | 17.90% | 15.72% |
| | 3. Slow core expr/type | 9 | 17,217 B | 8.56% | 7.25% | 14.15% | 11.72% | 14.39% |
| | 4. **Cold C17 escapes KEPT by `#5250`** | 126 | 149,151 B | **42.28%** | **23.43%** | **52.24%** | **46.42%** | **56.10%** |
| **`Lua 33u`** | 1. Hot BE core (`.text.wf_hot_be`, ALREADY `<12 KB`) | 4 | 10,471 B | 41.62% | *(62.8% LBR)* | **21.60%** | 30.83% | **20.07%** |
| | 4. **Cold C17 escapes KEPT by `#5250`** | 88 | 109,456 B | 25.16% | *(12.5% LBR)* | **40.07%** | 31.64% | **46.58%** |

**Why `#5250`'s I-cache / Op-cache thesis fails:**
1. `#5098` already compacted the hot core (`.text.wf_hot_be`) to **`10,471 B` (<12 KB)**; `wf_eval_expr + wf_lower_function_body_fast` cause only **`10.8%` (`sqlite3`) / `11.2%` (`raddbg`)** of `FUNC_BODY` L1I misses.
2. **40%–52% of all `FUNC_BODY` L1I misses (45%–56% of fetch latency)** live in the 106–126 cold C17 escape helpers that `#5250` **must keep**.
3. `~75%` of `FE_NOOP` (`92.8M` slots on `sqlite3`) is branch-misprediction flush bubble (`366.35K × ~24 cyc × 8 slots ≈ 70M`), not I-cache starvation.

### B.5 Hard Upper-Bound Cycle Ceiling for `#5250` (`partB/ceiling_model.txt`)

| Metric | `sqlite3.c` (`FB+ENC = 21.97M`, `Cold = 46.55M`) | `raddbg_main.c` (`FB+ENC = 62.89M`, `Cold = 187.13M`) | `#5250` GO Gate |
|---|---:|---:|---|
| (i) Strict A mispredicts `@26 cyc/misp` | `1.210M` (`A+A? @27c`: `1.963M`) | `1.197M` (`A+A? @27c`: `1.942M`) | — |
| (ii) Net `ENCODE` elimination (`55%` real / `85%` opt) | `0.859M` / `1.327M` | `2.640M` / `4.080M` | — |
| (iii) Replaced-core L1I misses (`@3c` real / `@6c` opt) | `0.266M` / `0.532M` | `0.933M` / `1.867M` | — |
| (iv) Core insn reduction (`22%@0.22c` / `35%@0.20c`) | `1.999M` / `2.891M` | `4.832M` / `6.989M` | — |
| **Realistic `#5250` Total Saving** | **`4.333M` -> `17.64M` (-19.7% FB+ENC, -9.3% Cold E2E)** | **`9.603M` -> `53.28M` (-15.3% FB+ENC, -5.1% Cold E2E)** | **FAILS BOTH** (`>=30–40%` FB+ENC, `>=15–20%` Cold E2E) |
| **Extreme Optimistic Top-Down Bound** | **`6.713M` -> `15.26M` (-30.6% FB+ENC, -14.4% Cold E2E)** | **`14.878M` -> `48.01M` (-23.7% FB+ENC, -8.0% Cold E2E)** | **FAILS** (`raddbg` 2× below gate) |
| **Bottom-Up Physical Floor** (`B+C @26c` + rem insns `@5.2 IPC` + `15% ENC`) | **`13.90M – 14.58M`** (`-36.7%` max FB+ENC, `-17.3%` max Cold E2E) | **`40.88M – 41.56M`** (`-35.0%` max FB+ENC, **`-11.8%` max Cold E2E**) | **Refutes `#5250` claim (`7–9M` / `20–26M`) by `1.54×–2.08×`** |

---

## Part C — Actionable Pivot Targets (Single-Tier `0C` + Track 2B)

Because **Bucket B** (token-driven statement/expression/call dispatch) accounts for `66%–74%` of `FUNC_BODY` mispredicts and `#5250` cannot physically meet the GO gate on `raddbg` or realistic `sqlite3`, we recommend:
1. **Park/close `#5230`, `#5250`, `#5098` (direct-emit), and `#5217` Track B** — preserve the `#2924` single-tier lowerer.
2. **Focus `#5298` (Phase 1C single-tier `0C`) on the measured Top-30 Bucket B sites:**
   - **`#5276` (dense statement-class dispatch in `wf_lower_function_body_fast`):** Directly attacks `#1` (`13603` `IDENT` `7.7%`), `#6` (`13716` `if`/`while` `2.5%`), `#7` (`13603`/`13667` `}` `2.4%`), `#10` (`13755` `(` `1.7%`), `#15` (`13755` `return` `1.4%`), and `;` (`0.6%`) — **`~16%` of all `sqlite3` `FUNC_BODY` mispredicts** via a single dense table/computed-goto dispatch instead of a 6-branch `if/else` ladder.
   - **`#5245` (branchless atom/postfix & micro-stmt cleanup):** Directly attacks `#2`/`#9` (`7618` `IDENT`/`INT` `5.9%`), `#3` (`7646` `ROLE_POSTFIX` `3.5%`), `#4` (`7623` `LPAREN` `2.9%`), and `#8` (`13618` `x=y;` `2.1%`+`0.7%`).
   - **`#5277` (1-deep register-resident op/operand cache):** Shortens the dependent branch resolution chains at `#5` (`7758`), `#13` (`7784`), `#18` (`7781`), `#21` (`7793`), `#26` (`7977`), and `#27` (`7760`), cutting misprediction recovery latency and `FE_NOOP`.
   - **Bonus single-tier win (from Part A `speedtest1`):** Emit prologue/epilogue callee-saved saves only for `used_callee` registers actually allocated in a function (instead of unconditional `4–5` pushes on `body_len > 32`) — captures `speedtest1`'s **`-2.2%` runtime win** and reduces `mops` in the default single tier.
3. **Prioritize `#5299` Track 2B** (`#5249` warm daemon, `#5289` `import_decls`, `#5288` `--run-tiered` lazy JIT, `#5253` fused in-memory link, `#5261` VAESENC function-body Merkle cache) for multi-× end-to-end compile speedups.

---

## Command Log & File Inventory

All commands ran on `benchpress` under `EXCLUSIVE_OWNER=agy-5230-5250 ~/buster-fast-bench/exclusive.sh` per step:
1. [`scripts/build_all.sh`](scripts/build_all.sh) — built Release `base`, `toggle`, `forced` across `p0`/`p1040`/`p2096` + `base/buster-wf-nopie` (`nm_*_p0.txt`, `size_*_p0.txt`, `scripts/prof_partB/sections_nopie.txt`).
2. [`scripts/run_a1_stages.sh`](scripts/run_a1_stages.sh) -> [`partA_perf_stages_5tu.txt`](partA_perf_stages_5tu.txt).
3. [`scripts/run_a1b_batch_census.sh`](scripts/run_a1b_batch_census.sh) -> [`partA_batch_and_census.txt`](partA_batch_and_census.txt).
4. [`scripts/run_a2_pair_one_pad.sh`](scripts/run_a2_pair_one_pad.sh) (`p0`, `p1040`, `p2096`) -> [`partA_wf_bench_pair_p0.txt`](partA_wf_bench_pair_p0.txt), [`partA_wf_bench_pair_p1040.txt`](partA_wf_bench_pair_p1040.txt), [`partA_wf_bench_pair_p2096.txt`](partA_wf_bench_pair_p2096.txt).
5. [`scripts/run_a2_cold_cycles.sh`](scripts/run_a2_cold_cycles.sh) -> [`partA_cold_perf_7corpora.txt`](partA_cold_perf_7corpora.txt).
6. [`scripts/run_a3a_gates.sh`](scripts/run_a3a_gates.sh) -> [`partA_wf_gates_stack_locals.txt`](partA_wf_gates_stack_locals.txt).
7. [`scripts/run_a3b1_rt_sql_lua.sh`](scripts/run_a3b1_rt_sql_lua.sh) -> [`partA_runtime_sqlite_lua.txt`](partA_runtime_sqlite_lua.txt).
8. [`scripts/run_a3b2_rt_rad_ctest.sh`](scripts/run_a3b2_rt_rad_ctest.sh) -> [`partA_runtime_rad_ctest.txt`](partA_runtime_rad_ctest.txt).
9. [`scripts/run_partB_capture.sh`](scripts/run_partB_capture.sh), [`scripts/run_partB_ibs_hires.sh`](scripts/run_partB_ibs_hires.sh), [`scripts/extract_partB_v2.py`](scripts/extract_partB_v2.py) -> `partB/{sqlite3,raddbg,lua33}_{summary.json,fb_all_pcs.tsv,fb_funcs.tsv}`.
10. [`partB/classify_buckets.py`](partB/classify_buckets.py) -> [`partB/top30_annotated_sqlite3.tsv`](partB/top30_annotated_sqlite3.tsv), [`partB/top30_annotated_raddbg.tsv`](partB/top30_annotated_raddbg.tsv), [`partB/bucket_summary.txt`](partB/bucket_summary.txt), [`partB/ibsf_hot_vs_cold.tsv`](partB/ibsf_hot_vs_cold.tsv), [`partB/ceiling_model.txt`](partB/ceiling_model.txt).
11. Disposable patch (never merged into `buster` `main`): [`wf_stack_locals_5230.patch`](wf_stack_locals_5230.patch).
