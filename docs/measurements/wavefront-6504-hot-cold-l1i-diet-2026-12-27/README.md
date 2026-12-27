# Wavefront #6504: Hot/Cold L1I-Diet Warm Backend, Branchless IDENT/INT Fast Paths, and 0-SCC Falsification (2026-12-27)

- **Issue:** [buster14a/buster#6504](https://github.com/buster14a/buster/issues/6504)
- **Host:** `benchpress` — AMD Ryzen 7 9700X 8-Core Processor, CPU 2 pinned (`taskset -c 2`), sibling CPU 10 offline, under `~/buster-fast-bench/exclusive.sh`.
- **Toolchain:** Pinned CI Clang 23.1.4 (`7a941dfb2877`), official `tools/wavefront/drivers.flags`, `BUSTER_HOST_ARCH=znver5`.
- **Revisions:**
  - Exploration base (`base85`): `85c57e1`
  - Final sweep base: `9dbbb6926afef8fee1567daf70ce0c28afa4497a` (tree `a3c46a5d4958ec12dd2383f7b61af37a7e76df11`)
  - Final sweep head (`agy-6504`, `H2b`): `d9f0dc9ffd1ef5a0f8b4866ed9516c6bcd5b1171` (tree `d0df35c640dc9effb649fa9cd09f83fd966b96c9`)

## 1. Premise Audit vs Current `main` (Bottom-Up Zen 5 Hardware Accounting)

Issue `#6504` was opened from `d4857bb` expecting `main` to have a `~92 KiB` 120-function recursive lowering core and targeting `>= 15%` `FUNC_BODY` cycle reduction and `>= 40%` whole-compile L1I-miss reduction from a `<= 12 KiB` hot `.text` table-driven shunting-yard core + 1-byte type tag LUT + out-of-line cold C17.

Direct measurement on `origin/main` (`85c57e1` / `9dbbb69`) establishes that those four architectural pieces already exist on `main`:

| Component | State on `origin/main` (`9dbbb69`) | State on `agy-6504` (`d9f0dc9`) |
|---|---|---|
| Contiguous `.text.wf_hot_be` | `10.65 KiB` (`<= 12 KiB`, 4 fns) | `10.66 KiB` (`10,916 B`, `Al=4096`) |
| `.text.wf_warm_be` | `31.95 KiB` (`32,714 B`) | **`17.97 KiB` (`18,399 B`, `-14.0 KiB` / `-43.8%`)** |
| `.text.wf_hot_enc` | `3.15 KiB` (`3,223 B`) | `3.15 KiB` (`3,223 B`) |
| Combined `hot_be + warm_be + hot_enc` | `45.75 KiB` (`> 32 KiB` L1I) | **`31.78 KiB` (`<= 32 KiB` Zen 5 L1I)** |
| Table-driven shunting-yard | Already `wf_eval_expr` (`wf_op_lut32[256]`, `wf_role_lut[256]`) | Unified branchless `IDENT`/`INT` atom & call leaf decode |
| 1-byte type/operand LUT | Already `wf_operand_class[128]` + packed `WfVal` tag | Retained |
| Out-of-line cold C17 | Already `c_wavefront_c17_cold.c`, `.text.wf_cold_end`, `.text.unlikely.` | Also evicted `wf_eval_call_reg_warm` (`2.1 KiB`) & `wf_expr_call_slow_cold` (`0.66 KiB`) to `.text.wf_cold_end` |
| `FUNC_BODY` share of whole-compile `ic_l2` fills | `~39%` (`~569 K / 1,465 K`, `~2.17 cyc/fill` on Zen 5) | Whole-compile `>= 40%` L1I reduction from backend alone is physically unreachable |

## 2. Controlled 4-Pad Exploration (`sqlite3.c`, CPU 2, Pads `0, 1056, 2112, 3168`)

All exploration arms were measured interleaved against `base85` (`85c57e1`) on `sqlite3.c` using non-multiplexed 4-event PMC groups (`G1`: `cycles:u,instructions:u,branch-misses:u,cycles:k`; `G2`: `ic_tag_hit_miss.instruction_cache_miss:u,ic_cache_fill_l2:u,ic_cache_fill_sys:u,op_cache_hit_miss.op_cache_miss:u`). Raw output: `raw/stage_ab_4pad.txt`.

| Arm | Design | `.text.wf_hot_be` | `.text.wf_warm_be` | Hot/Warm SCCs | `cycles:u` med / mean | `d_ins` | `d_bm` | `d_ic_l2` | `d_oc_miss` | `sqlite3.o` |
|---|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| `base85` | `origin/main` (`85c57e1`) | `10.65 KiB` | `31.95 KiB` | 413-fn SCC | `0.00% / 0.00%` | `0` | `0` | `0` | `0` | `1,601,800 B` |
| `D1` | Move 5 `wf_fs_*` + `wf_inl_store_body_packed_cold` -> `.text.wf_warm_fe` | `10.65 KiB` | `20.66 KiB` | 413-fn SCC | `0.00% / -0.06%` | `0` | `+1.1 K` | `+4.4 K` | `+8.5 K` | `1,601,800 B` (bit-identical) |
| `D2b` | 0-SCC one-way $H \to W \to C$ DAG via `wf_eval_expr_cold` clone | `10.55 KiB` | `17.43 KiB` | **0** | **`+3.05% / +2.98%`** | `+1,151 K` | `+9.1 K` | `+400.3 K` | `+1,032.4 K` | `1,607,816 B` |
| `Stage E` | 0-SCC flat shunting-yard (`WfIterCallFrame` + `expr_nest`, 0 `WfExprFrame`) | `11.06 KiB` | `19.32 KiB` | **0** | **`+2.94% / +2.93%`** | `+2,272 K` | `+20.2 K` | `+163.4 K` | `+563.4 K` | `1,605,816 B` |
| `Stage F` | `Stage E` + 46B zero-prologue `sc_push` tail dispatch + merged `call_arg_step` + 0 `otop` spill | `11.00 KiB` | `19.96 KiB` | **0** | **`+2.08% / +2.29%`** | `+1,305 K` | `+22.4 K` | `+166.0 K` | `+620.7 K` | `1,605,816 B` |
| `H1` | `D1` + move `wf_eval_call_reg_warm` & `wf_expr_call_slow_cold` -> `.text.wf_cold_end` | `10.65 KiB` | `17.97 KiB` | 413-fn SCC | `-0.10% / -0.09%` | `0` | `-0.9 K` | `-23.8 K` | `-6.2 K` | `1,601,800 B` (bit-identical) |
| `H2a` | `H1` + unified `IDENT`/`INT` in `wf_eval_expr` (before anti-split fix) | `10.62 KiB` | `17.97 KiB` | 413-fn SCC | `+0.31% / +0.16%` | `+1,259 K` | `-2.3 K` | `-27.9 K` | `-6.5 K` | `1,601,800 B` (bit-identical) |
| `H2` | `H2a` + branchless `IDENT`/`INT`/`STR`/`CHAR` leaf-arg decode in `wf_direct_call_body` | `10.63 KiB` | `17.97 KiB` | 413-fn SCC | `+0.29% / +0.11%` | `+1,630 K` | `-4.0 K` | `-32.4 K` | `-22.9 K` | `1,601,800 B` (bit-identical) |
| **`H2b` (shipped)** | `H2` + anti-split `(k<<8)\|k1` call check & `((bv & FAST_LOCAL) \| (k ^ IDENT)) == 0` slow-leaf check | **`10.66 KiB`** | **`17.97 KiB`** | 413-fn SCC | **`-0.30% / -0.34%`** | `+1,643 K` | **`-12.2 K`** | **`-28.6 K`** | `+22.3 K` | `1,601,800 B` (bit-identical) |
| `H3` | `H2b` + 16-bit `memcpy(&k01, kinds + p, 2)` | `10.64 KiB` | `17.97 KiB` | 413-fn SCC | `-0.06% / -0.08%` | `+1,752 K` | `-9.2 K` | `-29.4 K` | `+2.8 K` | `1,601,800 B` (bit-identical) |

### Why 0-SCC Removal of `wf_eval_expr` Recursion Regressed on Zen 5

Unthrottled 6-iteration `perf record` diffs (`base85` vs `Stage F`) and hardware counters establish the exact mechanism:

1. **Cloning (`D2b`, `+2.98%`):** `~12,760` nested expression evaluations (~24% of all expressions on `sqlite3.c`) run through `.text.wf_cold_end`, doubling the expression Op-Cache/L1I working set (`+400.3 K` `ic_l2`, `+1,032.4 K` `oc_miss`).
2. **Flat explicit-stack continuations (`Stage E` `+2.93%`, `Stage F` `+2.08%`, patch archived in `patches/stage-f-0scc.patch`):** Eliminating recursion inside `wf_eval_expr` forces `expr_nest[256]` + `CALL_YIELD`/`SUB_YIELD`/`sc_rc == 2u` checks into the hot expression loop (`+342 B` -> `+305 K` `oc_miss` inside `wf_eval_expr`) and replaces the 568-byte `wf_eval_call_1nl_pm` recursive bridge with a `2,314 B` software continuation state machine (`wf_call_arg_step_io_warm`: `+2.67 M` insns, `+14.0 K` bmiss, `+33.3 K` `ic_l2`, `+175 K` `oc_miss`), while Zen 5's hardware Return Address Stack predicts recursive `wf_eval_expr` calls/returns with zero mispredicts and reuses the single Op-Cache-hot `4,055 B` machine-code image.

## 3. Official 8-Placement `wf_bench --sweep` Results (`9dbbb6926` vs `d9f0dc9ff`)

### `buster-wf-cc` — All 8 Corpora (`6028eaf7c0f48d68`, exit 0, within 1% gate)

Raw files in `sweep/cc/`.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 0.9953 (15 rounds) | 0.9917 (15 rounds) | 1.0005 (15 rounds) | 1.0000 (15 rounds) | 0.9954 (15 rounds) | 1.0001 (15 rounds) | 1.0017 (15 rounds) | 0.9920 (15 rounds) | **0.9971** | 1.0017 | 1.0001 | 1.78% |
| shell | 0.9960 (17 rounds) | 0.9935 (17 rounds) | 1.0034 (17 rounds) | 1.0004 (17 rounds) | 0.9994 (17 rounds) | 0.9969 (17 rounds) | 1.0043 (19 rounds) | 0.9997 (17 rounds) | **0.9992** | 1.0043 | 1.0022 | 1.08% |
| lua33 | 0.9918 (15 rounds) | 0.9991 (15 rounds) | 1.0045 (19 rounds) | 0.9992 (15 rounds) | 1.0016 (17 rounds) | 0.9975 (15 rounds) | 1.0033 (15 rounds) | 1.0016 (15 rounds) | **0.9998** | 1.0045 | 0.9998 | 0.67% |
| musl1336 | 0.9972 (15 rounds) | 0.9977 (15 rounds) | 0.9983 (15 rounds) | 1.0014 (15 rounds) | 1.0029 (15 rounds) | 1.0036 (15 rounds) | 1.0004 (15 rounds) | 0.9986 (15 rounds) | **1.0000** | 1.0036 | 0.9998 | 0.95% |
| ctest220 | 0.9959 (21 rounds) | 0.9990 (19 rounds) | 0.9986 (19 rounds) | 1.0000 (19 rounds) | 0.9983 (19 rounds) | 0.9997 (19 rounds) | 1.0039 (19 rounds) | 1.0029 (19 rounds) | **0.9998** | 1.0039 | 1.0047 | 1.43% |
| raddbg | 0.9989 (15 rounds) | 0.9997 (15 rounds) | 1.0075 | 1.0016 (15 rounds) | 1.0015 (15 rounds) | 1.0021 (15 rounds) | 1.0041 (17 rounds) | 1.0042 (17 rounds) | **1.0025** | 1.0075 | 0.9989 | 1.18% |
| radbin | 0.9923 (23 rounds) | 1.0015 (21 rounds) | 1.0037 (23 rounds) | 1.0021 (21 rounds) | 0.9988 (21 rounds) | 1.0033 (21 rounds) | 1.0064 | 1.0056 (23 rounds) | **1.0017** | 1.0064 | 0.9990 | 0.78% |
| lnk | 0.9938 (19 rounds) | 1.0037 (21 rounds) | 1.0018 (21 rounds) | 1.0012 (19 rounds) | 0.9996 (21 rounds) | 1.0036 (19 rounds) | 1.0068 | 1.0077 | **1.0023** | 1.0077 | 0.9987 | 1.36% |

### `buster-wf-opt -O2` (`46431bda38960417`, exit 0, within 1% gate)

Raw files in `sweep/opt/`.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 1.0031 (15 rounds) | 1.0006 (15 rounds) | 0.9986 (15 rounds) | 1.0032 (15 rounds) | 1.0033 (13 rounds) | 0.9999 (13 rounds) | 1.0026 (15 rounds) | 1.0025 (15 rounds) | **1.0017** | 1.0033 | 1.0007 | 0.69% |
| shell | 0.9985 (15 rounds) | 0.9992 (15 rounds) | 1.0009 (15 rounds) | 1.0029 (first 1.0127) | 1.0004 (17 rounds) | 0.9992 (15 rounds) | 1.0026 (15 rounds) | 1.0026 (15 rounds) | **1.0008** | 1.0029 | 1.0008 | 0.47% |

*(At `shell` `p1584`, the 2x-copy re-timing read `1.0029`, `main again = 0.9983`, `spread = 0.36%`.)*

## 4. `buster-wf --perf-stages 5` & Cold Non-Multiplexed PMCs (`sqlite3.c`, `p0`)

Full output in `raw/perf_stages_and_cold_pmcs.txt`. Note that single-placement `p0` numbers include layout sensitivity and should be read alongside the 8-placement means above.

- **`buster-wf --perf-stages 5` (`FUNC_BODY`, 5-rep average):**
  - `BMISS_K`: `383.28 K -> 369.01 K` (**`-14.27 K`, `-3.72%`**)
  - `IPC`: `2.20 -> 2.25`
  - `OC_MISS_M`: `4.065 M -> 3.951 M` (**`-114 K`, `-2.80%`**)
  - `FE_NOOP_M`: `109.113 M -> 108.471 M` (`-642 K`)
  - Whole-compile `uninstrumented_ref`: `9.060 ms -> 8.907 ms`, `bmiss`: `657.0 K -> 641.1 K` (`-2.42%`)
- **Cold non-multiplexed PMCs (`buster-wf-cc p0`, 5 interleaved runs, median):**
  - `cycles:u`: `48,113,604 -> 47,638,590` (`-0.99%`)
  - `instructions:u`: `107,482,251 -> 109,125,604` (`+1.53%`)
  - `branch-misses:u`: `665,673 -> 648,979` (`-2.51%`)
  - `ic_tag_hit_miss.instruction_cache_miss:u`: `4,014,076 -> 3,792,953` (`-5.51%`)
  - `ic_cache_fill_l2:u`: `1,496,439 -> 1,437,346` (`-3.95%`)
  - `op_cache_hit_miss.op_cache_miss:u`: `6,897,662 -> 6,703,582` (`-2.81%`)

## 5. Provenance & Session Attribution

- Agent session: `v1/default/jetski_remote_agents_3p_devbox/976e69e4-3b36-406c-b004-babe8dc7f320` (Google Antigravity session ID; no share URL is exposed)
- Model: Google Antigravity (exact model identifier not exposed to the session)
