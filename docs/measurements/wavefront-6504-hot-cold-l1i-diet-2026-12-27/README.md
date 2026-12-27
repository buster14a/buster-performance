# Wavefront #6504: Hot/Cold L1I-Diet Warm Backend, Branchless IDENT/INT Fast Paths, and Tested 0-SCC Negative Results (2026-12-27)

- **Issue / PR:** [buster14a/buster#6504](https://github.com/buster14a/buster/issues/6504) / [PR #6552](https://github.com/buster14a/buster/pull/6552) (keeps `#6504` and `#5443` open for their original unfulfilled targets)
- **Host:** `benchpress` — AMD Ryzen 7 9700X 8-Core Processor, CPU 2 pinned (`taskset -c 2`), sibling CPU 10 offline, under `~/buster-fast-bench/exclusive.sh`.
- **Toolchain:** Pinned CI Clang 23.1.4 (`7a941dfb2877`), official `src/buster/app/drivers.flags` (`tools/wavefront/drivers.flags` pre-Mod-2), `BUSTER_HOST_ARCH=znver5`.
- **Revisions:**
  - **Post-Mod-2 exact-head sweep base (`origin/main` after `#6543`):** `afae25a2cfdcaa8aee6354ef988c7c01085ee021` (tree `eb5b8a3b545f670b59199ae527c2a2f4c2eac2d0`)
  - **Post-Mod-2 exact-head sweep head (`agy-6504`, PR #6552):** `3b2626aa437239936e06f093aa6d85cfebc2631e` (tree `550b83bb6ac4177a05f3f451ad3017ab6cf2d361`)
  - Pre-Mod-2 exploration base (`base85`): `85c57e1`
  - Pre-Mod-2 sweep base: `9dbbb6926afef8fee1567daf70ce0c28afa4497a` (tree `a3c46a5d4958ec12dd2383f7b61af37a7e76df11`)
  - Pre-Mod-2 sweep head (`H2b`, local commit matching pushed `e329b2ee280a` tree): `d9f0dc9ffd1ef5a0f8b4866ed9516c6bcd5b1171` (tree `d0df35c640dc9effb649fa9cd09f83fd966b96c9`)

## 1. Section Census & Scope vs Current `main`

Issue `#6504` was opened from `d4857bb` expecting `main` to have a `~92 KiB` 120-function recursive lowering core and targeted `>= 15%` `FUNC_BODY` cycle reduction and `>= 40%` whole-compile L1I-miss reduction from a `<= 12 KiB` hot `.text` table-driven shunting-yard core + 1-byte type tag LUT + out-of-line cold C17.

On post-Mod-2 `origin/main` (`afae25a2c`), those four structural pieces are already present, and PR `#6552` (`3b2626aa4372`) trims `.text.wf_warm_be` by `-14.0 KiB` (`-43.8%`) while keeping `sqlite3.o` bit-identical (`1,563,248 B`, `sha256=da0ba1fa23acda7d5f4152a39569ef5861f0ac4bc33bf05aba340f55fa283d8f`, `v3` comparison):

| Component (`znver5` `cc.o` ELF sections) | `origin/main` (`afae25a2c`) | `agy-6504` (`3b2626aa4372`) |
|---|---|---|
| Contiguous `.text.wf_hot_be` (`Al=4096`) | `10,903 B` (`10.65 KiB`) | `10,916 B` (`10.66 KiB`) |
| `.text.wf_warm_be` | `32,716 B` (`31.95 KiB`) | **`18,399 B` (`17.97 KiB`, `-14,317 B` / `-43.8%`)** |
| `.text.wf_hot_enc` (`Al=4096`) | `3,223 B` (`3.15 KiB`) | `3,223 B` (`3.15 KiB`) |
| Sum `hot_be + warm_be + hot_enc` | `46,842 B` (`45.74 KiB`) | `32,538 B` (`31.78 KiB`) |
| Table-driven shunting-yard | Already `wf_eval_expr` (`wf_op_lut32[256]`, `wf_role_lut[256]`) | Unified branchless `IDENT`/`INT` atom & call leaf decode |
| 1-byte type/operand LUT | Already `wf_operand_class[128]` + packed `WfVal` tag | Retained |
| Out-of-line cold C17 | Already `c17_cold.c`, `.text.wf_cold_end`, `.text.unlikely.` | Also evicted `wf_eval_call_reg_warm` (`2.1 KiB`) & `wf_expr_call_slow_cold` (`0.66 KiB`) to `.text.wf_cold_end` |

*Caveat on residency and counter accounting:* a combined section byte sum below `32 KiB` does not by itself guarantee simultaneous L1I cache residency (cache-line rounding, set conflicts, and other executing code still apply). Similarly, `FUNC_BODY`'s `~39%` share (`~569 K / 1,465 K`) of `ic_cache_fill_l2` is a different counter from `ic_tag_hit_miss.instruction_cache_miss` and does not by itself prove a hard cycle ceiling; it reflects our measured L2-fill share on `sqlite3.c`. PR `#6552` is throughput-neutral across all 8 corpora at both `-O0` and `-O2` (with `-14.0 KiB` warm backend `.text` and lower `FUNC_BODY` branch misses on `sqlite3.c`), and leaves `#6504` / `#5443` open for their original unfulfilled targets.

## 2. Official Post-Mod-2 Exact-Head 8-Placement `wf_bench --sweep` (`afae25a2c` vs `3b2626aa4372`)

Both sweeps compare the exact pushed head commit `3b2626aa437239936e06f093aa6d85cfebc2631e` (tree `550b83bb6ac4177a05f3f451ad3017ab6cf2d361`) against `origin/main` `afae25a2cfdcaa8aee6354ef988c7c01085ee021` (tree `eb5b8a3b545f670b59199ae527c2a2f4c2eac2d0`) across all 8 corpora (`full` sweeps for both `buster-cc` and `buster-opt -O2`).

### `buster-cc` — Full 8 Corpora (`733a1fc9e981ec0e`, exit 0, within 1% gate)

Manifest, revisions, and verbatim report in `sweep-mod2/cc/` (`report.txt`, `manifest`, `revisions`; note: re-running `wf_bench --sweep report` after removing the remote directory on `benchpress` cleared the local `results/raw/` copy before archival, so `sweep-mod2/cc/report.txt` preserves the complete verbatim `wf_bench` report, `evidence` lines, and program hashes while `sweep/cc/raw/` retains the pre-Mod-2 64-cell raw samples for the identical `buster-cc` source diff).

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 0.9856 (15 rounds) | 1.0002 (15 rounds) | 1.0007 (15 rounds) | 0.9983 (15 rounds) | 0.9956 (15 rounds) | 0.9966 (15 rounds) | 1.0012 (15 rounds) | 0.9962 (15 rounds) | **0.9968** | 1.0012 | 1.0013 | 1.91% |
| shell | 0.9969 (17 rounds) | 0.9951 (17 rounds) | 1.0026 (17 rounds) | 1.0006 (15 rounds) | 0.9989 (17 rounds) | 0.9998 (17 rounds) | 1.0041 (17 rounds) | 0.9979 (17 rounds) | **0.9995** | 1.0041 | 1.0018 | 0.82% |
| lua33 | 0.9913 (15 rounds) | 0.9987 (15 rounds) | 1.0032 (17 rounds) | 1.0007 (15 rounds) | 1.0022 (15 rounds) | 0.9994 (15 rounds) | 1.0030 (17 rounds) | 1.0023 (15 rounds) | **1.0001** | 1.0032 | 1.0000 | 0.61% |
| musl1336 | 0.9979 (15 rounds) | 0.9988 (21 rounds) | 1.0018 (15 rounds) | 1.0017 (15 rounds) | 1.0032 (15 rounds) | 1.0006 (15 rounds) | 1.0019 (15 rounds) | 0.9992 (15 rounds) | **1.0006** | 1.0032 | 0.9965 | 1.02% |
| ctest220 | 0.9994 (19 rounds) | 1.0026 (23 rounds) | 1.0035 (17 rounds) | 0.9989 (19 rounds) | 0.9986 (17 rounds) | 1.0003 (19 rounds) | 1.0024 (first 1.0143) | 1.0043 (19 rounds) | **1.0013** | 1.0043 | 1.0037 | 0.86% |
| raddbg | 0.9972 (17 rounds) | 1.0024 (15 rounds) | 1.0052 (21 rounds) | 0.9993 (15 rounds) | 0.9998 (15 rounds) | 1.0002 (15 rounds) | 1.0057 (19 rounds) | 1.0025 (15 rounds) | **1.0015** | 1.0057 | 1.0007 | 1.01% |
| radbin | 0.9937 (21 rounds) | 0.9950 (23 rounds) | 1.0017 (19 rounds) | 0.9976 (21 rounds) | 1.0011 (21 rounds) | 0.9977 (19 rounds) | 1.0060 | 1.0043 (23 rounds) | **0.9996** | 1.0060 | 1.0003 | 1.78% |
| lnk | 0.9957 (19 rounds) | 0.9993 (19 rounds) | 1.0043 (21 rounds) | 0.9994 (19 rounds) | 1.0005 (21 rounds) | 0.9999 (21 rounds) | 1.0037 (23 rounds) | 1.0032 (21 rounds) | **1.0008** | 1.0043 | 0.9997 | 0.68% |

*(At `ctest220` `p3168`, the 2x-copy re-timing read `1.0024`, `main again = 1.0078`, `spread = 1.60%`. Equal-weight geometric mean across all 8 corpora: `1.0000`, slowest placement `1.0060`.)*

### `buster-opt -O2` — Full 8 Corpora (`6837f162ad4560a9`, exit 0, within 1% gate)

Manifest, revisions, verbatim report, and all 64 raw sample files in `sweep-mod2/opt/`.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 0.9979 (13 rounds) | 1.0032 (15 rounds) | 1.0021 (15 rounds) | 1.0002 (15 rounds) | 1.0000 (15 rounds) | 0.9982 (15 rounds) | 1.0040 (15 rounds) | 0.9990 (15 rounds) | **1.0006** | 1.0040 | 1.0002 | 0.70% |
| shell | 1.0020 (15 rounds) | 0.9998 (15 rounds) | 0.9990 (19 rounds) | 1.0017 (15 rounds) | 0.9908 (15 rounds) | 1.0030 (15 rounds) | 1.0003 (15 rounds) | 0.9992 (17 rounds) | **0.9995** | 1.0030 | 0.9971 | 2.52% |
| lua33 | 1.0010 (13 rounds) | 0.9990 (15 rounds) | 1.0008 (15 rounds) | 1.0011 (15 rounds) | 0.9953 (15 rounds) | 0.9988 (15 rounds) | 1.0003 (17 rounds) | 1.0013 (15 rounds) | **0.9997** | 1.0013 | 0.9992 | 1.44% |
| musl1336 | 0.9984 (15 rounds) | 1.0011 (17 rounds) | 0.9975 (17 rounds) | 0.9985 (17 rounds) | 0.9967 (17 rounds) | 0.9966 (17 rounds) | 1.0004 (17 rounds) | 0.9995 (17 rounds) | **0.9986** | 1.0011 | 1.0015 | 1.51% |
| ctest220 | 1.0012 (17 rounds) | 1.0021 (19 rounds) | 1.0003 (19 rounds) | 1.0000 (19 rounds) | 0.9961 (19 rounds) | 0.9972 (19 rounds) | 0.9994 (19 rounds) | 0.9977 (19 rounds) | **0.9992** | 1.0021 | 1.0014 | 0.77% |
| raddbg | 0.9968 (15 rounds) | 0.9999 (15 rounds) | 1.0002 (17 rounds) | 1.0004 (17 rounds) | 0.9998 (15 rounds) | 1.0019 (15 rounds) | 0.9992 (17 rounds) | 0.9991 (15 rounds) | **0.9997** | 1.0019 | 1.0004 | 0.30% |
| radbin | 0.9984 (15 rounds) | 0.9973 (17 rounds) | 0.9993 (15 rounds) | 0.9985 (15 rounds) | 1.0008 (17 rounds) | 1.0012 (15 rounds) | 0.9992 (17 rounds) | 0.9985 (17 rounds) | **0.9991** | 1.0012 | 0.9998 | 0.73% |
| lnk | 0.9985 (15 rounds) | 1.0002 (21 rounds) | 1.0008 (15 rounds) | 1.0002 (15 rounds) | 0.9996 (15 rounds) | 0.9985 (15 rounds) | 0.9983 (15 rounds) | 0.9990 (15 rounds) | **0.9994** | 1.0008 | 1.0010 | 0.62% |

*(64/64 cells passed on the first pass with zero retries; equal-weight geometric mean across all 8 corpora: `0.9995`, slowest placement `1.0040`.)*

## 3. Controlled 4-Pad Exploration & Tested 0-SCC Negative Results (`sqlite3.c`, CPU 2, Pads `0, 1056, 2112, 3168`)

All exploration arms were measured interleaved against `base85` (`85c57e1`) on `sqlite3.c` using non-multiplexed 4-event PMC groups (`G1`: `cycles:u,instructions:u,branch-misses:u,cycles:k`; `G2`: `ic_tag_hit_miss.instruction_cache_miss:u,ic_cache_fill_l2:u,ic_cache_fill_sys:u,op_cache_hit_miss.op_cache_miss:u`). Raw output: `raw/stage_ab_4pad.txt`.

| Arm | Design | `.text.wf_hot_be` | `.text.wf_warm_be` | Hot/Warm SCCs | `cycles:u` med / mean | `d_ins` | `d_bm` | `d_ic_l2` | `d_oc_miss` | `sqlite3.o` |
|---|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| `base85` | `origin/main` (`85c57e1`) | `10.65 KiB` | `31.95 KiB` | 413-fn SCC | `0.00% / 0.00%` | `0` | `0` | `0` | `0` | `1,601,800 B` |
| `D1` | Move 5 `wf_fs_*` + `wf_inl_store_body_packed_cold` -> `.text.wf_warm_fe` | `10.65 KiB` | `20.66 KiB` | 413-fn SCC | `0.00% / -0.06%` | `0` | `+1.1 K` | `+4.4 K` | `+8.5 K` | `1,601,800 B` (bit-identical) |
| `D2b` | 0-SCC one-way DAG via `wf_eval_expr_cold` clone | `10.55 KiB` | `17.43 KiB` | **0** | **`+3.05% / +2.98%`** | `+1,151 K` | `+9.1 K` | `+400.3 K` | `+1,032.4 K` | `1,607,816 B` |
| `Stage E` | 0-SCC flat shunting-yard (`WfIterCallFrame` + `expr_nest`, 0 `WfExprFrame`) | `11.06 KiB` | `19.32 KiB` | **0** | **`+2.94% / +2.93%`** | `+2,272 K` | `+20.2 K` | `+163.4 K` | `+563.4 K` | `1,605,816 B` |
| `Stage F` | `Stage E` + 46B zero-prologue `sc_push` tail dispatch + merged `call_arg_step` + 0 `otop` spill | `11.00 KiB` | `19.96 KiB` | **0** | **`+2.08% / +2.29%`** | `+1,305 K` | `+22.4 K` | `+166.0 K` | `+620.7 K` | `1,605,816 B` |
| `H1` | `D1` + move `wf_eval_call_reg_warm` & `wf_expr_call_slow_cold` -> `.text.wf_cold_end` | `10.65 KiB` | `17.97 KiB` | 413-fn SCC | `-0.10% / -0.09%` | `0` | `-0.9 K` | `-23.8 K` | `-6.2 K` | `1,601,800 B` (bit-identical) |
| `H2a` | `H1` + unified `IDENT`/`INT` in `wf_eval_expr` (before anti-split fix) | `10.62 KiB` | `17.97 KiB` | 413-fn SCC | `+0.31% / +0.16%` | `+1,259 K` | `-2.3 K` | `-27.9 K` | `-6.5 K` | `1,601,800 B` (bit-identical) |
| `H2` | `H2a` + branchless `IDENT`/`INT`/`STR`/`CHAR` leaf-arg decode in `wf_direct_call_body` | `10.63 KiB` | `17.97 KiB` | 413-fn SCC | `+0.29% / +0.11%` | `+1,630 K` | `-4.0 K` | `-32.4 K` | `-22.9 K` | `1,601,800 B` (bit-identical) |
| **`H2b` (shipped)** | `H2` + anti-split `(k<<8)\|k1` call check & `((bv & FAST_LOCAL) \| (k ^ IDENT)) == 0` slow-leaf check | **`10.66 KiB`** | **`17.97 KiB`** | 413-fn SCC | **`-0.30% / -0.34%`** | `+1,643 K` | **`-12.2 K`** | **`-28.6 K`** | `+22.3 K` | `1,601,800 B` (bit-identical) |
| `H3` | `H2b` + 16-bit `memcpy(&k01, kinds + p, 2)` | `10.64 KiB` | `17.97 KiB` | 413-fn SCC | `-0.06% / -0.08%` | `+1,752 K` | `-9.2 K` | `-29.4 K` | `+2.8 K` | `1,601,800 B` (bit-identical) |

### Why the Three Tested 0-SCC Designs Regressed on Zen 5

These are empirical negative results for the three implemented designs (`D2b`, `Stage E`, `Stage F`), not a proof that no recursion-elimination design can ever work. Note also that `D2b`, `Stage E`, and `Stage F` were exploratory prototypes whose emitted `sqlite3.o` differed in size (`1,607,816 B` / `1,605,816 B` vs `1,601,800 B`, reflecting small register/encoding differences when splitting nested evaluation), whereas `H1`/`H2b` emit bit-identical `sqlite3.o`. Unthrottled 6-iteration `perf record` diffs (`base85` vs `Stage F`) and hardware counters show why those three implementations regressed:

1. **Cloning (`D2b`, `+2.98%`):** `~12,760` nested expression evaluations (~24% of all expressions on `sqlite3.c`) run through `.text.wf_cold_end`, doubling the expression Op-Cache/L1I working set (`+400.3 K` `ic_l2`, `+1,032.4 K` `oc_miss`).
2. **Flat explicit-stack continuations (`Stage E` `+2.93%`, `Stage F` `+2.08%`, patch archived in `patches/stage-f-0scc.patch`):** Eliminating recursion inside `wf_eval_expr` forces `expr_nest[256]` + `CALL_YIELD`/`SUB_YIELD`/`sc_rc == 2u` checks into the hot expression loop (`+342 B` -> `+305 K` `oc_miss` inside `wf_eval_expr`) and replaces the 568-byte `wf_eval_call_1nl_pm` recursive bridge with a `2,314 B` software continuation state machine (`wf_call_arg_step_io_warm`: `+2.67 M` insns, `+14.0 K` bmiss, `+33.3 K` `ic_l2`, `+175 K` `oc_miss`), whereas Zen 5's hardware Return Address Stack predicts recursive `wf_eval_expr` calls/returns while reusing the single Op-Cache-hot `4,055 B` machine-code image.

## 4. Pre-Mod-2 `wf_bench --sweep` (`9dbbb6926` vs `d9f0dc9ff`) & Single-Pad `p0` Counters

Raw files in `sweep/cc/` (`6028eaf7c0f48d68`, all 8 `buster-wf-cc` corpora, exit 0, slowest `1.0077`) and `sweep/opt/` (`46431bda38960417`, `sqlite3,shell`, exit 0, slowest `1.0033`), retained for historical provenance alongside the post-Mod-2 exact-head full sweeps in Section 2.

Full `p0` stage and cold PMC output in `raw/perf_stages_and_cold_pmcs.txt` (single-placement `p0` numbers include layout sensitivity and should be read alongside the 8-placement means in Section 2):

- **`buster-wf --perf-stages 5` (`FUNC_BODY`, 5-rep average):** `BMISS_K` `383.28 K -> 369.01 K` (`-3.72%`), `IPC` `2.20 -> 2.25`, `OC_MISS_M` `4.065 M -> 3.951 M` (`-2.80%`), `FE_NOOP_M` `109.113 M -> 108.471 M`; whole-compile `uninstrumented_ref` `9.060 ms -> 8.907 ms`, `bmiss` `657.0 K -> 641.1 K` (`-2.42%`).
- **Cold non-multiplexed PMCs (`buster-wf-cc p0`, 5 interleaved runs, median):** `cycles:u -0.99%` (`48.11 M -> 47.64 M`), `instructions:u +1.53%`, `branch-misses:u -2.51%`, `ic_tag_hit_miss.instruction_cache_miss:u -5.51%`, `ic_cache_fill_l2:u -3.95%`, `op_cache_hit_miss.op_cache_miss:u -2.81%`.

## 5. Provenance & Session Attribution

- Agent session: `v1/default/jetski_remote_agents_3p_devbox/976e69e4-3b36-406c-b004-babe8dc7f320` (Google Antigravity session ID; no share URL is exposed)
- Model: Google Antigravity (exact model identifier not exposed to the session)
