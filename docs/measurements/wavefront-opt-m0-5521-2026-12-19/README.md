# Wavefront Optimizing Path M0: Consolidated 9700X Baselines, Corpus Census & Same-Binary A/A Controls (`buster#5521`)

Consolidated single-revision post-#5486 baseline, exact corpus/CFG/leaf/instruction census, and same-binary A/A noise calibration for the Wavefront Optimizing Path master plan ([buster#5520](https://github.com/buster14a/buster/issues/5520)) and M0 milestone ([buster#5521](https://github.com/buster14a/buster/issues/5521)).

---

## 1. Provenance & Test Environment

| Field | Value |
|---|---|
| Target `buster` base revision | `d5a07e542d1ca0ed7b2ed618402d7781757f9da3` (`origin/main`, post-#5486 / post-#5530) |
| PR head revision (`antigravity/wavefront-5521-m0`) | `01814a910430629268da0130c696d43b055e50e9` (`wf_cc.o` SHA-256 **bit-for-bit identical** to `d5a07e542`; all M0.3 census hooks compile out under `#if BUSTER_WF_ENABLE_TRACE`) |
| Host | `benchpress` — AMD Ryzen 7 9700X 8-Core Processor (Zen 5, 8×32 KiB L1I, 8×48 KiB L1D, 8×1 MiB L2, 32 MiB L3) |
| Kernel & CPU isolation | Linux `6.18.50-2-lts`; pinned to CPU 2 (`thread_siblings_list=2`, SMT sibling offline), `amd-pstate-epp` (`scaling_governor=performance`, `energy_performance_preference=performance`), all holds under `exclusive.sh` |
| Toolchain (CI Clang) | `clang version 23.1.4` (`7a941dfb2877a0b8cf30323fefa85ad019e0b0f5`), staged at `/home/david/.cache/buster/benchpress-clang/efdd1dbd089b99bfcfcde7b8eb1236163f2e88df5a981cca4f783ec9cb5e0378/bin/clang` |
| External disassembler | `/usr/bin/llvm-objdump` |
| Corpora | Frozen corpus `/var/lib/buster-9700x/corpora/preprocessor-391e729af658` (`sqlite3.c` 9,507,037 B, `shell.c` 1,182,638 B, `musl` 1,336 generic `.c` units 1,464,170 B); `speedtest1.c` (SHA-256 `b5eaf4bbcbb320fd8eb3f3e6c4cd5f51a64dd0cd70efe969634d1785e3419675`); Lua `5.4.8` (33 units, 702,440 B); RAD Debugger `5b0d5f6` (`raddbg`, `lnk`, `radbin`) |
| `buster-wf-cc` placement binaries (SHA-256) | `p0`: `e06db106987188b526e5a2e716472fa94af8a38c83266f85f358c71272fec638`; `p1040`: `a5f99eba720a2d668451bb6c858a9512f095366dc9cb0c949141f5352372e11f`; `p2096`: `c35d98034111b691b49ebd7fc0008455bb46cbfe9c7ac9d2a0a59fd5a1471545` |

### `M0.1` Verification Receipt (`raw/m01_check_full.txt`)

All four restored runtime benchmark suites pass full correctness and checksum verification on `benchpress` under CI Clang 23.1.4 (`-O0`, `-O2`, `-O3` × `-march=x86-64` & `-march=znver5`) and Wavefront `-O0` (`buster-wf-cc`):

- **`array_loops` (28 kernels):** 28/28 bit-equal across Clang (`-O0`/`-O2`/`-O3` `x86-64` & `-ffp-contract=off` `znver5`) and Wavefront `-O0`. For full-speed runtime benchmarking (`M0.2b`), Clang `-march=znver5` uses its default FP contraction (`-ffp-contract=on`, zero sandbagging); all 23 non-FMA kernels remain bit-equal across all 7 configs, and all 28/28 kernels are bit-equal across `clang_o0_z5` / `clang_o2_z5` / `clang_o3_z5`.
- **`track2` (`T1`–`T5` plain + legality + guard-page probes):** All `T1`–`T5` plain references, non-`restrict` overlap tests (`T1`/`T2`/`T4`), known-extent vs. decayed-pointer refusal tests (`T4`/`T5`), and forked `mmap`+`mprotect(PROT_NONE)` guard-page probes PASS across all 7 configs. C17 `t[static N]` parameter contracts (`tests/wavefront/opt_bench/track2_c17_static.c`) PASS across all 6 CI Clang configs; Wavefront `-O0` skips `[static N]` via `-DBUSTER_T2_HAVE_C17_STATIC=0` because M0.1 uncovered an independent C17 `[static N]` ABI parameter-shifting bug in `wf_parse_fn_param_slow_cold`, filed as [buster#5531](https://github.com/buster14a/buster/issues/5531).
- **`speedtest1`:** `--verify` digest `1248168 a7fa3957840af6d608d53fcdd57a125b35385b9d1e813739` identical across all 7 compiler configs.
- **`Lua 5.4.8`:** 33 units × 3 exact `wf_gates` link orders (`ord0` alphabetical, `ord1` reverse, `ord2` LCG-`20261212` Fisher-Yates shuffle) × 5 scripts (`arithmetic`, `calls`, `closures`, `strings`, `tables`) byte-equal across all 7 compiler configs.

---

## 2. `M0.2a` Consolidated Compile-Time & Silicon Baselines

### 2.1 Cold Single-Core Compile Wall Time (7 Corpora + Floors, CPU 2)

Wavefront `-O0` values are the **median of 3 placements** (`p0`, `p1040`, `p2096`, 15 measured fresh processes per placement via `wf_bench`; `raw/silicon/wf_compile_baselines.txt`). CI Clang 23.1.4 values are single-threaded fresh-process medians via `wf_bench` (`raw/compile_clang/`). Wavefront CLI currently ignores `-march=`, so one actual Wavefront `-O0` build is compared against both `x86-64` and `znver5` Clang baselines.

| Corpus | Wavefront `-O0` (ms, 3p med) | Clang `-O0` `x86-64` (ms) | Clang `-O2` `x86-64` (ms) | Clang `-O3` `x86-64` (ms) | Clang `-O0` `znver5` (ms) | Clang `-O2` `znver5` (ms) | Clang `-O3` `znver5` (ms) | `Clang -O2 z5 / WF -O0` | `Clang -O3 z5 / WF -O0` |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| `sqlite3_wf` (`-DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION`) | **8.553** (p0 8.563 / p1040 8.540 / p2096 8.553) | 360.090 | 6,085.110 | 6,529.893 | 375.907 | 6,711.656 | 7,168.347 | **784.7×** | **838.1×** |
| `sqlite3_136` (`+MEMSYS5 +RTREE`, `#136` flags) | **8.803** (p0 8.827 / p1040 8.798 / p2096 8.803) | 373.724 | 6,364.698 | 6,810.014 | 390.460 | 7,072.140 | 7,534.764 | **803.4×** | **855.9×** |
| `shell.c` | **3.161** (p0 3.161 / p1040 3.152 / p2096 3.165) | 103.651 | 1,537.666 | 1,626.293 | 107.757 | 1,718.662 | 1,892.402 | **543.7×** | **598.7×** |
| `lua33` (33 units, single batch) | **7.705** (p0 7.705 / p1040 7.699 / p2096 7.737) | 319.703 | 1,332.886 | 1,360.689 | 334.190 | 1,464.445 | 1,487.723 | **190.1×** | **193.1×** |
| `musl1336` (1,336 generic units, single batch) | **24.232** (p0 24.232 / p1040 24.160 / p2096 24.242) | 5,218.236 | 8,054.987 | 8,143.212 | 5,466.748 | 8,707.698 | 8,811.148 | **359.3×** | **363.6×** |
| `raddbg` (`raddbg_main.c`) | **32.033** (p0 32.043 / p1040 32.033 / p2096 31.857) | 1,793.548 | 17,721.531 | 29,580.717 | 1,835.494 | 20,862.780 | 30,723.380 | **651.3×** | **959.1×** |
| `lnk` (`lnk.c`) | **11.336** (p0 11.336 / p1040 11.379 / p2096 11.330) | 534.276 | 7,153.310 | 12,295.518 | 558.973 | 9,385.601 | 13,331.469 | **827.9×** | **1,176.0×** |
| `radbin` (`radbin_main.c`) | **8.827** (p0 8.827 / p1040 8.826 / p2096 8.834) | 327.261 | 3,408.136 | 5,482.650 | 346.276 | 4,078.876 | 6,028.134 | **462.1×** | **682.9×** |

**Floors (CPU 2, `buster-wf-cc-p0` / `wc`):**
- Empty unit (`int x;`): **0.061 ms** (min 0.057, max 0.074, 67 page faults, 2,144 KiB RSS)
- `wc -c sqlite3.c` (9,507,037 B): **0.139 ms** (68.2 GB/s, 129 page faults)
- `buster-wf --no-write sqlite3_wf`: **8.873 ms** (438 faults, 27,508 KiB RSS)

### 2.2 `buster-wf-cc` `.text.wf_*` Section Footprint (`raw/wf_cc_sections.txt`)

| Section | Measured (`d5a07e542` / `01814a910`) | `#5486` Cap | Status |
|---|---:|---:|---|
| `.text.wf_hot_be` | **10,458 B** (`0x28da`) | 10,500 B | PASS (-42 B headroom) |
| `.text.wf_warm_be` | **17,896 B** (`0x45e8`) | 18,000 B | PASS (-104 B headroom) |
| Combined hot+warm BE | **28,354 B** | 28,672 B (L1I 32 KiB) | PASS (-318 B headroom) |
| `.text.wf_hot_enc` | **3,509 B** (`0x0db5`) | — | L1I resident |
| `.text.wf_hot_fe` | **20,829 B** (`0x515d`) | — | L1I resident |
| `.text.wf_warm_fe` | 236,885 B (`0x39d55`) | — | Cold/warm FE |
| `.text.wf_cold` + `.text.wf_cold_tail` | 13,621 B + 198 B | — | Cold paths |

### 2.3 Cold `sqlite3_wf` Silicon Counters (4 Non-Multiplexed Passes, `100.00%` Running, 15 Reps)

Captured on `buster-wf-cc-p0` compiling `sqlite3_wf` (`542,731` body tokens, `671,739` `--perf-stages` tokens, `259,743` logical x86-64 instructions; `raw/silicon/sqlite3_p{1..4}_*.json`):

| Metric | Cold Measured (`d5a07e542`) | Derived Rate / Ratio | Variance |
|---|---:|---|---:|
| `cycles:u` | **43,937,694** (43.94 M) | 80.96 cyc / body tok (`65.41` / perf-stages tok) | 0.11% |
| `cycles:k` | **2,852,411** (2.85 M) | 6.10% of total cycles (`334` page faults, 22.9 MiB RSS) | 2.81% |
| Total cycles (`u + k`) | **46,790,105** (46.79 M) | Implied active clock `5.555 GHz` (excl. ~0.13 ms spawn) | — |
| `instructions:u` | **100,475,924** (100.48 M) | **IPC = 2.287**, `185.13` insns / body tok (`149.58` / ps tok) | 0.00% |
| `branches:u` | **13,566,104** (13.57 M) | `13.50%` of retired user insns | 0.00% |
| `branch-misses:u` | **642,932** | **4.74%** mispredict rate (`1.185` bmiss / body tok); **`16.46–22.50 M` cycles** at Zen 5 `25.6–35` cyc/bmiss (`37.5–51.2%` of `cycles:u`!) | 0.07% |
| `L1-dcache-loads:u` / misses | **39,852,107** / **805,577** | `2.02%` L1D load miss rate | 0.02% / 0.05% |
| `L1-icache-load-misses:u` | **276,080** | `0.509` L1I misses / body tok | 0.13% |
| `op_cache_accesses:u` / misses | **36,309,128** / **5,634,734** | **84.48% Op-Cache hit rate** (`15.52%` miss) | 0.04% / 0.12% |
| **`l2_cache_req_stat.dc_access_in_l2:u`** | **1,171,159** | **L2DC hits: 1,038,187 (88.65%)**, **L2DC misses: 132,972 (11.35%)** | 0.06% |
| `l2_cache_req_stat.ic_access_in_l2:u` | **1,146,534** | L2IC hits: 1,051,019 (91.67%), L2IC misses: 95,515 (8.33%) | 0.19% |
| `l2_cache_req_stat.ic_dc_miss_in_l2:u` | **228,373** | Reconciles `132,972 + 95,515 = 228,487` (`99.95%` exact!) | 0.13% |
| `dTLB-load-misses:u` | **5,281** | Negligible (`< 0.01` / body tok) | 0.21% |

### 2.4 Warm Stage Profile (`--perf-stages 5`, `raw/silicon/sqlite3_perf_stages.txt`)

Uninstrumented warm reference: `8.162 ms/iter`, `43.652 M` cycles, `100.900 M` insns, `IPC 2.31`, `632.6 K` bmiss (`SUM_STAGES` cycle overhead `+0.36%`, `min_running=100.00%`).

| Stage | Cycles (M) | Insns (M) | IPC | Branches (M) | BMiss (K) | L1D Miss (K) | L1I Miss (K) | OC Miss (M) |
|---|---:|---:|---:|---:|---:|---:|---:|---:|
| `READ` | 0.081 | 0.001 | 0.01 | 0.000 | 0.27 | 0.05 | 0.04 | 0.002 |
| `LEX` | 9.644 | 18.722 | 1.94 | 2.814 | 129.01 | 112.77 | 101.63 | 1.119 |
| `INTERN` | 3.584 | 10.273 | 2.87 | 0.860 | 28.47 | 146.60 | 35.51 | 0.320 |
| `PP` | 5.220 | 10.698 | 2.05 | 1.677 | 69.53 | 160.10 | 35.24 | 0.651 |
| `STRUCT` | 0.774 | 2.354 | 3.04 | 0.288 | 6.68 | 61.96 | 0.29 | 0.011 |
| `FILE_SCOPE` | 1.763 | 5.362 | 3.04 | 0.944 | 22.81 | 45.51 | 8.96 | 0.194 |
| **`FUNC_BODY`** | **20.638** | **47.087** | **2.28** | **6.848** | **361.92** | **168.07** | **168.42** | **3.186** |
| `ENCODE` | 1.818 | 5.786 | 3.18 | 0.233 | 15.02 | 89.10 | 1.81 | 0.027 |
| `ELF_WRITE` | 0.287 | 0.618 | 2.15 | 0.078 | 3.47 | 26.43 | 0.12 | 0.004 |
| **SUM_STAGES** | **43.809** | **100.902** | **2.30** | **13.743** | **637.18** | **810.59** | **352.03** | **5.515** |

### 2.5 Bottom-Up Zen 5 Silicon Arithmetic & Irreducible Hardware Floor (`AGENTS.md`)

Anchored strictly to the pinned `d5a07e542` cold `sqlite3_wf` measurement (`8.553 ms`, `43.94 M` user cycles + `2.85 M` kernel cycles = `46.79 M` active cycles at `5.555 GHz` + `~0.13 ms` estimated spawn overhead; `542,731` body tokens):

1. **Irreducible Hardware Floors (Measured & Derived):**
   - **OS cold-process + input/output I/O floor:** `int x;` cold process = `0.061 ms` (`67` page faults); `wc -c sqlite3.c` = `0.139 ms`; full `sqlite3_wf` cold `cycles:k` = `2.85 M` (`0.51 ms` at `5.555 GHz`, `334` faults). Adding persistent capture + IR arenas for `-O1`/`-O2`/`-O3` (~24–40 MiB additional anonymous pages) raises cold kernel overhead by `+2.0–3.6 M` cycles (`~0.36–0.65 ms`) unless hugepages or arena reuse cap fault count.
   - **Shared frontend floor (`READ`..`FILE_SCOPE`):** Measured today at **`21.07 M` user cycles** (`47.37 M` insns, `256.8 K` bmiss = `6.57–8.99 M` bmiss cycles at `25.6–35` cyc/bmiss). This stage is shared verbatim with `-O0`; its irreducible floor on Zen 5 at current C17 semantics is bounded below by `~11–13 M` cycles (at `4.0 IPC` with ~50% fewer branch mispredicts), and today consumes **`21.07 M` user cycles** fixed before any optimization begins.
   - **Function-body lowering floor (`FUNC_BODY`):** Measured today at **`20.64 M` user cycles** (`38.03 cyc/body-tok`, `86.76 insns/body-tok`, `0.667 bmiss/body-tok` -> `9.27–12.67 M` cycles lost strictly to branch misprediction!). An optimizing builder (`B1`) that preserves C17 expression parsing while emitting structured SSA/IR rows cannot fall below the C17 syntax-dispatch + branch-mispredict floor (`~16–20 M` cycles, `~30–37 cyc/body-tok`) without changing syntax structure; hence `B1`'s `45 cyc/body-tok` (`24.42 M` cycles incl. `2.50 M` capture) is calibrated against measured reality rather than an ungrounded guess.
   - **Encoder & ELF emission floor:** Today `ENCODE + ELF_WRITE` is **`2.11 M` user cycles** (`7.00 cyc/mop`, `8.12 cyc/logical-x86-insn`, `IPC 3.18`, `L1I = 3.5 KiB` `.text.wf_hot_enc`). Even with VEX/EVEX + REX2/APX-style general encoding and exact branch relaxation (`B4`), the Zen 5 hardware floor for ~200–250 K optimized instructions is `~1.0–1.5 M` cycles (`~4–6 cyc/insn`), leaving the `#5525` `B4` ceiling (`<= 6.5 cyc/mop` / `<= 7.5 cyc/logical-insn`) well-grounded above silicon floor.

2. **Re-Anchored Compile-Time Hard Gates & Provisional Cycle Hypotheses (`sqlite3_wf`, `8.553 ms` pinned baseline):**

| Level | Hard Wall Gate (`× -O0`) | Shared FE (`cycles:u`) | Capture + Opt Sweeps (`cycles:u`, **hypothesis**) | Encode + ELF (`cycles:u`, **hypothesis**) | Total `cycles:u` | Cold `cycles:k` (**hyp.**) | Total Cycles | Projected Wall @ `5.555 GHz` (+`0.13 ms` est. spawn) | Ratio to `8.553 ms` |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| **`-O0` (measured)** | `1.00×` (**8.55 ms**) | **21.07 M** | **20.64 M** (`FUNC_BODY`) | **2.11 M** | **43.94 M** *(cold)* | **2.85 M** | **46.79 M** | **8.55 ms** *(measured)* | **1.00×** |
| `-O1` (hypothesis) | `<= 2.0×` (**17.11 ms**) | 21.07 M | 59.50 M (`2.50` cap + `26.0` Sw1 + `13.0` Sw2 + `18.0` Sw3) | 3.25 M | 83.82 M | 4.90 M | 88.72 M | 16.10 ms | 1.88× |
| `-O2` (hypothesis) | `<= 3.4×` (**29.08 ms**) | 21.07 M | 99.60 M (`4.5` cap + `30.0` Sw1 + `25.0` Sw2 + `22.0` Sw3 + `18.1` IPA/loop) | 3.75 M | 124.42 M | 5.70 M | 130.12 M | 23.55 ms | 2.75× |
| `-O3` (hypothesis) | `<= 4.2×` (**35.92 ms**) | 21.07 M | 125.60 M (`-O2` + `+26.0` unroll/T1–T5/spec) | 4.25 M | 150.92 M | 6.50 M | 157.42 M | 28.47 ms | 3.33× |

*(All `-O1`/`-O2`/`-O3` rows remain explicit hypotheses subject to `M1b` bake-offs `B1`, `B2`, and `B4`; `-O0` row is measured cold on `d5a07e542`.)*

---

## 3. `M0.3` Exact Corpus, CFG, Leaf & Logical x86-64 Instruction Census

Captured with `buster-wf --census --census-fns <path.tsv>` (`raw/census/*_fns.tsv`, `*.txt`, `*.json`), `.text` bytes from `readelf -SW` (`raw/census/text_bytes.tsv`), and exact logical x86-64 instructions decoded via `/usr/bin/llvm-objdump -d` (`raw/census/logical_insns.tsv`, plus `sqlite3_wf` verified directly in Hold 3a: `259,743` logical insns).

> **Post-#5535/#5536 review correction:** Following [PR #5535 review (`#issuecomment-7869757424`)](https://github.com/buster14a/buster/pull/5535#issuecomment-7869757424) and [PR #5536 review (`#issuecomment-7870117673`)](https://github.com/buster14a/buster/pull/5536#issuecomment-7870117673), `raw/census/` and the table below were re-collected using the exact lowered-CFG analyzer (`9500f5769`, iterative Cooper-Harvey-Kennedy immediate dominators + Hecht-Ullman dominator-back-edge DAG reducibility + Kahn exact acyclicity directly over emitted direct-branch `WF_MOP_LABEL`/`JMP`/`JCC`/`RET` events), replacing the initial token-level heuristic. Functions containing lowered computed-goto indirect jumps (`WF_CFG_EV_IND_JMP`) are reported separately as `cfg_status=unresolved_indirect` (`irreducible=-1`, `is_acyclic=-1`, never given fabricated cross-edges or counted as exact), and any OOM or missing direct-branch label reports `cfg_status=incomplete` (`0` across all 9 corpora). All 21 archived `M0.4a` compile A/A raw files were also re-verified under the strict round-keyed `wob_parse_wf_bench_raw` parser (21/21 PASS, zero missing/duplicate rounds, zero change to any `M0.4a` figure).

| Corpus | Funcs | Body Tokens | Expanded Tokens | `-O0` Mops (census) | Logical x86-64 Insns | `.text` Bytes | `Insns/Mop` | `B/Insn` | Struct Loops | Bwd Gotos (`no_struct`) | Unresolved Indirect (`goto *`) | Exact Irred. CFGs | Exact Lowered Acyclic | True Leaf | Acyclic + Leaf |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| **`sqlite3_wf`** (`#5505` / `10097b6735` flags) | **2,544** | **542,731** | 689,267 *(671,739 ps)* | 290,040 *(289,450 ps)* | **259,743** | 1,097,494 | 0.896 | 4.23 | 779 | 11 (**5**) | 0 | **1** | **1,761 (69.2%)** | **456 (17.9%)** | **343 (13.5%)** |
| `sqlite3_plain` (`-I` only, M1 flags) | 2,602 | 549,647 | 702,361 | 293,534 | 262,849 | 1,109,826 | 0.895 | 4.22 | 787 | 11 (**5**) | 0 | **1** | 1,811 (69.6%) | 447 (17.2%) | 337 (13.0%) |
| `sqlite3_136` (`+MEMSYS5 +RTREE`, `#136` flags) | 2,668 | 563,033 | 712,295 | 303,539 | 271,551 | 1,145,746 | 0.895 | 4.22 | 819 | 11 (**5**) | 0 | **1** | 1,845 (69.2%) | 483 (18.1%) | 364 (13.6%) |
| `shell.c` | 546 | 149,566 | 199,242 | 81,776 | 73,510 | 320,527 | 0.899 | 4.36 | 186 | 2 (**1**) | 0 | **1** | 359 (65.8%) | 58 (10.6%) | 37 (6.8%) |
| `lua33` (33u) | 1,088 | 194,944 | 554,920 | 82,814 | 73,262 | 291,490 | 0.885 | 3.98 | 237 | 4 (**1**) | **1** | **0** | 850 (78.1%) | 119 (10.9%) | 88 (8.1%) |
| `musl1336` (1,336u) | 2,946 | 299,210 | 5,047,506 | 269,018 | 220,717 | 939,570 | 0.820 | 4.26 | 521 | 13 (**4**) | 0 | **3** | 2,542 (86.3%) | 1,286 (43.7%) | 1,204 (40.9%) |
| `raddbg` | 2,465 | 1,444,566 | 3,724,055 | 882,331 | 796,231 | 4,187,942 | 0.902 | 5.26 | 840 | 1 (0) | 0 | **0** | 1,691 (68.6%) | 600 (24.3%) | 538 (21.8%) |
| `lnk` | 1,670 | 479,842 | 1,126,784 | 303,931 | 273,034 | 1,336,994 | 0.898 | 4.90 | 641 | 3 (0) | 0 | **0** | 1,173 (70.2%) | 365 (21.9%) | 317 (19.0%) |
| `radbin` | 610 | 309,591 | 951,854 | 185,072 | 166,515 | 856,305 | 0.900 | 5.14 | 212 | 1 (0) | 0 | **0** | 417 (68.4%) | 193 (31.6%) | 163 (26.7%) |

**Key Census Discoveries:**
1. **Exact denominator reconciliation across all three historical `sqlite3.c` counts on one revision:** `sqlite3_wf` (`2,544` funcs, `542,731` body toks — `#5505` / `10097b6735`), `sqlite3_plain` (`2,602` funcs, `549,647` body toks — M1), and `sqlite3_136` (`2,668` funcs, `563,033` body toks — `#136` `speedtest1`). B1 (`#5523`) is anchored strictly to **`542,731` body tokens** on `sqlite3_wf`.
2. **Exact lowered-CFG irreducibility & acyclicity (`#5520`, `#5523`) empirically validated (`0` `incomplete` across all 9 corpora):**
   - **5 exact direct-branch irreducible functions + 1 `unresolved_indirect` computed-goto VM dispatcher across the real-world corpora:**
     - `sqlite3.c`: **`sqlite3VdbeExec`** (`28,593` body toks, `12,132` mops — exact irreducible direct-branch CFG: nested multi-entry cycle inside its main opcode loop; missed by the earlier token heuristic).
     - `shell.c`: **`quickscan`** (exact irreducible direct-branch CFG).
     - `musl1336`: **`iconv`** (`3,288` body toks), **`mbsrtowcs`**, and **`tre_tnfa_run_backtrack`** (all exact irreducible direct-branch CFGs).
     - `lua33`: **`luaV_execute`** (`43,368` body toks, `9,154` mops, `78` computed `goto *` dispatch sites — reported separately as `cfg_status=unresolved_indirect` rather than fabricating conservative cross-edges; `0` exact direct-branch irreducible functions in the remaining `1,087` Lua functions).
     - `raddbg` / `lnk` / `radbin`: **0** irreducible functions and **0** unresolved indirect jumps (`raddbg_vsprintfcb` was a false positive in the prior token heuristic due to a `do { ... } while (0)` macro whose lowered CFG is reducible).
   - **Real-world backward-`goto` cycles with zero structured loops:** `sqlite3.c` (`5` syntactic: `vdbeRecordCompareString`, `sqlite3Step`, `sqlite3ExprDeleteNN`, `jsonParseFuncArg` are cyclic; `sqlite3BeginTrigger`'s backward `goto` reaches exit without forming a cycle -> lowered CFG acyclic), `shell.c` (`qrfInitialize`), `lua33` (`match`), `musl1336` (`mbrtowc`, `mseek`, `ms_seek`, `wms_seek`).
   - **`do { ... } while (0)` macro folding:** Exact lowered-CFG acyclicity recovers genuinely acyclic functions wrapped in `do { ... } while (0)` macros (`+121` in `musl1336` -> `86.3%`, `+66` in `raddbg` -> `68.6%`, `+144` in `lnk` -> `70.2%`, `+19` in `radbin` -> `68.4%`).
3. **Mandatory B1/B2 hard-function sizes:** `sqlite3VdbeExec` (`28,593` body toks, `12,132` mops, **exact irreducible**), `yy_reduce` (`15,704` body toks, `6,798` mops), `luaV_execute` (`43,368` body toks, `9,154` mops, **unresolved indirect / 78 computed gotos**), and RAD's largest unit `rd_frame` (`159,584` body toks, `92,485` mops).

---

## 4. `M0.2b` Consolidated Runtime Baselines (Per-Suite Separation)

All runtime measurements ran pinned to CPU 2 (no SMT sibling online) across **3 code placements** (`p0`, `p1040`, `p2096` via `pad_p*.o`) or **3 `wf_gates` Lua link orders** (`ord0`, `ord1`, `ord2`). Raw trials live in `raw/rt_baselines/`.

### 4.1 Suite 1 — Whole-Program (`speedtest1` + `Lua 5.4.8` 5 Scripts, 3-Placement/Order Medians)

| Benchmark | Wavefront `-O0` (ms) | Clang `-O0` `x86-64` | Clang `-O2` `x86-64` | Clang `-O3` `x86-64` | Clang `-O0` `znver5` | Clang `-O2` `znver5` | Clang `-O3` `znver5` | `WF -O0 / Clang -O2 z5` |
|---|---:|---:|---:|---:|---:|---:|---:|---:|
| `speedtest1` (`mix1`, WAL on `/dev/shm`) | **267.717** | 270.238 | 131.368 | 131.189 | 269.213 | **129.786** | **129.115** | 2.063× |
| `lua_arithmetic` | **59.972** | 66.632 | 32.496 | 32.000 | 66.636 | **30.998** | **31.298** | 1.935× |
| `lua_calls` | **33.426** | 46.411 | 17.468 | 18.674 | 45.587 | **17.589** | **17.818** | 1.900× |
| `lua_closures` | **91.258** | 98.331 | 45.757 | 46.073 | 101.397 | **45.699** | **45.558** | 1.997× |
| `lua_strings` | **63.832** | 69.018 | 36.661 | 37.057 | 69.152 | **36.843** | **36.271** | 1.733× |
| `lua_tables` | **67.723** | 79.733 | 32.634 | 32.351 | 78.488 | **32.573** | **32.206** | 2.079× |
| **Suite 1 Geomean (vs. Clang `-O2 znver5`)** | **1.9475×** | 2.2101× | 1.0085× | 1.0184× | 2.2083× | **1.0000×** | **0.9979×** | — |
| **Suite 1 Geomean (vs. Clang `-O3 znver5`)** | **1.9516×** | 2.2147× | 1.0106× | 1.0206× | 2.2130× | **1.0021×** | **1.0000×** | — |
| **Suite 1 Geomean (vs. Clang `-O2 x86-64`)** | **1.9311×** | 2.1915× | **1.0000×** | 1.0099× | 2.1898× | 0.9916× | 0.9895× | — |
| **Suite 1 Geomean (vs. Clang `-O3 x86-64`)** | **1.9122×** | 2.1701× | 0.9902× | **1.0000×** | 2.1684× | 0.9819× | 0.9798× | — |

**Notable Whole-Program Findings:**
- Wavefront `-O0` already beats CI Clang `-O0` on **6 of 6** benchmarks (`1.9475×` vs `2.2083×` relative to Clang `-O2 znver5`, a **13.4% geomean lead** over Clang `-O0`, peaking at 27% faster on `lua_calls`).
- Cross-link-order spread on Clang `-O2 znver5` reaches **4.28%** (`lua_calls`: `18.28 / 17.53 / 17.59 ms`) and **5.65%** (`lua_strings`: `37.87 / 36.84 / 35.78 ms`), proving that single-order Lua measurements are invalid for tight regression gates.

### 4.2 Suite 2 — Core Array & Numeric Loops (28 Kernels, 3-Placement × 3-Trial Medians)

**Suite 2 Geomean Ratios (`config / reference`):**

| Group | Reference | Wavefront `-O0` | Clang `-O0` `x86-64` | Clang `-O2` `x86-64` | Clang `-O3` `x86-64` | Clang `-O0` `znver5` | Clang `-O2` `znver5` | Clang `-O3` `znver5` |
|---|---|---:|---:|---:|---:|---:|---:|---:|
| **`core19`** (19 kernels) | `clang -O2 x86-64` | 5.5385× | 7.0792× | **1.0000×** | 0.9961× | 6.7885× | 0.1859× | 0.1855× |
| **`core19`** (19 kernels) | `clang -O2 znver5` | **29.7974×** | 38.0867× | 5.3801× | 5.3590× | 36.5226× | **1.0000×** | 0.9980× |
| **`core22`** (`core19` + 3 `f64`) | `clang -O2 x86-64` | 5.6539× | 6.9248× | **1.0000×** | 0.9969× | 6.7006× | 0.2269× | 0.2266× |
| **`core22`** (`core19` + 3 `f64`) | `clang -O2 znver5` | **24.9125×** | 30.5125× | 4.4063× | 4.3927× | 29.5246× | **1.0000×** | 0.9983× |
| **`scalar_ctrl`** (6 kernels) | `clang -O2 x86-64` | 1.8890× | 2.4029× | **1.0000×** | 0.9995× | 2.4349× | 1.1132× | 1.1116× |
| **`scalar_ctrl`** (6 kernels) | `clang -O2 znver5` | **1.6969×** | 2.1585× | 0.8983× | 0.8978× | 2.1873× | **1.0000×** | 0.9985× |

<details>
<summary>Full 28-kernel Suite 2 table (ns/element, 3-placement median)</summary>

| Kernel | Group | `wf_o0` | `clang_o0_x64` | `clang_o2_x64` | `clang_o3_x64` | `clang_o0_z5` | `clang_o2_z5` | `clang_o3_z5` |
|---|---|---:|---:|---:|---:|---:|---:|---:|
| `sum_i32` | `core19` | 0.2271 | 0.4548 | 0.0920 | 0.0918 | 0.4538 | 0.0146 | 0.0145 |
| `sum_u8` | `core19` | 0.1860 | 0.4442 | 0.0454 | 0.0454 | 0.4439 | 0.0074 | 0.0074 |
| `dot_i16` | `core19` | 0.4138 | 0.6181 | 0.0535 | 0.0532 | 0.6176 | 0.0116 | 0.0116 |
| `max_i32` | `core19` | 0.3899 | 0.4560 | 0.1441 | 0.1442 | 0.4566 | 0.0066 | 0.0066 |
| `count_eq_u8` | `core19` | 0.3479 | 0.5428 | 0.1768 | 0.1765 | 0.5421 | 0.0195 | 0.0195 |
| `cond_sum_i32` | `core19` | 0.3180 | 0.5595 | 0.1392 | 0.1392 | 0.5584 | 0.0271 | 0.0271 |
| `popcount_u64` | `core19` | 0.3680 | 0.9836 | 0.3422 | 0.3425 | 0.4658 | 0.0137 | 0.0137 |
| `aos_sum` | `core19` | 0.4698 | 0.6408 | 0.2193 | 0.2193 | 0.6431 | 0.0522 | 0.0522 |
| `add_i32` | `core19` | 0.3875 | 0.6744 | 0.0606 | 0.0609 | 0.6827 | 0.0146 | 0.0145 |
| `saxpy_f32` | `core19` | 0.7742 | 0.6383 | 0.0567 | 0.0567 | 0.6343 | 0.0152 | 0.0152 |
| `scale_u8` | `core19` | 0.4111 | 0.5546 | 0.1349 | 0.1348 | 0.5565 | 0.0187 | 0.0187 |
| `blend_u8` | `core19` | 0.7740 | 0.7654 | 0.2407 | 0.2407 | 0.7651 | 0.0289 | 0.0288 |
| `clamp_i32` | `core19` | 0.5753 | 0.9006 | 0.1084 | 0.1086 | 0.8991 | 0.0172 | 0.0172 |
| `i32_to_f32` | `core19` | 2.7874 | 0.5723 | 0.0422 | 0.0419 | 0.5694 | 0.0137 | 0.0134 |
| `fill_u32` | `core19` | 0.1965 | 0.3942 | 0.0345 | 0.0342 | 0.3935 | 0.0114 | 0.0114 |
| `copy_u8` | `core19` | 0.3623 | 0.5034 | 0.0094 | 0.0089 | 0.5023 | 0.0029 | 0.0029 |
| `stencil3_u8` | `core19` | 0.8299 | 0.8462 | 0.0518 | 0.0517 | 0.8458 | 0.0180 | 0.0180 |
| `rgb_to_gray` | `core19` | 1.4157 | 0.9309 | 0.2799 | 0.2792 | 0.9309 | 0.0480 | 0.0481 |
| `matmul_f32` | `core19` | 0.9270 | 1.0220 | 0.0814 | 0.0816 | 0.9770 | 0.0600 | 0.0600 |
| `sum_f64` | `core_f64` | 2.1045 | 2.0948 | 0.3376 | 0.3376 | 2.0951 | 0.3376 | 0.3376 |
| `daxpy_f64` | `core_f64` | 0.7754 | 0.6446 | 0.1143 | 0.1150 | 0.6404 | 0.0299 | 0.0299 |
| `dot_f64` | `core_f64` | 2.1454 | 2.1173 | 0.3393 | 0.3394 | 2.2916 | 0.6735 | 0.6735 |
| `dot_f32` | `scalar_ctrl` | 2.1590 | 2.1425 | 0.3501 | 0.3502 | 2.3189 | 0.6977 | 0.6976 |
| `prefix_sum_i32` | `scalar_ctrl` | 0.4338 | 0.6889 | 0.1839 | 0.1827 | 0.6899 | 0.1835 | 0.1823 |
| `histogram_u8` | `scalar_ctrl` | 0.3267 | 0.5440 | 0.1505 | 0.1510 | 0.5441 | 0.1440 | 0.1438 |
| `find_u8` | `scalar_ctrl` | 0.2633 | 0.4232 | 0.1833 | 0.1833 | 0.4229 | 0.1834 | 0.1833 |
| `crc32_table` | `scalar_ctrl` | 1.4422 | 1.4447 | 1.4406 | 1.4407 | 1.4447 | 1.4403 | 1.4402 |
| `fnv1a` | `scalar_ctrl` | 0.7199 | 0.7217 | 0.7194 | 0.7192 | 0.7213 | 0.7193 | 0.7193 |

</details>

*(Note: On strict-FP `dot_f32` and `dot_f64`, Clang `-O2/-O3 -march=znver5` is `~2×` slower than `-march=x86-64` because `-ffp-contract=on` contracts the loop-carried reduction into a single `vfmadd` dependency chain of higher latency while IEEE strict ordering forbids reassociating across multiple accumulators.)*

### 4.3 Suite 3 — Track-2 (`T1`–`T5`) Individual Baselines & AVX-512 Ceilings (`µs / call`)

Track-2 cases are **always reported individually** and **never pooled** into Suite 1 or Suite 2 geomeans. Sub-10 ms `hand_avx512` cases were re-timed at `>= 15 ms/run` (`raw/rt_baselines/track2_hand_refined.tsv`).

| Case | Track | `wf_o0` (µs) | Clang `-O0` `x64` | Clang `-O2` `x64` | Clang `-O3` `x64` | Clang `-O0` `z5` | Clang `-O2` `z5` | Clang `-O3` `z5` | `hand_avx512` (µs) | `Clang -O2 z5 / hand` | `Clang -O3 z5 / hand` |
|---|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| `t1_matmul_f32_480` | `T1` | 250,013.0 | 231,639.5 | 41,516.0 | 41,575.5 | 250,426.0 | 68,603.0 | 68,596.0 | **663.950** | **103.3×** | **103.3×** |
| `t1_matmul_f64_480` | `T1` | 252,105.0 | 231,581.0 | 44,840.5 | 44,824.0 | 250,375.0 | 70,379.5 | 70,329.0 | **1,455.000** | **48.4×** | **48.3×** |
| `t1_matvec_f32_480` | `T1` | 504.230 | 477.640 | 72.710 | 72.675 | 515.525 | 142.735 | 142.705 | **46.108** | **3.10×** | **3.09×** |
| `t1_fir_f32_taps64` | `T1` | 640.062 | 582.808 | 47.292 | 47.290 | 626.043 | 65.198 | 65.195 | **3.067** | **21.3×** | **21.3×** |
| `t2_compact_u8_50` | `T2` | 173.410 | 185.060 | 144.015 | 127.675 | 183.980 | 134.600 | 130.840 | **0.603** | **223.3×** | **217.0×** |
| `t2_compact_u32_50` | `T2` | 174.070 | 188.570 | 153.750 | 144.290 | 189.955 | 133.155 | 138.300 | **2.224** | **59.9×** | **62.2×** |
| `t2_compact_u64_50` | `T2` | 174.205 | 191.695 | 159.785 | 151.465 | 191.580 | 138.120 | 134.940 | **4.694** | **29.4×** | **28.8×** |
| `t3_find_u8_1023` | `T3` | 0.377 | 0.478 | 0.205 | 0.205 | 0.443 | 0.204 | 0.204 | **0.0040** | **50.7×** | **50.7×** |
| `t3_find_u8_4095` | `T3` | 1.485 | 1.745 | 0.758 | 0.759 | 1.744 | 0.759 | 0.758 | **0.0144** | **52.6×** | **52.5×** |
| `t4_lut16_4096` | `T4` | 1.798 | 2.367 | 0.638 | 0.635 | 2.365 | 0.755 | 0.755 | **0.0156** | **48.5×** | **48.5×** |
| `t4_lut64_4096` | `T4` | 1.669 | 2.550 | 0.635 | 0.636 | 2.898 | 0.774 | 0.772 | **0.0149** | **51.8×** | **51.7×** |
| `t4_lut256_4096` | `T4` | 1.485 | 2.560 | 0.599 | 0.604 | 2.555 | 0.666 | 0.667 | **0.0253** | **26.3×** | **26.3×** |
| `t5_crc_const_4096` | `T5` | 5.910 | 5.915 | 5.909 | 5.910 | 5.913 | 5.910 | 5.909 | **0.0495** | **119.3×** | **119.3×** |
| `t5_crc_runtime_4096` | `T5` | 5.910 | 5.915 | 5.910 | 5.910 | 5.915 | 5.910 | 5.909 | **0.0491** | **120.4×** | **120.4×** |

---

## 5. `M0.4` Same-Binary A/A Noise Controls & Frozen Statistical Thresholds

### 5.1 `M0.4a` Compile-Time Same-Binary A/A Control (`wf_bench --pair --reps 25`, 3 Placements × 7 Corpora = 525 Pairs)

Comparing two independent SHA-256-identical copies (`armA` vs `armB` on `/dev/shm`) of `buster-wf-cc-p{0,1040,2096}` (`raw/aa_compile/summary.txt` + `*.raw`):

| Corpus | 3-Placement Med A/A Ratio | `p0` Ratio (`p`) | `p1040` Ratio (`p`) | `p2096` Ratio (`p`) | Max `|1p A/A|` | Cross-Placement Spread |
|---|---:|---:|---:|---:|---:|---:|
| `sqlite3_wf` | **0.99985** (-0.015%) | 1.00077 (`0.052`) | 0.99975 (`0.60`) | 0.99985 (`0.73`) | 0.076% | 0.394% |
| `shell` | **1.00155** (+0.155%) | 1.00234 (`0.055`) | 0.99810 (`0.19`) | 1.00155 (`0.21`) | **0.234%** | 0.140% |
| `lua33` | **1.00019** (+0.019%) | 0.99968 (`0.67`) | 1.00019 (`0.89`) | 1.00032 (`0.81`) | 0.032% | **0.645%** |
| `musl1336` | **0.99980** (-0.020%) | 1.00103 (`0.41`) | 0.99980 (`0.28`) | 0.99945 (`0.67`) | 0.103% | 0.422% |
| `raddbg` | **1.00122** (+0.122%) | 1.00122 (`0.0051`) | 1.00029 (`0.38`) | 1.00182 (`0.00072`) | 0.182% | 0.203% |
| `lnk` | **0.99987** (-0.013%) | 1.00180 (`0.0067`) | 0.99931 (`0.034`) | 0.99987 (`0.83`) | 0.180% | 0.002% |
| `radbin` | **1.00089** (+0.089%) | 1.00089 (`0.0067`) | 0.99881 (`0.20`) | 1.00124 (`0.037`) | 0.124% | 0.112% |

**Key Compile-Time A/A Finding:** Separate identical binaries on tmpfs exhibit up to **+0.18%–+0.23%** systematic physical-page-color drift with `p < 0.001` (`raddbg p2096`: `ratio = 1.00182`, `p = 0.00072`). Therefore, `-O0` wall-time neutrality MUST combine an effect-size band above the `0.23%` A/A floor with statistical significance, alongside zero-diff `.o` / section-cap / `instructions:u` invariants.

### 5.2 `M0.4b` Runtime Same-Binary A/A Control (`wf_opt_bench --pair-run --reps 25`, 3 Placements/Orders = 75 Pairs/Benchmark)

Comparing two SHA-256-identical copies (`A` vs `B`) of the `M0.2b` binaries (`raw/aa_runtime/`):

| Suite / Benchmark | Config | 3p/3ord Med A/A Ratio | Worst Single-Placement/Order A/A Ratio (`p`) | Worst 95% CI Excursion |
|---|---|---:|---:|---:|
| **Suite 1:** `speedtest1` | `clang_o2_z5` | **1.00011** (+0.011%) | `p2096`: `0.99308` (-0.692%, `p=6.0e-8`) | `[0.9915, 0.9953]` |
| **Suite 1:** `speedtest1` | `wf_o0` | **0.99704** (-0.296%) | `p0`: `0.99541` (-0.459%, `p=6.0e-8`) | `[0.9938, 0.9962]` |
| **Suite 1:** `lua_arithmetic` | `clang_o2_z5` | **1.00030** (+0.030%) | `ord0`: `1.00076` (+0.076%, `p=0.62`) | `[0.9988, 1.0030]` |
| **Suite 1:** `lua_calls` | `clang_o2_z5` | **1.00036** (+0.036%) | `ord1`: `1.00211` (+0.211%, `p=1.00`) | `[0.9983, 1.0042]` |
| **Suite 1:** `lua_closures` | `clang_o2_z5` | **0.99762** (-0.238%) | `ord1`: `0.99653` (-0.347%, `p=0.26`) | `[0.9900, 1.0027]` |
| **Suite 1:** `lua_strings` | `clang_o2_z5` | **1.00704** (+0.704%) | `ord2`: `1.01051` (+1.051%, `p=0.17`) | `[0.9945, 1.0202]` |
| **Suite 1:** `lua_tables` | `clang_o2_z5` | **1.00099** (+0.099%) | `ord1`: `0.99145` (-0.855%, `p=8.2e-6`) | `[0.9852, 0.9956]` |
| **Suite 1 Geomean (6 benchmarks)** | `clang_o2_z5` | **1.00107** (+0.107%) | — | — |
| **Suite 2:** 7 of 8 kernels (`sum_i32`, `dot_i16`, `saxpy_f32`, `rgb_to_gray`, `matmul_f32`, `dot_f64`, `crc32_table`) | `clang_o2_z5` | **0.99958–1.00034** (`<= 0.042%`) | `sum_i32 p1040`: `0.99910` (-0.090%, `p=0.60`) | `[0.9968, 1.0051]` |
| **Suite 2:** `blend_u8` | `clang_o2_z5` | **1.00033** (+0.033%) | `p0`: `0.99514` (-0.486%, `p=0.62`) | `[0.9938, 1.0064]` |
| **Suite 2 Geomean (8 kernels)** | `clang_o2_z5` | **0.99999** (-0.001%) | — | — |
| **Suite 3:** Cache/branchless (`t1_fir`, `t3_find`, `t4_lut256`, `t5_crc`, `hand_avx512` × 2) | `clang_o2_z5` | **0.99955–1.00017** (`<= 0.045%`) | `t4_lut256 p1040`: `0.99821` (-0.179%, `p=0.44`) | `[0.9947, 1.0048]` |
| **Suite 3:** Plain strided/branchy (`t1_matmul_f32_480`, `t2_compact_u32_50`) | `clang_o2_z5` | **0.99232–0.99963** | `t2_compact_u32 p1040`: `0.98385` (-1.615%, `p=0.17`) | `[0.9539, 1.0373]` |

### 5.3 Frozen Threshold Table (Calibrated on 9700X A/A Floors — Effective for `#5520` / `#5522` / M2–M4)

Every measurement below requires `benchpress` (Ryzen 7 9700X, CPU 2, no SMT sibling online, `exclusive.sh`), `N >= 25` interleaved paired rounds per placement across all **3 placements (`p0`, `p1040`, `p2096`) or 3 Lua link orders (`ord0`, `ord1`, `ord2`)** (`75` paired observations per benchmark), reporting per-placement ratios, 3-placement median ratio, deterministic 10,000-resample bootstrap 95% CI, and paired Wilcoxon signed-rank `p`.

| Gate | Metric & Scope | Frozen Threshold | Empirical Calibration vs. Observed 9700X A/A Floor |
|---|---|---|---|
| **`-O0` Compile Neutrality (`#5522` `Opt-1.1`)** | 1,374 `wf_gates` `.o` files; `.text.wf_*` caps; `instructions:u`; cold paired `wf_bench` across 7 corpora × 3 placements | **Bit-identical `.o`** (1,374/1,374); `.text.wf_hot_be <= 10,500 B`, `.text.wf_warm_be <= 18,000 B`, sum `<= 28,672 B`; `instructions:u` delta reported (`<= +0.1%`); **3-placement median wall ratio `<= 1.0050`** (`+0.50%`), no placement with (`ratio > 1.0075` AND 95% CI lo `> 1.0025` AND `p < 0.01`) | `> 3.2×` max 3p compile A/A drift (`+0.155%`); `> 2.1×` max 1p A/A drift (`+0.234%`), preventing false failure on tmpfs page-color shifts (`raddbg` `+0.182%`, `p=0.0007`) |
| **Suite 1 (`Whole-Program`) Parity** | Equal-weighted geomean of 3p/3ord medians (`speedtest1` + 5 Lua scripts = 6 benchmarks) vs. Clang `-O2`/`-O3` (`x86-64` & `znver5`) | Geomean **`<= 1.000`** with 95% CI upper bound **`<= 1.005`** | `> 4.5×` above observed Suite 1 A/A geomean drift (`+0.107%`) |
| **Suite 1 (`Whole-Program`) Beat-Clang Lead** | Same 6-benchmark geomean vs. Clang `-O2` AND `-O3` (`x86-64` & `znver5`) | Geomean **`<= 0.985`** (`>= 1.5%` lead), 95% CI upper bound **`< 0.995`**, paired Wilcoxon **`p < 0.01`** on pooled `75`-pair benchmark sets, `>= 4/6` individual benchmarks `< 1.000` | `> 14×` observed Suite 1 A/A geomean drift (`+0.107%`); clears single-placement page-color variance (`±0.69%`) |
| **Suite 1 Per-Benchmark Regression Guard** | Each individual Suite 1 benchmark (3p/3ord median) vs. Clang reference | **`<= 1.020×`** (`+2.0%` max on any single benchmark) | `~2.8×` worst 3-order A/A drift (`lua_strings` `+0.704%`) and `~1.9×` worst single-order A/A drift (`+1.051%`); replaces uncalibrated pre-M0 `1.005×` draft |
| **Suite 2 (`Core Array Loops`) Parity** | Separate `core19` (19k), `core22` (22k incl. `f64`), and `scalar_ctrl` (6k) geomeans of 3p medians | `core19 <= 1.000`, `core22 <= 1.000`, `scalar_ctrl <= 1.000`, each 95% CI upper bound **`<= 1.005`** | `> 100×` observed Suite 2 A/A geomean drift (`-0.001%`) |
| **Suite 2 (`Core Array Loops`) Beat-Clang Lead** | `core19` and `core22` geomeans vs. Clang `-O2` AND `-O3` (`x86-64` & `znver5`) | Geomean **`<= 0.980`** (`>= 2.0%` lead), 95% CI upper bound **`< 0.995`**, paired Wilcoxon **`p < 0.01`** | `> 4×` worst single-placement kernel A/A drift (`blend_u8` `-0.486%`) |
| **Suite 2 Per-Benchmark Regression Guard** | Each individual `core22` or `scalar_ctrl` kernel (3p median) vs. Clang reference | **`<= 1.015×`** (`+1.5%` max on any single kernel) | `> 3×` worst single-placement kernel A/A drift (`0.486%`) |
| **Suite 3 (`Track-2 T1–T5`) Individual Gates** | Each of the 14 Track-2 cases evaluated **individually** (never pooled into Suite 1/2!) | Speedup targets per `#4967`–`#4971` (`>= 1.05×` minimum or issue's `hand_avx512` ceiling fraction, 95% CI strictly separated from `1.00`, `p < 0.01`); refusal/plain controls **`<= 1.030×`** | `~1.8×` worst branch-aliasing plain-kernel A/A drift (`t2_compact_u32_50` `-1.615%`); clean/vectorized kernels sit at `<= 0.18%` A/A drift |

---

## 6. Contents & Reproduction

- `raw/m01_check_full.txt` — Full 4-suite M0.1 verification log.
- `raw/wf_cc_sections.txt` — `readelf -SW` section sizes for `buster-wf-cc` (`wf_cc.o` bit-identical to `d5a07e542`).
- `raw/silicon/` — Cold 4-pass non-multiplexed `perf stat -j` JSONs (`sqlite3_p{1..4}_*.json`), warm `--perf-stages 5` (`sqlite3_perf_stages.txt`), and 3-placement cold compile baselines across all 7 corpora + floors (`wf_compile_baselines.txt`).
- `raw/compile_clang/` — CI Clang 23.1.4 compile baselines (`-O0`/`-O2`/`-O3` × `x86-64` & `znver5`) across all 7 corpora.
- `raw/census/` — Per-function CFG/leaf/token/mop TSVs (`*_fns.tsv`), full census reports (`*.txt`, `*.json`), `.text` bytes (`text_bytes.tsv`), and `llvm-objdump -d` logical x86-64 instruction counts (`logical_insns.tsv`).
- `raw/rt_baselines/` — Consolidated 7-config × 3-placement/link-order runtime data (`speedtest1_build.tsv`, `speedtest1_times.tsv`, `lua_times.tsv`, `array_loops_times.tsv`, `track2_times.tsv`, `track2_hand_refined.tsv`).
- `raw/aa_compile/` — Compile-time A/A binary SHA-256s, raw `wf_bench --pair --raw` sample logs (`21` files), and `wf_opt_bench --wf-bench-aa` summary (`summary.txt`).
- `raw/aa_runtime/` — Runtime A/A paired raw TSVs (`69` files, 25 paired rounds each) and `wf_opt_bench --pair-run` summaries (`part1_wholeprog.txt`, `part2_kernels.txt`).
- `scripts/` — Exact reproduction scripts (`hold1` through `hold6b`) executed under `exclusive.sh` on `benchpress`.
