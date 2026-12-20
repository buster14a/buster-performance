# Wavefront Opt-2.2 (#5523) B1 Frontend-to-IR Builder Bake-Off — Ryzen 7 9700X Record & Fail-All Refutation

- **Issue:** [buster14a/buster#5523](https://github.com/buster14a/buster/issues/5523) (`Opt-2.2`, Seq 1, M1b — B1 Frontend-to-IR Builder Bake-Off); master roadmap [buster14a/buster#5520](https://github.com/buster14a/buster/issues/5520)
- **Date:** 2026-12-20
- **Host:** `benchpress` — AMD Ryzen 7 9700X 8-Core Processor (Zen 5, `governor=performance`, SMT sibling offline on CPU 2 (`10` offline), `taskset -c 2`), Linux `6.18.50-2-lts`
- **Toolchain:** Official `benchpress` Clang 23.1.4 (`7a941dfb2877a0b8cf30323fefa85ad019e0b0f5`), `-O3 -march=znver5 -fno-strict-aliasing -DNDEBUG`
- **Lock:** Every build, verification, PMU, paired wall-time, and profile run executed under its own per-run `~/buster-fast-bench/exclusive.sh` lock (`run1_env.log`..`run4_env.log`; quiet host `0.00–0.03` busy CPUs at settle)
- **Revisions:**
  - Base (`origin/main`): `42f304a6c1bfcfb4858c062e4cd210487e5bea93`
  - Candidate (`antigravity/wavefront-5523-b1`): `0f12153963ff8c1be98fe7f811756bf52b9c8080`
- **Verdict:** **EXPLICIT FAIL-ALL TRIGGERED** under `#5523`'s `<= 45.0 cyc / covered body token` (`<= 24.42 M cyc:u` integrated including `Opt-1`) gate.
  - Both arms pass **100% of correctness, verifier, interpreter, and coverage gates** (`220/220` c-testsuite zero fallback, `5/5` op-families, `2,544/2,544 = 100.00%` of `sqlite3.c`, `1,092/1,092 = 100.00%` of `lua33`, verified mandatory IR for `sqlite3VdbeExec`, `yy_reduce`, and `luaV_execute`, and `+0 B` bit-identical `-O0` `wf_cc.o`).
  - **Arm 2 (`c_wavefront_lower.c` reduction sink, `#4966` arm)** beats **Arm 1 (Direct `WfFnJob -> WfOptIr`)** on every single metric (speed, L1I misses, Op-Cache misses, `.text.wf_opt_b1` size, emitted IR instruction count, and `raddbg` / `musl` coverage).
  - **HOWEVER, BOTH arms exceed the `45.0 cyc / covered body token` ceiling by >3.2x:**
    - Arm 1 integrated (`Opt-1 + Lower + Finalize`): **`82.90 M cyc:u`** = **`151.33 cyc / actual body tok`** (`152.75 cyc / M0 tok`) — **3.39x ceiling**.
    - Arm 2 integrated (`Opt-1 + Lower + Finalize`): **`78.39 M cyc:u`** = **`143.10 cyc / actual body tok`** (`144.44 cyc / M0 tok`) — **3.21x ceiling**.
  - **Why (Zen 5 silicon physics):**
    1. **Arm 2 `Lower` alone (`--skip-finalize`, flat IR emission before SSA)** costs **`42.21 M cyc:u`** (`77.04 cyc / actual body tok`, `77.77 cyc / M0 tok`), independently reproducing `#4961` M1's refutation band (`59.76–72.67 cyc/body-tok`, [`wavefront-m1-2026-12-12`](../wavefront-m1-2026-12-12/README.md)) at `100.00%` full-C17 coverage — `2.03x` `-O0 FUNC_BODY` (`20.76 M cyc:u`), driven by `2.34x` retired instructions (`110.56 M` vs `47.31 M`), `3.00x` L1I misses (`517.0 K` vs `172.1 K`, `.text.wf_opt_b1 = 35.4 KiB > 32 KiB L1I`), and `1.42x` branch misses (`510.2 K` vs `360.3 K`).
    2. **Cytron SSA `Finalize` alone (`full - skip_fin`)** costs **`31.97 M cyc:u`** (`58.35 cyc / actual body tok`, `58.90 cyc / M0 tok`) — exceeding the ENTIRE `20.20 M` post-`Opt-1` B1 budget by itself (`IPC = 1.44`, driven by **`551.6 K branch misses`** ≈ `14–19 M` mispredict penalty cycles at `25.6–35` cyc/bmiss across `42,113` basic blocks, plus **`287.7 K L1I misses`** from per-function alternation between `35.4 KiB` Lower and `29.4 KiB` Finalize across `2,544` functions, plus **`+6.48 M cyc:k`** kernel page faults).
    3. Even if `Lower` matched `-O0 FUNC_BODY` (`20.76 M`), `Opt-1 (4.22 M) + Lower (20.76 M) + Cytron Finalize (31.97 M) = 56.95 M cyc:u` (`104 cyc/body-tok`) — still `2.3x` over the `24.42 M` ceiling.

---

## 1. Zero `-O0` Regression Proof (`buster-wf-cc` on 9700X)

Compiled `tools/wavefront/wf_cc.c` with `-O3 -march=znver5 -fno-strict-aliasing -Wall -Wextra -Werror` on `base` (`42f304a6c`) and `head` (`0f1215396`, including 492 lines of `#if BUSTER_WF_IR_SINK` in `src/buster/compiler/c_wavefront_lower.c`):

- `base_wf_cc.o` SHA256: `4b6670a3e0de239733b34c1394874f8b5d573ac3a11a570974c5e079e5b9b55f`
- `head_wf_cc.o` SHA256: `4b6670a3e0de239733b34c1394874f8b5d573ac3a11a570974c5e079e5b9b55f`
- **Bit-for-bit identical object file**, **+0 B** across every `.text*` section (`.text.wf_hot_be = 10,575 B`, `.text.wf_hot_enc = 3,509 B`, `.text.wf_hot_fe = 20,505 B`, `.text.wf_warm_be = 17,899 B`, `.text.wf_warm_fe = 243,205 B`), **empty `nm -u` diff** (`meta/wf_cc_sha256.txt`, `meta/sections_summary.txt`, `meta/nmu_wf_cc_diff.txt`).

---

## 2. Correctness, Coverage & Mandatory IR Equivalence (9700X)

Raw receipt: `logs/wf_opt_ir_test.log` and `logs/run2_correctness.log`.

| Gate / Corpus | Denominator | Arm 1 (Direct) | Arm 2 (Sink `#4966`) | Status |
|---|---:|---|---|---|
| M1a `wf_opt_ir_test` (+ `#5549` 4x complexity guard) | 12 groups | **12/12 PASS** (`work=4.00x`, `ssa_scratch=1.13x`, `cpu=2.06x`) | **12/12 PASS** | PASS |
| Standalone operation-family suite (atomics, switch jump table, by-value agg/bitfields, `volatile`, computed `goto`) | 5 cases | **5/5 PASS** (verified + interpreted) | **5/5 PASS** (verified + interpreted) | PASS |
| `c-testsuite/tests/single-exec` (zero fallback, verify + `wf_opt_interp_run` vs `.expected`) | 220 programs | **220/220 PASS** (`failed=0`, `insts=18,486`, `b1=2.93 ms`) | **220/220 PASS** (`failed=0`, `insts=17,708`, `b1=2.72 ms`) | PASS |
| `sqlite3.c` (`-DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION`) | 2,544 fns / 547,819 body toks | **2,544/2,544 (100.00%)**, **547,819/547,819 (100.00%)**, `insts=291,669`, `bbs=42,112`, `verify_ok=1` | **2,544/2,544 (100.00%)**, **547,819/547,819 (100.00%)**, `insts=282,115`, `bbs=42,113`, `verify_ok=1` | PASS |
| Mandatory `sqlite3VdbeExec` | 1 fn | OK (`bbs=1829`, `insts=15,012`, `loops=2`, `verify_ok=1`) | OK (`bbs=1829`, `insts=14,742`, `loops=2`, `verify_ok=1`) | PASS |
| Mandatory `yy_reduce` | 1 fn | OK (`bbs=553`, `insts=9,012`, `loops=1`, `verify_ok=1`) | OK (`bbs=554`, `insts=8,964`, `loops=1`, `verify_ok=1`) | PASS |
| `lua33` (33 units, `-std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX`) | 33 units / 1,092 fns / 197,678 toks | **33/33 (`v_fail=0`)**, **1,092/1,092 (100.00%)**, `insts=73,290`, `b1=6.02 ms` | **33/33 (`v_fail=0`)**, **1,092/1,092 (100.00%)**, `insts=72,128`, `b1=5.46 ms` | PASS |
| Mandatory `luaV_execute` (`lvm.c`) | 1 fn | OK (`bbs=949`, `insts=14,085`, `loops=1`, `verify_ok=1`) | OK (`bbs=949`, `insts=13,961`, `loops=1`, `verify_ok=1`) | PASS |
| `raddbg_main.c` (`--unity-lazy`) | reachable fns | `2,267/2,319` fns (`97.76%`), `1,188,800/1,410,339` toks (**84.29%**), `verify_ok=1`, `b1=49.75 ms` | `3,359/3,416` fns (`98.33%`), `1,605,251/1,669,729` toks (**96.14%**), `verify_ok=1`, `b1=40.00 ms` | PASS (Arm 2 +11.9pp) |
| `musl` (1,336 units, `-std=c99 -nostdinc -ffreestanding -D_XOPEN_SOURCE=700`) | 1,336 units | `1,335/1,336` batch (`v_fail=0`, `iconv.c` passes standalone `14/14 fns = 100.00% verify_ok=1`), `96.47%` fns / `95.32%` toks, `b1=28.89 ms` | `1,335/1,336` batch (`v_fail=0`, `iconv.c` passes standalone), `97.11%` fns / `96.87%` toks, `b1=24.49 ms` | PASS (Arm 2 +1.6pp) |

### Canonical IR Opcode Comparison on Mandatory Functions (Arm 2 minus Arm 1)

Zero arithmetic, memory, call, or CFG-logic divergence across all three mandatory functions; every delta is Arm 2's lazy `WF_B1_V_SSA_I1` boolean propagation eliminating redundant `zext i1 -> i32` + `icmp ne 0` pairs (plus unreachable-fallthrough `unreachable` vs `br` normalization):

- `sqlite3VdbeExec` (`16,844` vs `16,574` canonical lines): `icmp:-91, iconst:-91, zext:-88, br:-5, unreachable:+5`
- `yy_reduce` (`9,568` vs `9,521` canonical lines): `icmp:-17, iconst:-16, zext:-17, xor:+1, unreachable:+1`
- `luaV_execute` (`15,037` vs `14,913` canonical lines): `icmp:-42, iconst:-42, zext:-42, br:+1, cond_br:-1, xor:+1, undef:+1`

### Frozen `WFIRBIN1` Binary Dump Checksums (Arm 2, Deterministic Regeneration)

Binary dumps exceed `buster-performance`'s 1 MiB file cap so they are omitted from git and reproducible on `0f1215396` via `arm2_p0 --dump-bin`:

- `arm2_sqlite3.wfir` (`12,234,359 B`): `927570613482a702271901686b35fd6a743aedd1cf79bb71bc60840d99df9046`
- `arm2_lvm.wfir` (`679,910 B`): `b786830e47a633b69f4edd6be62bebc329c5de445cb051e04144278f9392c142`
- `arm2_raddbg.wfir` (`39,155,609 B`): `60197207f31e907d34fced04ea04536188ae3ec526e92e627bb8fc476f6371df`

---

## 3. Primary 9700X Bake-Off Results on `sqlite3.c` (3 Placements: `0 / 512 / 1024 B`)

### 3.1 `-O0` Reference Stage Profile on Same Revision (`42f304a6c`, `logs/sqlite3_o0_perf_stages.txt`)

- Uninstrumented `-O0` (`buster-wf --perf-stages 5`): **`8.284 ms/iter`**, `43.810 M cyc:u`, `100.874 M insns:u`, `IPC = 2.30`, `627.6 K bmiss:u` (`src=9,507,037 B`, `toks=671,739`, `funcs=2,544`, `mops=289,450`).
- **Shared Frontend Stages (`READ + LEX + INTERN + PP + STRUCT + FILE_SCOPE`)**: **`21.013 M cyc:u`**, `47.154 M insns:u`, `253.24 K bmiss:u`, `124.60 K L1I misses`, `2.288 M OpC misses`.
- **`-O0 FUNC_BODY` (fused single-pass lower)**: **`20.755 M cyc:u`** (`37.89 cyc / actual body tok`, `38.24 cyc / M0 tok`), `47.313 M insns:u` (`86.37 insns/tok`), `IPC = 2.28`, `360.29 K bmiss:u` (`0.66/tok`), `172.06 K L1I misses`, `3.199 M OpC misses`.
- **`-O0 ENCODE + ELF_WRITE`**: `1.834 + 0.297 = 2.131 M cyc:u`.

### 3.2 Raw 3-Placement PMU Totals (`perf stat -j -r 5`, `taskset -c 2`, `perf/sqlite3_*.json`)

| Config | `cycles:u` (`p0 / p512 / p1024` -> **med**) | `insns:u` | `IPC` | `bmiss:u` | `cycles:k` | `L1I_miss:u` | `L2DC_miss:u` (`0x64/0x08`) | `OpC_miss:u` |
|---|---:|---:|---:|---:|---:|---:|---:|---:|
| `-O0` (`wf_cc`, static) | `44.00 / 44.79 / 44.91` -> **44.79 M** | 100.55 M | 2.25 | 638.3 K | 2.95 M | 286.6 K | 133.4 K | 5,489.3 K |
| `arm1 --fe-only` | `26.33 / 26.36 / 26.35` -> **26.35 M** | 58.91 M | 2.24 | 306.7 K | 5.87 M | 148.8 K | 126.6 K | 3,004.8 K |
| `arm1 --skip-finalize` | `73.60 / 73.12 / 73.21` -> **73.21 M** | 180.05 M | 2.46 | 825.2 K | 10.30 M | 872.3 K | 172.5 K | 11,910.2 K |
| `arm1 full (--no-verify)` | `105.35 / 105.04 / 104.90` -> **105.04 M** | 225.75 M | 2.15 | 1,372.4 K | 16.78 M | 1,110.1 K | 239.4 K | 17,117.4 K |
| `arm2 --fe-only` | `26.85 / 26.84 / 26.96` -> **26.85 M** | 58.91 M | 2.19 | 306.1 K | 5.84 M | 150.7 K | 126.2 K | 3,015.9 K |
| `arm2 --skip-finalize` | `68.77 / 69.05 / 69.21` -> **69.05 M** | 169.47 M | 2.45 | 816.3 K | 10.75 M | 667.7 K | 168.1 K | 10,420.9 K |
| `arm2 full (--no-verify)` | `100.83 / 101.02 / 101.24` -> **101.02 M** | 215.58 M | 2.13 | 1,367.9 K | 17.23 M | 955.3 K | 233.9 K | 16,396.2 K |

*(Note: `wf_opt_b1_test` is dynamically linked against `libm`/`libc`, adding ~1.1 M user cycles and ~2.9 M kernel cycles vs static `-e wf_cc_start` `wf_cc`; subtracting dynamic loader startup from `fe_only - FE_stages` (`26.35 - 21.01 - 1.12 = 4.22 M`) matches the published `#5522` `Opt-1` cost `4.22 M cyc:u` (`7.70 cyc/act-tok`, `7.78 cyc/M0-tok`).)*

### 3.3 Incremental Bottom-Up Zen 5 Silicon Table (`sqlite3.c`, 3-Placement Medians, Both Denominators)

Actual body tokens on `42f304a6c` (`-DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION`, 2,544 fns): **`547,819`**. Anchored `#5505` M0 denominator: **`542,731`**. Both are reported below:

| Stage / Arm | `cyc:u` | `cyc / 547,819` (act) | `cyc / 542,731` (M0) | `insns:u` (`insns/tok`) | `IPC` | `bmiss:u` (`bmiss/tok`) | `cyc:k` | `L1I_m` | `L2DC_m` | `OpC_m` |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| **Gate ceiling (`#5523` integrated)** | **`<= 24.42 M`** | `<= 44.58` | **`<= 45.00`** | — | — | — | separate | `<= 32 KiB` | — | — |
| `Opt-1` capture (`#5522` measured) | `4.22 M` | `7.70` | `7.78` | `~11.76 M` (`21.5`) | `~2.79` | `~53.2 K` (`0.10`) | `+2.9 M` | `25.2 K` | `~0 K` | `717 K` |
| **Arm 1 `Lower`** (`skip_fin - fe`) | `46.85 M` | `85.52` | `86.33` | `121.14 M` (`221.1`) | `2.59` | `518.5 K` (`0.95`) | `+4.43 M` | `723.5 K` | `45.9 K` | `8,905 K` |
| **Arm 1 `Finalize`** (`full - skip_fin`) | `31.83 M` | `58.10` | `58.65` | `45.71 M` (`83.4`) | `1.44` | `547.2 K` (`1.00`) | `+6.48 M` | `237.8 K` | `66.9 K` | `5,207 K` |
| **Arm 1 `Lower + Finalize`** | **`78.68 M`** | **`143.63`** | **`144.97`** | `166.84 M` (`304.6`) | `2.12` | `1,065.7 K` (`1.95`) | `+10.91 M` | `961.3 K` | `112.7 K` | `14,113 K` |
| **Arm 1 Integrated (`Opt-1 + B1`)** | **`82.90 M`** | **`151.33`** | **`152.75`** | — | — | — | — | `76.7 KiB` | — | — |
| **Arm 2 `Lower`** (`skip_fin - fe`) | **`42.21 M`** | **`77.04`** | **`77.77`** | `110.56 M` (`201.8`) | `2.62` | `510.2 K` (`0.93`) | `+4.90 M` | `517.0 K` | `41.9 K` | `7,405 K` |
| **Arm 2 `Finalize`** (`full - skip_fin`) | `31.97 M` | `58.35` | `58.90` | `46.11 M` (`84.2`) | `1.44` | `551.6 K` (`1.01`) | `+6.48 M` | `287.7 K` | `65.8 K` | `5,975 K` |
| **Arm 2 `Lower + Finalize`** | **`74.17 M`** | **`135.40`** | **`136.67`** | `156.67 M` (`286.0`) | `2.11` | `1,061.9 K` (`1.94`) | `+11.38 M` | `804.6 K` | `107.6 K` | `13,380 K` |
| **Arm 2 Integrated (`Opt-1 + B1`)** | **`78.39 M`** | **`143.10`** | **`144.44`** | — | — | — | — | `64.8 KiB` | — | — |

### 3.4 Paired Cold Wall-Time (`wf_bench --pair`, `reps=15`, `repeat=2`, CPU 2, `bench/pair_*.txt`)

| Pair Comparison | `p0` median (`after itself` / `after other`) | `p512` median | `p1024` median | 3-Placement Median | Ratio |
|---|---:|---:|---:|---:|---:|
| `Arm 1` vs `Arm 2` (`--no-verify`) | `22.245` vs **`21.508 ms`** | `22.118` vs **`21.516 ms`** | `22.161` vs **`21.596 ms`** | `22.161` vs **`21.516 ms`** | **Arm 2 `0.971x` (-2.9%)** |
| `-O0` (`wf_cc`) vs `Arm 2` (`--no-verify`) | `8.879` vs `21.503 ms` | `8.877` vs `21.566 ms` | `8.889` vs `21.587 ms` | `8.879` vs `21.566 ms` | **Arm 2 `2.43x` of `-O0`** |

*(Cold end-to-end Arm 2 `21.52 ms` already exceeds `-O0`'s `8.88 ms` by `2.42x` BEFORE any optimization pass, instruction selection, register allocation, encoding, or ELF writing.)*

---

## 4. Multi-Corpus 9700X PMU (`lua33` and `raddbg_main.c`, `p0`, `r=3`)

| Corpus | Arm | Covered Body Toks | `Lower` (`cyc:u` / `cyc/tok`) | `Finalize` (`cyc:u` / `cyc/tok`) | **Total B1** (`cyc:u` / `cyc/tok`) | `insns:u` | `IPC` | `bmiss:u` | `L1I_m` |
|---|---|---:|---:|---:|---:|---:|---:|---:|---:|
| `lua33` (33 units) | Arm 1 | `197,678` (100.00%) | `23.17 M` (`117.20`) | `8.83 M` (`44.69`) | `32.00 M` (`161.89`) | `55.00 M` | `1.72` | `507.4 K` | `508.6 K` |
| `lua33` (33 units) | **Arm 2** | `197,678` (100.00%) | **`20.58 M`** (`104.12`) | **`8.61 M`** (`43.54`) | **`29.19 M`** (`147.67`) | `48.83 M` | `1.67` | `480.2 K` | `350.3 K` |
| `raddbg_main.c` | Arm 1 | `1,188,800` (84.29%) | `212.59 M` (`178.83`) | `46.37 M` (`39.01`) | `258.96 M` (`217.84`) | `908.42 M` | `3.51` | `1,487.0 K` | `2,458.1 K` |
| `raddbg_main.c` | **Arm 2** | `1,605,251` (**96.14%**) | **`144.55 M`** (`90.05`) | `56.70 M` (`35.32`) | **`201.24 M`** (`125.36`) | `516.06 M` | `2.56` | `1,730.4 K` | `1,782.9 K` |

---

## 5. Hot-Symbol Zen 5 Attribution & Silicon Floor Diagnosis (`logs/perf_top_arm2_*.txt`)

Top symbols of `arm2_p0` (`sqlite3.c`, `perf record -F 19999`, 25 iterations, `101.02 M cyc:u` total):

| Symbol | Phase | `% cycles:u` (Full) | `% branch-misses:u` (Full) | Silicon Root Cause |
|---|---|---:|---:|---|
| `wf_eval_expr` | Lower | `7.22%` | `6.22%` | Shared expression parser dispatching into `WF_B1_IR_SINK` helpers |
| `wf_opt_ssa_run_rename` | **Finalize** | **`6.73%`** | **`10.36%`** | Per-BB dom-tree DFS walk + var stack push/pop + phi edge-arg fills |
| `wf_opt_ssa_finalize` | **Finalize** | **`6.06%`** | **`7.00%`** | Per-function driver + SSA draft-to-final operand remapping + slab wiring |
| `wf_opt_compute_doms_opts` | **Finalize** | **`4.82%`** | **`6.11%`** | Cyclic-CFG RPO DFS + CHK dominator fixpoint over `42,113` BBs |
| `wf_lower_function_body_fast` | Lower | `3.40%` | `2.61%` | Statement dispatch + control-flow lowering into draft BBs |
| `wf_opt_ssa_build_cfg_direct` | **Finalize** | **`3.20%`** | **`3.92%`** | Terminator scan, pred/succ CSR construction, critical-edge / term fixups |
| `wf_opt_ssa_compute_df_idf` | **Finalize** | **`2.81%`** | **`4.60%`** | Dominance-frontier walk + IDF worklist over `>64`-var / cyclic functions |
| `wf_sink_eval_call_args_and_emit` + `wf_b1_emit_call` | Lower | `4.10%` | `3.57%` | Call arg lowering, type coercions, `call_args[]` packing |
| `wf_b1_materialize_rval` + `_slow` | Lower | `3.45%` | `3.92%` | Lazy lval/i1/const materialization & typed `LOAD` / `SSA_READ` emission |
| `wf_opt_analyze_reducible_loops` | **Finalize** | **`1.66%`** | **`2.25%`** | Tarjan SCC + back-edge natural-loop header/depth tagging |
| `wf_b1d_eval_ident_fast` + `emit_checked` + `emit_binop` + `emit_member` + `convert_id_slow` + `emit_ptradd_const` + `sink_local_decl` + `parse_decl_spec` + `ssa_read/write_var` | Lower | `~12.5%` | `~11.0%` | Cold/warm helper spread pushing `.text.wf_opt_b1 = 35.4 KiB > 32 KiB L1I` (`517 K L1I_m`, `7.40 M OpC_m`) |

### Irreducible Hardware Floor Implications for `#5520` / `#5523`

1. **L1I + Op-Cache boundary (`32 KiB` L1I):** Interleaving `Lower` (`35.4 KiB`) and `Finalize` (`29.4 KiB`) per function across `2,544` functions creates a `64.8 KiB` hot working set (>2x L1I), generating **`804.6 K L1I misses`** and **`13.38 M Op-Cache misses`** vs `-O0`'s `172.1 K` / `3.20 M`. Batching `Finalize` across the unit (instead of alternating per function) would remove inter-phase L1I thrashing, but cannot eliminate the `551.6 K` data-dependent CFG/SSA branch misses.
2. **Cytron SSA construction cost (`31.97 M cyc:u`, `551.6 K bmiss`, `+6.48 M cyc:k`):** Building full Cytron SSA (CFG CSR + CHK dominators + DF/IDF + rename + remap + Tarjan loops) on every function — including cold/trivial functions — costs **`1.54x` `-O0 FUNC_BODY` before running a single optimization pass**.
3. **Lowering-to-SSA-IR cost (`42.21 M cyc:u` even without Finalize):** Even using `-O0`'s own `c_wavefront_lower.c` parser/type-checker (`Arm 2`), emitting structured `16 B + 16 B` typed IR + draft SSA var records + exact C17 type metadata costs `2.03x` `-O0 FUNC_BODY` (`77.04 cyc/body-tok`), confirming `#4961` M1's refutation (`59.76–72.67 cyc/body-tok`).

---

## 6. Files in This Record

- `meta/env.txt`, `meta/sections_summary.txt`, `meta/readelf_*.txt`, `meta/wf_cc_sha256.txt`, `meta/nmu_wf_cc_*.txt`
- `logs/wf_opt_ir_test.log`, `logs/run2_correctness.log`, `logs/sqlite3_o0_perf_stages.txt`, `logs/perf_top_arm2_{lower,full,bmiss}.txt`, `logs/run{1,2,3,4}_env.log`
- `perf/sqlite3_{o0,arm1_*,arm2_*}_p{0,512,1024}_pass{1,2,3}.json`, `perf/{lua33,raddbg}_{arm1,arm2}_{fe_only,skip_fin,full}_pass{1,2}.json`
- `bench/pair_{arm1_vs_arm2,o0_vs_arm2}_p{0,512,1024}.txt`
- `run1_build.sh`, `run2_correctness.sh`, `run3_perf_sqlite.sh`, `run4_bench_and_profile.sh`
