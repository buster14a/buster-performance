# Offline Go/No-Go: Handling Calls and Braced Initializers in Batches (`buster#4961`)

**Verdict: NO-GO — STOP.** Handling calls and braced initializers in batches **cannot** more than halve `raddbg_main.c` handoffs, **cannot** stay below the **15.15 M cycle** limit on `raddbg_main.c`, and **cannot** stay below the **4.00 M cycle** limit on `sqlite3.c`. No implementation or 9700X hold is warranted.

All measurements and counts below are pinned strictly to `buster-performance@276cd042cc` (`design/RESULT-1.md`, `design/RESULT-2.md`, `design/whole.md`, `design/part-1.md`–`part-3.md`, `design/count/budget.py`, `design/count/limits/result.txt`, `design/count/{pipe4.c,stream4.h,marks.h,vpass.h,k3.h,leave.h,leave_call.h,leave_full.h}`, `design/results-2-9700x/{medians.txt,with-*.txt,whole-functions.txt,raw.tar.xz}`, `design/leave/early-9700x.*.txt`, and `replay/RESULTS.md`), cross-checked against compiler lowering rules in `buster14a/buster` (`src/buster/compiler/{engine.h,lower.c,lower_initializer.c}`). Every figure is reproducible offline via [`verify_revised_batch.py`](verify_revised_batch.py).

Markers: **(M)** measured on the Ryzen 7 9700X; **(C)** counted or derived offline from `276cd042cc` data and source; **(A)** modeled or assumed.

---

## 1. Bottom-Up Zen 5 Single-Core `0C` Silicon Baseline (`276cd042cc`)

Strict single-core cold `0C` workloads (`sqlite3.c`: 671,739 total / 542,731 body tokens, 89 chunks, 15.2 rounds; `raddbg_main.c`: 2.95 M total / 1,444,775 body tokens, 240 chunks, 18.8 rounds). Each stage owns its cycles once (`whole.md` §4, `budget.py`, `replay/RESULTS.md`, `limits/result.txt`, `results-2-9700x/medians.txt`):

| Stage / Silicon Metric (single-stage ownership) | `sqlite3.c` | `raddbg_main.c` | Provenance |
| --- | ---: | ---: | --- |
| **Whole compile today** (cold 9700X) | **47.2 M** | **187.8 M** | **(M)** `whole.md` §4, `budget.py` |
| — Cold `kernel` today → floor A | **3.3 M** → **3.2 M** | **22.1 M** → **20.6 M** | **(M)** `whole.md` §4 |
| — Non-body stages (`lexer`, `names`, `directives`, `macro`, `decls`, `encode`, `rest`) | **22.3 M** (47.2%) | **99.4 M** (52.9%) | **(M)** `whole.md` §4 (with kernel: **25.6 M** / **121.5 M**) |
| — **Function bodies today** (cold 9700X) | **21.6 M** (45.8%) | **66.3 M** (35.3%) | **(M)** `replay/RESULTS.md`, `whole.md` §4 |
| — Bodies once perfectly predicted (today's walk, 95 / 137 `insns/body_tok`) | **10.7 M** (19.5 `cyc/tok`) | **43.7 M** (31.1 `cyc/tok`) | **(M)** `replay/RESULTS.md` (37 / 40 `cyc/bmiss` in bodies; general 25.6–35) |
| **Part 1 chain + marks, no handover** (`t5/*.a.*`) | 49.63 `ins/t`, 37.1 `bmiss/Kt`, **16.54 `cyc/t`** (8.98 M), `IPC=3.00` | 51.13 `ins/t`, 39.5 `bmiss/Kt`, **16.43 `cyc/t`** (23.74 M), `IPC=3.11` | **(M)** `medians.txt` (non-mispredict: `0.306` / `0.293 cyc/ins` @ 37c) |
| — Chain hardware throughput floor (zero waits/misses, no marks/handover) | **6.37 `cyc/body_tok`** (40.4 `ins/t`, `IPC=6.35`) | **6.35 `cyc/body_tok`** (40.5 `ins/t`, `IPC=6.38`) | **(C)** `limits/result.txt` (uops.info Zen 5 port/dispatch floor) |
| **Part 1 chain + marks, WITH handover** (`t5/*.b.*`) | 67.12 `ins/t`, 163.7 `bmiss/Kt`, **26.70 `cyc/t`** (14.49 M), `IPC=2.51` | 107.59 `ins/t`, 268.1 `bmiss/Kt`, **38.87 `cyc/t`** (56.16 M), `IPC=2.77` | **(M)** `medians.txt` |
| **Measured handover delta** (`with − without`) | +17.49 `ins/t`, +126.5 `bmiss/Kt`, **+5.514 M** (warm 4.77 M), `IPC=1.72` | +56.46 `ins/t`, +228.6 `bmiss/Kt`, **+32.421 M** (warm 29.82 M), `IPC=2.52` | **(M)** `medians.txt`, `raw.tar.xz` `t5`; **kill limits: 4.00 M / 15.15 M** |
| **L1I / Op-Cache / L2 code working set** | **77.9 KB** existing (54 KB chain + 8 marks + 2.4 names + 7.0 jumps + 6.5 decls) = **2.4× 32 KiB L1I**; +10–18 KB new batch kernels → **88–96 KB (2.8–3.0× L1I)**, L2 refill @ 8 `cyc/line` | same (**240 chunks** × 160–288 lines × 8 cyc) | **(C)/(A)** `whole.md` §3, `budget.py` |

Measured non-mispredict instruction costs on the 9700X: `0.308 cyc/insn` across today's 7 AVX-512 functions without large-table waits (`limits/result.txt`), `0.366–0.380 cyc/insn` inside `p5_kernels` without handover (`t5/*.a.*`: `4.44` / `4.78 cyc/t` for `10.92` / `11.13 ins/t` and `11.9` / `14.9 bmiss/Kt`), and `0.19 cyc/insn` warm scalar (`budget.py`).

---

## 2. Can Handling Calls and Braced Initializers More Than Halve RAD Handoffs?

**No — mathematically impossible under every denominator in `276cd042cc`, even at 100% capture.**

Why `RESULT-2.md` suggested calls and braced lists might decide halving: `medians.txt` lists `call = 23,259` and `other = 33,752` out of `104,598` counted handoffs (`57,011 / 104,598 = 54.5%`). Checking `stream4.h` (`C_XTRA = C_RP`, `C_LANDV = C_RBK`, `C_LORV = C_COLON`), `leave.h` (`lv_other`), and `with-raddbg.txt` shows that `G_OTHER`'s `33,752` mixes **8,516 non-initializer operators** (`3,475 C_QUES + 3,462 C_TERN + 517 C_LANDV + 1,062 C_LORV`) with **25,236** braced-initializer entries counted in `lv_n[G_OTHER]` (`24,449 C_INITC + 787` compound-literal `C_XTRA` pre-zeroing; `2,923 C_OPENI` execute `lv_other` without incrementing `lv_n`).

| Denominator / Capture Assumption on `raddbg_main.c` **(M)/(C)** | Removed Ops | Denominator | Share Removed | Remaining Ops | Margin vs `> 50%` |
| --- | ---: | ---: | ---: | ---: | ---: |
| **100% oracle**: `call` (23,259) + `INITC` (24,449) + comp-lit zero (787) / `lv_n` | 48,495 | 104,598 | **46.36%** | 56,103 | **Short by 3,804** |
| **100% oracle** + 100% of `arg` escapes (1,196) / `lv_n` | 49,691 | 104,598 | **47.51%** | 54,907 | **Short by 2,608** |
| **100% oracle** adding `OPENI` (2,923) to both num & denom (+ `arg`) | 51,418 (52,614) | 107,521 | **47.82%** (**48.93%**) | 56,103 (54,907) | **Short by 2,342 (1,146)** |
| **100% oracle** excluding `12,182` unmatched/static `k==0` from both | 40,432 | 95,339 | **42.41%** | 54,907 | **Short by 7,238** |
| **100% oracle** against `budget.py` denominator (`131,700`) | 50,631–52,614 | 131,700 | **38.44%–39.95%** | 79,086–81,069 | **Short by 13,236–15,219** |
| **Realistic batch capture** (`direct`+`var`+80% `by_plan` = 15,984; 70% `arg` = 837; 80% auto lists + static filter = 20,189–22,282) / `lv_n` | 37,010–39,103 | 104,598 | **35.38%–37.38%** | 65,495–67,588 | **Short by 13,196–15,289** |
| **Optimistic batch capture** (`direct`+`var`+95% `by_plan` = 17,714; 85% `arg` = 1,017; 90% lists = 22,712) / `lv_n` | 41,443 | 104,598 | **39.62%** | 63,155 | **Short by 10,856** |

- **No downstream cascade rescue:** In `pipe4` (`leaving=true`), `lv_call` and `lv_other` already write back real `val[to]` for every lowered call and list. Across all non-call, non-other kinds on RAD, only **640** operators are `left open` (`binary 51`, `assign 35`, `member 0`, `prefix 215`, `index 3`, `arg 175`, `cond 147`, `leaf 14`), mostly from `479 always_inline` calls and unrecorded values — which batch kernels still cannot lower. The untouched **46,591** direct escapes plus **8,516** `?:`/`&&v`/`||v` (**55,107 ops**) exceed `104,598 / 2 = 52,299` on their own.
- **Other corpora:** 100% of `call`+`arg`+`INITC`+zero is **31.90%** on `lnk.c` (10,835 / 33,967) and **29.36%** on `sqlite3.c` (3,570 / 12,160; realistic **20.9%**).

---

## 3. Can It Stay Below 15.15 M Cycles on RAD and 4.00 M on SQLite?

**No — both targets fail, and SQLite fails even more decisively than RAD.**

### A. Exact Phase & Kind Decomposition of the Handover (`medians.txt` + `raw.tar.xz` `t5`)

Comparing `t5/*.a.*` vs `t5/*.b.*` across all 11 fresh processes accounts for the **5.303 M cycles** (RAD) and **1.278 M cycles** (SQLite) of **unbucketed pipeline overhead** outside `lv_kernel`/`lv_other`/`lv_before`/`lv_waits`/`lv_live`:

| Handover Component **(M)** (split estimates **(C)**) | `raddbg_main.c` | `sqlite3.c` | Removable by Batching Calls + Braced Initializers? |
| --- | ---: | ---: | --- |
| **Untouched direct escape kernels** (`bin`, `asg`, `mem`, `pre`, `idx`, `cond`, `leaf`, `step`, `op=`) | **7.396 M** (46,591 ops) | **2.036 M** (6,875 ops) | **0%** — struct-by-value `assign` (12.3K RAD), mixed-width/`/`/`%`/FP `binary` (18.5K), `leaf` (1.27 M / 0.54 M), etc. |
| **`what waits` + `saves`** (`lv_waits` + `lv_live`) | **1.090 M** (0.536 + 0.554) | **0.369 M** (0.228 + 0.141) | **0% by call batching alone** — `callb` covers *all* calls incl. `k_call3` (`lv_over = 5,387` RAD, `483` SQLite). (Vectorizing separately trims ≤ 50%.) |
| **`call`** (`lv_call`) | **8.336 M** (23,259 ops) | **1.012 M** (1,283 ops) | **Partial:** `direct`+`by_plan`+`variadic` = **78.6%** of RAD count (18,291), **23.1%** of SQLite count (296); heavy tail `full`+`indirect` = **18.2%** RAD (4,234) and **71.3%** SQLite (914). |
| **`arg`** (`lv_arg`) | **0.189 M** (1,196 ops) | **0.017 M** (29 ops) | **Partial** (~70% RAD, ~20% SQLite). |
| **`other`** (`lv_other`: `?:`/`&&v`/`||v` + init stores + comp-lit zero) | **2.734 M** (33,752 ops) | **0.378 M** (3,973 ops) | **Split (C):** `?:`+`&&v`+`||v` (8,516 RAD; 1,715 SQLite) stays: **`0.70–1.10 M`** RAD (`early-9700x` `?:` alone = 0.613 M), **`0.16–0.22 M`** SQLite (`?:` alone = 0.132 M). Braced-list share: **`1.63–2.03 M`** RAD, **`0.16–0.22 M`** SQLite (mostly dummy `k==0` on 88 static lists). |
| **`before`** (`lv_before`: `sizeof` + `lv_lists`) | **7.373 M** | **0.424 M** | **Split (C):** `sizeof` (6,618 expr + 5,872 type RAD; 454 + 450 SQLite) stays: **`1.80–2.57 M`** RAD (`early-9700x` `constants` = 2.277 M), **`0.34–0.39 M`** SQLite (only 11 auto lists). `lv_lists` share: **`4.80–5.57 M`** RAD (2,690 auto lists), **`0.03–0.08 M`** SQLite. |
| **Unbucketed pipeline overhead** (`total − sum(lv_*)`, from `t5`) | **5.303 M** | **1.278 M** | `ranks` (+1.084 / +0.418), `press` `lv_far` (+1.474 / +0.206; +35.3K / +5.2K `bmiss`), `kernels` residual `lv_pick`/icache (+1.782 / +0.393), `calls` (+0.405 / +0.152), `leaves`+rest (+0.487 / +0.059). Removable upper bound: **`~2.00–2.20 M`** RAD, **`~0.22–0.38 M`** SQLite. |
| **Measured Handover Total (M)** | **32.421 M** | **5.514 M** | **Required NET reduction: ≥ 17.28 M (RAD), ≥ 1.51 M (SQLite)** |

Independent braced-initializer cross-check on RAD: `early-9700x.slow.txt` measures **4.853 M** cycles for today's initializer functions in bodies on the 9700X, and `RESULT-2.md`'s Zen 4 profile attributes **6%** of the 32.42 M handover (~**1.95 M**) to `lv_lists` glue — matching `~6.4–6.8 M` across `before + other` (central `4.80 + 1.63 = 6.43 M`; optimistic `5.57 + 2.03 = 7.61 M`).

### B. Call Sub-Class Disproportion (`with-*.txt`, `leave_call.h`, `lower.c`)

- **`direct` (RAD 6,428 = 27.6%; SQLite 34 = 2.7%):** Plain-GP-arg calls returning `<=16B` `INT`/`INT_INT` structs (`wf_call_ret_struct_warm`) or first call to a lazy prototype (`fn_proto_idx[id] != 0`). Batchable — and already the cheapest path in `lv_call` (skips `lv_gather`).
- **`by_plan` (RAD 11,536 = 49.6%; SQLite 69 = 5.4%):** Non-variadic register-class calls (`<=6` GP, `<=8` XMM, `<=16B` struct args/returns, `wf_fn_sig_build_plan_cold`). Partially batchable (~75%–85%), but forces `v25_calls` to chase `E->fn_sigs[si]->plan_arg[]` and match multi-computed-arg spills (`wf_call_reg_spill_prev_nl_cold`).
- **`variadic` plain GP (RAD 327 = 1.4%; SQLite 193 = 15.0%):** Batchable (`k_arg3` + `mov eax, 0`).
- **Unbatchable heavy tail — `full` + `indirect` (RAD 3,603 + 631 = 4,234 = 18.2%; SQLite 605 + 309 = 914 = 71.3%):** `>6` args / outgoing stack area / `MEMORY`-class `>16B` structs / `sret` / indirect function pointers. On `sqlite3.c` (71.3% `full+indirect`), `lv_call` averages **788 cyc/call** (`1,403 insns/call`, `11.0 bmiss/call`), proving `full+indirect` costs **~850–1,050 cyc/call** (vs `358 cyc/call` average on RAD). Even discounted 20%–35% for warmer RAD code, RAD's `4,234` `full+indirect` calls retain **~2.8–4.2 M cycles (34%–50%)** of `call`'s `8.336 M`, and SQLite's `914` retain **~0.75–0.90 M (74%–89%)** of `1.012 M`.
- **Undercounts in `RESULT-2`:** `479 always_inline` + `255` `l==0` calls on RAD (`73` on SQLite) and `12,182` unmatched `k==0` init elements on RAD currently perform no lowering in `RESULT-2` (`whole-functions.txt`: only 23.5% whole-function match on RAD); lowering them in a real compiler adds cycles back.

### C. Assumption-Free Floor Check

Even assigning **100%** of `call` + `arg` + `before` + `other` (`18.632 M` RAD / `1.831 M` SQLite — pretending `sizeof = 0 M` and `?:`/`&&v`/`||v = 0 M`) leaves **13.789 M** on RAD and **3.683 M** on SQLite (`untouched direct + waits/saves + unbucketed`) before subtracting `sizeof`, `?:`/`&&v`/`||v`, unbatchable `full`/`indirect` calls, unbatchable initializers, or any added batch work.

---

## 4. Bottom-Up Zen 5 Pricing of the Added Batch Work

Pricing a revised batch layer (`k_call_struct`/`k_call_plan`, `k_arg_plan`, `v25_calls` ABI-plan reader, static-list filter in `marks`, batch braced-initializer resolver with `mem_tab` designator lookup + pre-zeroing + `<=64B` struct-copy kernel for `init struct.mem`, wider descriptors in `ranks`/`split`) using measured 9700X rates (`0.308` vec, `0.366` kernel, `0.19` scalar `cyc/insn`; `8 cyc/L2 line`; `37 cyc/bmiss` primary, `25.6–40` sensitivity):

| Added Work Component **(A)** (grounded in **(M)/(C)** Zen 5 rates) | `raddbg_main.c` Realistic (14 KB, 37c/mis) | `raddbg_main.c` Optimistic (10 KB, 25.6c/mis) | `sqlite3.c` Realistic (14 KB, 37c/mis) | `sqlite3.c` Optimistic (10 KB, 25.6c/mis) | Mechanism / Silicon Arithmetic |
| --- | ---: | ---: | ---: | ---: | --- |
| 1. **L1I→L2 refill** (once/chunk @ 8 `cyc/64B line`) | **0.430 M** | 0.307 M | **0.159 M** | 0.114 M | 240 / 89 chunks × 224 (160) lines × 8 cyc |
| 2. **Per-round loop dispatch & exit mispredicts** (3 new kernels) | **0.159 M** | 0.122 M | **0.048 M** | 0.037 M | 3 × 0.6 active × rounds × chunks × 0.4 `bmiss` + 15 insns/dispatch (`part-3.md`) |
| 3. **`v25_calls` ABI-plan lookup** (`fn_sigs[]->plan_arg[]`, slots, cold L2) | **0.264 M** | 0.238 M | **0.002 M** | 0.002 M | 35 `ins`/plan call + 15/arg + 0.25 `bmiss` + 20% cold L2 @ 15 cyc (9,229 RAD / 55 SQLite) |
| 4. **`k_call_struct/plan` + `k_arg_plan` kernels** | **0.692 M** | 0.687 M | **0.006 M** | 0.006 M | 25 `ins`/direct + 45/plan call + 45/plan arg @ `0.366 cyc/ins` + 0.05 `bmiss`/plan call |
| 5. **Batch braced initializers** (static filter + list setup + designator `mem_tab` + scalar/struct store + zeroing) | **0.668 M** | 0.540 M | **0.027 M** | 0.027 M | 0.15 `ins/tok` filter + 80/list + 55/elem resolve + 25 scalar / 50 struct store + 0.10 `bmiss`/elem (15K RAD / 47 SQLite) |
| 6. **Extra `ranks`/`split`/`press` width** | **0.080 M** | 0.072 M | **0.000 M** | 0.000 M | 12 `ins`/plan call + 10/elem @ `0.308 cyc/ins` |
| **Total Added Batch Work** | **2.29 M** (4.83 M `ins`, 8.16 K `bmiss`) | **1.97 M** (4.54 M `ins`, 7.88 K `bmiss`) | **0.24 M** (0.17 M `ins`, 1.00 K `bmiss`) | **0.19 M** (0.17 M `ins`, 1.00 K `bmiss`) | Across `bmiss = 25.6–40 cyc`: RAD **2.20–2.32 M**, SQLite **0.23–0.24 M** |

On `sqlite3.c`, **86%** of the added cost (**0.207 M** of 0.242 M) is fixed L1I refill + loop-exit overhead paid across 89 chunks for just 282 batched calls and 9 automatic lists.

---

## 5. Scenario Totals & Whole-Compile `budget.py` Impact

| Scenario (Calls + Braced Initializers Only) | RAD Handover+Batch (Limit **15.15 M**) | RAD Margin | SQLite Handover+Batch (Limit **4.00 M**) | SQLite Margin | Whole-Compile `budget.py` (`RAD` today 187.8 / `SQ` today 47.2) |
| --- | ---: | ---: | ---: | ---: | --- |
| **RESULT-2 measured baseline (M)** | **32.42 M** | +17.27 M | **5.51 M** | +1.51 M | RAD 193.3 M (198.2 no-credit) / SQ 45.2 M |
| **Realistic capture** (RAD: 60% call $, 75% list $, 60% unb + 2.29 M add; SQ: 18% call $, 85% list $, 30% unb + 0.24 M add) | **23.44 M** | **+8.29 M FAIL** | **5.30 M** | **+1.29 M FAIL** | RAD **184.3 M** (−1.9%) [no-credit **189.2 M**, +0.7%] / SQ **45.0 M** (−4.7%) |
| **Optimistic capture** (optimistic split, 75%/25% call $, 85%/95% list $, 50% waits vectorized + low add) | **19.09 M** | **+3.95 M FAIL** | **4.81 M** | **+0.80 M FAIL** | RAD **180.0 M** (−4.2%) [no-credit **184.8 M**] / SQ **44.5 M** (−5.7%) |
| **100% magic oracle + realistic added work** | **16.38 M** | **+1.24 M FAIL** | **4.05 M** | **+0.05 M FAIL** | RAD 177.3 M / SQ 43.8 M |
| **100% magic oracle + ZERO added work** (0.00 M) | 14.09 M | −1.06 M | 3.81 M | −0.19 M | Physically impossible |

Even in the realistic case, whole-compile RAD (`184.3 M` with `budget.py`'s `-4.85 M` list credit, `189.2 M` without) nets only `−1.9%` to `+0.7%` — and `2.07 M` of that comes from independent Part 2 (`0.57 M`) and kernel floor A (`1.50 M`), while still assuming zero overruns on unbuilt `given` (`0.5 M`), untimed `names/scopes` (`1.5 M`), missing `479 always_inline` calls, and byte-identical objects.

---

## 6. Break-Even Points

1. **Meeting `15.15 M` (RAD) and `4.00 M` (SQLite) — Calls + Braced Initializers Only:**
   With removable gross cycle pool $P$, effective cycle-weighted capture $f_{\text{eff}} \in [0, 1]$, and added batch work $A$, break-even requires $f_{\text{eff}} \ge (\Delta_{\text{req}} + A) / P$:
   - **RAD** ($\Delta_{\text{req}} = 17.27\text{ M}$):
     - **Central pool** ($P = 16.96\text{ M}$): **$P < \Delta_{\text{req}}$ — no break-even point exists even at $f_{\text{eff}} = 100\%, A = 0$.**
     - **Optimistic pool** ($P = 18.33\text{ M}$): requires $f_{\text{eff}} \ge 94.2\%$ at $A = 0$, caps added work at **$A_{\max} = 1.06\text{ M}$** at $f_{\text{eff}} = 100\%$, and is infeasible ($f_{\text{eff}} \ge 105\%–107\%$) at priced $A = 1.97–2.29\text{ M}$. Even setting `sizeof = 0 M` + 50% waits ($P = 20.68\text{ M}$) still requires $f_{\text{eff}} \ge 93.2\%$ of *every* call (incl. `full`+`indirect`) and *every* braced list at $A = 2.0\text{ M}$.
   - **SQLite** ($\Delta_{\text{req}} = 1.510\text{ M}$):
     - **Central pool** ($P = 1.437\text{ M}$): **$P < \Delta_{\text{req}}$ — no break-even point exists even at $f_{\text{eff}} = 100\%, A = 0$.**
     - **Optimistic pool** ($P = 1.704\text{ M}$): caps added work at **$A_{\max} = 0.194\text{ M}$** at $f_{\text{eff}} = 100\%$ — already exceeded by 14 KB L1I refill + 3 loop exits alone (`0.207 M`).
2. **RAD handoff halving (`> 52,299` removed of `104,598`):**
   - Calls + braced initializers cap at **48,495** (46.4%, or 49,691 = 47.5% with `arg`) at 100% capture and **~37,000–39,100** (35.4%–37.4%) realistically. Halving requires batching **an additional 12,000–15,000+ non-call, non-list escapes** from `binary` (18,470), `assign` (12,318), `?:`/`&&v` (8,516), and `prefix` (6,802).
3. **Whole-compile parity vs `main` today (`budget.py`):**
   - **RAD (`187.8 M`):** `<= 26.92 M` (with `-4.85 M` credit) or `<= 22.07 M` (without); Part 1 + revised batch alone (excluding independent Part 2 + kernel floor A): **`<= 24.85 M` (with credit)** / **`<= 20.00 M` (without)**.
   - **Expanded scope needed to clear both `15.15 M` and `4.00 M`:** Must remove **≥ 21–22 M gross** on RAD (≥ 65%) and **≥ 1.9–2.1 M gross** on SQLite (≥ 35%) to cover `~3.5–4.5 M` / `~0.4–0.6 M` added work — requiring five extra kernel suites (`full`+`indirect` calls, struct-copy `assign`, mixed-width/const `binary`, `sizeof(expr)`, `?:`/`leaf`) plus a branchless `p6_press` splice, pushing hot body code past **100 KB (> 3× L1I)**.

---

## 7. Review Checks (`prompts/lenses.tsv`: `arithmetic`, `c17`, `records`)

1. **`arithmetic` — No reliance on ill-conditioned multi-unit regressions:** Unconstrained 3×3 solves across `(sqlite3, lnk, raddbg)` are ill-conditioned due to coldness differences (89 vs 79 vs 240 chunks). The NO-GO proof rests on assumption-free full-bucket floors (`13.79 M` / `3.68 M`), direct single-unit anchors (`sqlite3` `before` = 0.424 M for 454 `sizeof` vs 11 lists; `sqlite3` `call` = 788 cyc/call at 71% `full+indirect`; `early-9700x.slow.txt` + Zen 4 6% glue), and `p6_press`/`lv_pick` sensitivity (even crediting an extra `0.8 M` RAD / `0.15 M` SQLite for a branchless `p6_press` splice leaves realistic totals at `22.6 M` / `5.15 M`).
2. **`arithmetic` — Complete count & credit audit:** Reconciled `lv_n[G_OTHER] = 33,752` exactly (`24,449 INITC + 787` comp-lit zero `+ 8,516` `?:`/`&&v`/`||v`), checked `C_OPENI` in both numerator and denominator (`47.82%` / `48.93%` < 50%), verified static-list removal lowers the fraction (`42.41%`), confirmed non-call/non-other `left open` is only `640` ops, and reported `budget.py` both with and without the `-4.85 M` list credit.
3. **`c17` — Real C17 / GNU / identical-object constraints:** `marks.h` (`pm_list`) currently strips `.field =`/`[idx] =` designators and inner `{}` into `vdrop`; `whole-functions.txt` shows ≥ 5,967 RAD init elements are struct-typed (`init struct.mem`), which `k_assign3` rejects, and 61 single-cause RAD mismatches come from multi-computed call args; `lower.c` and `lower_initializer.c` add lazy `fn_proto_idx`, lazy `plan_arg`, `#5557` narrow-arg caller extension, `479 always_inline` calls, `fn_next_slot` frame-layout ordering across 51%-cut long functions, brace elision, unions, bit-fields, `WF_INIT_TEXT`, pre-zeroing, and static local `.data`/`.rodata` separation. Every C17 edge case lowers batch capture and inflates hot code (`14–18 KB`).
4. **`records` — Established ceilings:** Reproduces three documented `buster-performance` limits: (a) `RESULT-2.md`'s 246–303 cyc/op single-operator fallback cliff stays fatal while 55K–68K non-call/non-list + hard-tail ops remain; (b) `whole.md` §6 (M1 / Designs A & E'): generalizing batch passes pushes body code to 90–100+ KB (~3× L1I), recreating the 83 KB walk's L1I thrashing; (c) `replay/RESULTS.md` + `wavefront-0c-after-6826-4961-2026-12-29/README.md`: non-body stages hold **54.2%** of SQLite (`25.6 M`) and **64.7%** of RAD (`121.5 M`).

---

## 8. Recommendation: Stop (No Benchpress Hold)

- **Stop revising the `#4961` reduction-rounds / operator-handover batch design.** The pinned `276cd042cc` data refutes it offline on handoff halving, RAD (`15.15 M`), and SQLite (`4.00 M`).
- **Only if scope is widened beyond calls and braced initializers**, run one zero-kernel null-stub ablation in `count/pipe4.c` (1 hold, < 60 s) before writing any batch kernel: split `LVT` timers (`sizeof` vs `lv_lists`, `?:`/`&&v` vs `init`, and `call` sub-classes) and run `SKIP_BATCHABLE=1` skipping the proposed batchable subset at **0 cycles** while executing all remaining handoffs. **Kill:** `> 13.0 M` on RAD (`15.15 − 2.15 M`) or `> 3.75 M` on SQLite (`4.00 − 0.25 M`). For calls + braced initializers alone, even a superset oracle (skipping 100% of `full`+`indirect` too) already lands at `~14.1 M` / `~3.81 M`, so the hold is unnecessary.
- **Higher-leverage strict-`0C` targets:** (1) offline count of walk-skip overhead for standalone **Part 2** (local-decl/jump lists on `sqlite3.c`, ~0.6 M gross, build only if ≥ 1% nets out); (2) the **front end** (`lexer` + `names` + `directives` + `macro expansion` + `declarations`: **19.7 M** on SQLite, **87.3 M** on RAD) and **cold kernel floor A** (`1.5 M` on RAD).

RESULT: {"title": "Offline go/no-go: batch calls and braced initializers on buster#4961", "verdict": "NO-GO", "rad_handover_realistic_mcycles": 23.44, "sqlite3_handover_realistic_mcycles": 5.30, "rad_max_handoff_reduction_pct": 47.51, "kill": "offline refuted on all three criteria against buster-performance@276cd042cc"}
