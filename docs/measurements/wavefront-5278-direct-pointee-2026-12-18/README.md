# Wavefront #5278: Direct-Pointee Address-Taken Precision in `wf_scan_addr_taken_cold`

Final 9700X (`benchpress`) verification, parity, code-size & callee-save census, exact RAD 1-function address-set-overflow decomposition, 3-placement paired cold compile A/B, `--perf-stages 5`, paired runtime A/B, and runtime PMC receipt for [buster14a/buster#5278](https://github.com/buster14a/buster/issues/5278) (Part of [#4961](https://github.com/buster14a/buster/issues/4961), Wave 2 rebased on top of `#5302` / `origin/main`).

## Provenance & Host

- **Date (UTC):** `2026-12-18T15:23:45Z` to `2026-12-18T15:26:50Z` (gates & call-graph verified immediately before at `15:19Z`–`15:20Z`)
- **Host:** `benchpress` — AMD Ryzen 7 9700X 8-Core Processor, Linux `6.18.50-2-lts`, `cpu2` pinned, SMT sibling `cpu10` offline (`cpu10_online=0`), governor `performance`, THP `always` / defrag `madvise`
- **Host compiler:** `clang version 23.1.4 (7a941dfb2877a0b8cf30323fefa85ad019e0b0f5)` (`-march=znver5`)
- **Base (`origin/main`, includes `#5302`, `#5348`, `#5275`, `#5309`):** `bc9f529aa15996c431fa98883414f8076940fbd2`
- **Head (`wf-5278-direct-pointee`):** commit `8db5a39a81225e0e6664aefaa29b451a1ce98d04`, tree SHA `f0ca3b56da45ac8a03bd2b3ce4f0749176050576`
- **Locking:** Every build, gate, parity check, census, and benchmark ran under per-command `~/buster-fast-bench/exclusive.sh` (`35 / 35` benchmark lock logs verified `cpu10=0 gov=performance` and `rc=0`; `9` waited politely on concurrent `#5271` lock holders before acquiring exclusive access; see `raw/locks/`).
- **Binary SHA-256s:** Recorded in `raw/out/bin_sha256.txt` (all 6 `buster-wf-cc-p{0,1040,2096}` binaries, both `buster-wf` binaries, and `buster-ld`).
- **Locked re-scope references:** [buster#5278#issuecomment-7836541402](https://github.com/buster14a/buster/issues/5278#issuecomment-7836541402) (C1/C2 dropped per `buster-performance@3b929f529`), [buster#5278#issuecomment-7811858594](https://github.com/buster14a/buster/issues/5278#issuecomment-7811858594) (placement census), and Wave 1 `#5302` baseline receipt [`wavefront-5302-trim-callee-saves-2026-12-18`](../wavefront-5302-trim-callee-saves-2026-12-18/README.md).

## Headline Results (On Top of `#5302`)

- **Policy, DCO, Call Graph, Gates & Parity:**
  - `single_return`: `0 functions break the rule`
  - `style`: `18/18` self-test pass; `0 failures, 0 entries the allowlist could lower`
  - `dco audit`: `1 signed, 0 missing, 0 trailer findings`
  - `check-call-graph`: `10 translation units, 6153 functions, 37205 calls between them, 0 cycles, 14 allowed, 0 split variables`
  - **`wf_gates --linker built` (`buster-ld`): 9/9 ALL PASS** (`build`, `self` incl. `pointee_addr` with `objdump` placement checks + 65 tile targets `16..80`, `tile`, `ctest` 220/220, `sqlite`, `lua`, `musl` 1336/1336, `rad` 5/5 + 8/8, `san` ASan+UBSan + `BUSTER_WF_CHECK_LABELS=1` across 21 value fixtures + all corpora)
  - **`wf_gates --linker clang`: 5/5 runtime gates ALL PASS**
  - **Linker & runtime parity:** `bfd_head`, `lld_head`, `bld_head` vs `bfd_base` **15/15 byte-equal**; `c-testsuite` (`buster-ld`) **220/220 PASS**; `speedtest1 --size 15 --memdb` and `lua_suite_400.lua` byte-identical stdout
- **Placement & Exact RAD 1-Function Overflow Separation (`14/14` exact passive `.o`/`.text` match):**
  - Pure direct-pointee skipping (holding `addr_taken_ids[64]` overflow identical on every function) promotes **`+802` parameters** and **`+85` net locals** into callee-saved registers across the 7 corpora (`-1,678` `locals_stack_at`), cutting `params_stack_at` by **`-95.4%`** on `sqlite3` (`345 -> 16`, `params_reg +299`) and **`-92.2%`** on `lua33` (`180 -> 14`, `params_reg +158` — 3.1× the bare-ident-only census because Lua 5.4 macros expand to parenthesized `&(o)->val` / `&(L->...)` / `&((p)[i])`).
  - Separately, exactly **1 shared RAD function** drops below the 64-entry `addr_taken_ids[64]` cap across `radbin` (`3 -> 2`), `lnk` (`2 -> 1`), and `raddbg` (`4 -> 3`), contributing `+1` `params_reg`, `+4` `locals_reg`, `-770` `locals_stack_at`, and `+5` `saved_used` in each of the three RAD binaries.
- **Code Size & Callee Saves (7 corpora, on top of `#5302`):**
  - **`.text` shrunk by a further `-87,075 B` (`-0.79%`)** across the 7 corpora (`-2.08%` / `-30,748 B` `sqlite3`, `-1.63%` `shell`, `-1.55%` `lua33`, `-0.88%` `lnk`, `-0.43%` `raddbg`, `-0.41%` `musl1336`, `-0.32%` `radbin`; `0 B` `ctest220`).
  - Active callee-saved pairs rise `31,994 -> 32,853` (`+859`) because newly promoted pointer params/locals now legitimately claim callee-saved registers; unused pushes stay **`0`** on `sqlite3` and `lua33` and drop slightly `1,021 -> 980` (`-41`) across the 7 corpora.
- **Paired Runtime A/B + PMC (100.00% counter running share, on top of `#5302`):**
  - **SQLite `speedtest1 --size 15 --memdb`:** `409.920 -> 391.309 ms` (**`-4.54%` / `0.9546`** after itself; **`-4.31%` / `0.9569`** after other), **`-4.22%` `cycles:u`** (`-94.31M`), **`-2.17%` `instructions:u`** (`-185.90M`), **`-1.00%` `branch-misses:u`**, **`IPC 3.827 -> 3.909` (`+2.13%`)**.
  - **Lua 5.4.8 5-script suite (400 iters):** `437.609 -> 429.166 ms` (**`-1.93%` / `0.9807`** after itself; **`-1.85%` / `0.9815`** after other), **`-1.84%` `cycles:u`** (`-43.86M`), **`IPC 5.389 -> 5.623` (`+4.33%`)**, with `+2.41%` `instructions:u` (`+308.88M`) reflecting the trade-off between `-10.23%` on `tables.lua` / `-3.36%` on `strings.lua` and `+3.69%` on `arithmetic.lua`.
- **Compile Throughput (3-placement `WF_PAD_BYTES={0,1040,2096}`, 7 corpora):**
  - **Compile-time neutral to slightly faster:** 7-corpus geomean of 3-placement medians **`0.9989` (`-0.11%`)** after itself (`0.9984` / `-0.16%` after other); `--perf-stages 5` `ENCODE` instructions drop across all 5 single-TU corpora (`-0.22%` to `-1.08%`) and `SUM_STAGES` instructions stay flat (`-0.19%` to `+0.08%`). `wf_scan_addr_taken_cold` shrinks by `48 B` (`0x2a6 -> 0x276`) with zero address/size change to `wf_lower_function`, `wf_lower_function_body_fast`, or `wf_encode_flush`.

## 1. Exact Placement & RAD 1-Function Overflow Decomposition (`summary/placement_and_overflow_decomposition.tsv`)

Measured using passive instrumentation (`scripts/make_ovf_observer.py`) with 3 arms (`base_cnt`, `head_keep_ovf_cnt` holding baseline overflow decisions fixed per function, and `head_cnt`). All 14 `base_cnt` / `head_cnt` objects matched the uninstrumented binaries (`12/14` byte-identical `.o`, `2/14` `lnk` exact `.text` match). *(Note: raw `raw/out/ovf_sep/placement_and_overflow_decomposition.tsv` retains the unmodified script output whose `text_bytes` column accidentally printed `readelf -SW` field `$6` (offset) rather than `$7` (size); exact `.text` sizes are reported in Section 2 from `dead_save_census.py`.)*

| Corpus | `ovf` (B→H) | `params_reg` Base | Pure Δ | Ovf Δ | `params_reg` Head | `params_at` (B→H) | `locals_reg` (B + Pure + Ovf = H) | `locals_at` (B + Pure + Ovf = H) | `saved_used` (B + Pure + Ovf = H) | Passive Match |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|---|
| `sqlite3` | 0→0 | 5,539 | +299 | +0 | 5,838 | 345→16 | 2,140 - 17 + 0 = 2,123 | 1,045 - 444 + 0 = 601 | 7,679 + 282 + 0 = 7,961 | EXACT/EXACT |
| `shell` | 0→0 | 1,136 | +32 | +0 | 1,168 | 39→6 | 592 - 3 + 0 = 589 | 261 - 38 + 0 = 223 | 1,728 + 29 + 0 = 1,757 | EXACT/EXACT |
| `lua33` | 0→0 | 2,192 | +158 | +0 | 2,350 | 180→14 | 884 + 2 + 0 = 886 | 359 - 79 + 0 = 280 | 3,076 + 160 + 0 = 3,236 | EXACT/EXACT |
| `musl1336` | 0→0 | 5,022 | +50 | +0 | 5,072 | 65→13 | 2,102 + 10 + 0 = 2,112 | 276 - 47 + 0 = 229 | 7,124 + 60 + 0 = 7,184 | EXACT/EXACT |
| `radbin` | 3→2 | 1,090 | +25 | +1 | 1,116 | 70→44 | 449 + 7 + 4 = 460 | 2,616 - 124 - 770 = 1,722 | 1,539 + 32 + 5 = 1,576 | EXACT/EXACT |
| `lnk` | 2→1 | 3,153 | +137 | +1 | 3,291 | 275→121 | 1,218 + 41 + 4 = 1,263 | 2,173 - 355 - 770 = 1,048 | 4,371 + 178 + 5 = 4,554 | EXACT_TEXT |
| `raddbg` | 4→3 | 3,531 | +101 | +1 | 3,633 | 288→184 | 2,008 + 45 + 4 = 2,057 | 4,666 - 591 - 770 = 3,305 | 5,539 + 146 + 5 = 5,690 | EXACT/EXACT |

*Displacement note:* In `sqlite3` (`locals_reg -17`) and `shell` (`-3`), newly un-spilled pointer parameters claim callee-saved slots (`rbx, r13, r14, r15`) before local declarations, occasionally displacing a later local to the stack. Net `saved_used` still rises cleanly across all 7 corpora (`+887` pure + `3 × 5` from the shared RAD overflow function).

## 2. Code Size & Callee-Save Census (`summary/text_and_saves.tsv`)

Measured on every object file produced by `base` (post-`#5302`) vs `head` (`scripts/dead_save_census.py` over `objdump -d` + `readelf -S`):

| Corpus | Objs | Funcs | `.text` Base (B) | `.text` Head (B) | Delta (B) | Delta (%) | Pushed Base | Pushed Head | Pushed Δ | Unused Base | Unused Head |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| `sqlite3` | 1 | 2,544 | 1,477,165 | 1,446,417 | -30,748 | **-2.08%** | 7,679 | 7,961 | +282 | 0 | 0 |
| `shell` | 1 | 546 | 419,411 | 412,555 | -6,856 | **-1.63%** | 1,731 | 1,760 | +29 | 3 | 3 |
| `lua33` | 33 | 1,088 | 383,727 | 377,777 | -5,950 | **-1.55%** | 3,076 | 3,236 | +160 | 0 | 0 |
| `musl1336` | 1,336 | 2,924 | 1,138,309 | 1,133,615 | -4,694 | -0.41% | 7,098 | 7,156 | +58 | 57 | 57 |
| `radbin` | 1 | 610 | 1,019,840 | 1,016,573 | -3,267 | -0.32% | 1,584 | 1,614 | +30 | 45 | 38 |
| `lnk` | 1 | 1,670 | 1,631,727 | 1,617,448 | -14,279 | -0.88% | 4,412 | 4,586 | +174 | 41 | 32 |
| `raddbg` | 1 | 2,465 | 5,000,480 | 4,979,199 | -21,281 | -0.43% | 6,414 | 6,540 | +126 | 875 | 850 |
| **`TOTAL_7`** | **1,374** | **11,847** | **11,070,659** | **10,983,584** | **-87,075** | **-0.79%** | **31,994** | **32,853** | **+859** | **1,021** | **980** |
| `ctest220` | 220 | 431 | 112,133 | 112,133 | +0 | +0.00% | 334 | 334 | +0 | 21 | 21 |

## 3. Paired Runtime A/B (`summary/ab_runtime.tsv`)

Measured with `wf_bench --pair` (`n=11` rounds after warmup, 2 consecutive runs per arm, `cpu2` pinned, `cpu10` offline):

| Benchmark | `n` | Base Self (ms) | Head Self (ms) | Self Ratio | Self Delta | Base Other (ms) | Head Other (ms) | Other Ratio | Other Delta |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| **SQLite `speedtest1 --size 15 --memdb`** | 11 | 409.920 | 391.309 | **0.9546** | **-4.54%** | 407.217 | 389.672 | **0.9569** | **-4.31%** |
| **Lua 5.4.8 5-script suite (×400)** | 11 | 437.609 | 429.166 | **0.9807** | **-1.93%** | 437.710 | 429.616 | **0.9815** | **-1.85%** |
| ↳ `tables.lua` (×400) | 11 | 118.833 | 106.680 | **0.8977** | **-10.23%** | 119.002 | 106.454 | **0.8946** | **-10.54%** |
| ↳ `strings.lua` (×400) | 11 | 18.829 | 18.197 | 0.9664 | -3.36% | 18.891 | 18.139 | 0.9602 | -3.98% |
| ↳ `calls.lua` (×400) | 11 | 156.698 | 156.108 | 0.9962 | -0.38% | 155.676 | 156.184 | 1.0033 | +0.33% |
| ↳ `closures.lua` (×400) | 11 | 9.696 | 9.898 | 1.0209 | +2.09% | 9.709 | 9.879 | 1.0175 | +1.75% |
| ↳ `arithmetic.lua` (×400) | 11 | 131.438 | 136.286 | 1.0369 | +3.69% | 131.572 | 136.249 | 1.0355 | +3.55% |

*Per-script note:* `tables.lua` drops by `-10.23%` (`-12.15 ms`) and `strings.lua` by `-3.36%` because table/string C helpers (`luaH_*`, `luaS_*`, etc.) keep pointer parameters (`L`, `t`, `key`) in `rbx..r15` instead of spilling to stack. `arithmetic.lua` slows by `+3.69%` (`+4.85 ms`) and `closures.lua` by `+2.09%` (`+0.20 ms`) — consistent with `+2.41%` retired instructions (`+160` active callee-saved prologue/epilogue pairs and slot displacement / alignment shifts in hot interpreter paths) — while eliminating stack-load latency chains raises overall Lua IPC by `+4.33%` (`5.389 -> 5.623`) for a net `-1.93%` wall / `-1.84%` cycle gain on the 5-script suite.

## 4. Runtime PMC Verification (`summary/pmc_runtime.tsv`)

Measured with `perf stat -r 5 -j -e cycles:u,instructions:u,branches:u,branch-misses:u` (`100.00%` running share and `event-runtime > 0` on every event):

| Benchmark | Event | Base | Head | Delta | Delta (%) | Var (Base / Head) | Running |
|---|---|---:|---:|---:|---:|---:|---:|
| `speedtest1` | `cycles:u` | 2,237,374,894 | 2,143,067,185 | -94,307,709 | **-4.22%** | 0.10% / 0.12% | 100.00% |
| `speedtest1` | `instructions:u` | 8,563,195,021 | 8,377,296,010 | -185,899,011 | **-2.17%** | 0.00% / 0.00% | 100.00% |
| `speedtest1` | `branches:u` | 1,905,501,331 | 1,905,501,458 | +127 | +0.00% | 0.00% / 0.00% | 100.00% |
| `speedtest1` | `branch-misses:u` | 6,638,298 | 6,571,814 | -66,484 | -1.00% | 0.79% / 0.54% | 100.00% |
| `speedtest1` | IPC | 3.827 | 3.909 | +0.082 | **+2.13%** | — | — |
| `lua_suite` | `cycles:u` | 2,381,247,024 | 2,337,384,500 | -43,862,524 | **-1.84%** | 0.13% / 0.03% | 100.00% |
| `lua_suite` | `instructions:u` | 12,833,648,840 | 13,142,531,825 | +308,882,985 | +2.41% | 0.00% / 0.00% | 100.00% |
| `lua_suite` | `branches:u` | 1,248,593,111 | 1,248,731,050 | +137,939 | +0.01% | 0.01% / 0.01% | 100.00% |
| `lua_suite` | `branch-misses:u` | 4,841,357 | 4,929,086 | +87,729 | +1.81% | 0.17% / 0.27% | 100.00% |
| `lua_suite` | IPC | 5.389 | 5.623 | +0.233 | **+4.33%** | — | — |

## 5. 3-Placement Paired Cold Compile A/B (`summary/ab_compile_3place.tsv`)

Measured with `wf_bench --pair` (`n=19` rounds after warmup, 2 consecutive runs per arm) across 3 code placements (`WF_PAD_BYTES={0, 1040, 2096}`) on all 7 corpora:

| Corpus | `p0` Self | `p1040` Self | `p2096` Self | **Med3 Self** | Delta | Base Med3 (ms) | Head Med3 (ms) | Med3 Other |
|---|---:|---:|---:|---:|---:|---:|---:|---:|
| `sqlite3` | 0.9967 | 0.9976 | 0.9987 | **0.9976** | -0.24% | 8.375 | 8.358 | 0.9985 (-0.15%) |
| `shell` | 0.9975 | 0.9966 | 1.0009 | **0.9975** | -0.25% | 3.171 | 3.164 | 0.9978 (-0.22%) |
| `lua33` | 0.9999 | 0.9963 | 1.0013 | **0.9999** | -0.01% | 7.851 | 7.850 | 1.0021 (+0.21%) |
| `musl1336` | 1.0005 | 0.9982 | 0.9962 | **0.9982** | -0.18% | 25.459 | 25.412 | 0.9979 (-0.21%) |
| `radbin` | 1.0003 | 0.9985 | 1.0053 | **1.0003** | +0.03% | 8.970 | 9.002 | 0.9960 (-0.40%) |
| `lnk` | 1.0008 | 0.9956 | 1.0051 | **1.0008** | +0.08% | 11.527 | 11.536 | 0.9981 (-0.19%) |
| `raddbg` | 0.9981 | 0.9925 | 1.0034 | **0.9981** | -0.19% | 33.737 | 33.673 | 0.9982 (-0.18%) |
| **Geomean (7)** | — | — | — | **0.9989** | **-0.11%** | — | — | **0.9984 (-0.16%)** |

## 6. Compile Stage Breakdown (`--perf-stages 5`, `summary/perf_stages.tsv`)

All 10 runs recorded `min_running=100.00%`:

| Corpus | Stage | Cyc Base (M) | Cyc Head (M) | Cyc Delta | Ins Base (M) | Ins Head (M) | Ins Delta | BMiss Base (K) | BMiss Head (K) | L1I Base (K) | L1I Head (K) |
|---|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| `sqlite3` | `FUNC_BODY` | 20.584 | 20.425 | -0.77% | 45.976 | 45.852 | -0.27% | 366.26 | 364.04 | 154.12 | 151.60 |
| `sqlite3` | `ENCODE` | 1.531 | 1.534 | +0.20% | 5.204 | 5.148 | -1.08% | 14.28 | 14.52 | 1.32 | 1.21 |
| `sqlite3` | `SUM_STAGES` | 42.594 | 42.467 | -0.30% | 97.644 | 97.463 | -0.19% | 630.87 | 628.15 | 277.56 | 266.54 |
| `shell` | `FUNC_BODY` | 5.934 | 5.890 | -0.74% | 14.880 | 14.871 | -0.06% | 90.72 | 90.10 | 58.77 | 58.49 |
| `shell` | `ENCODE` | 0.488 | 0.484 | -0.82% | 1.559 | 1.547 | -0.77% | 5.45 | 5.36 | 0.40 | 0.41 |
| `shell` | `SUM_STAGES` | 14.582 | 14.539 | -0.29% | 35.317 | 35.296 | -0.06% | 197.09 | 197.10 | 134.32 | 126.76 |
| `radbin` | `FUNC_BODY` | 11.870 | 12.021 | +1.27% | 34.262 | 34.367 | +0.31% | 141.51 | 143.47 | 158.16 | 159.11 |
| `radbin` | `ENCODE` | 0.842 | 0.838 | -0.48% | 3.129 | 3.122 | -0.22% | 6.00 | 5.98 | 0.67 | 0.69 |
| `radbin` | `SUM_STAGES` | 41.124 | 41.318 | +0.47% | 119.858 | 119.956 | +0.08% | 447.81 | 449.96 | 365.39 | 356.91 |
| `lnk` | `FUNC_BODY` | 21.401 | 21.393 | -0.04% | 54.414 | 54.524 | +0.20% | 285.79 | 284.55 | 324.60 | 326.76 |
| `lnk` | `ENCODE` | 1.441 | 1.431 | -0.69% | 5.169 | 5.135 | -0.66% | 11.63 | 11.58 | 1.14 | 1.30 |
| `lnk` | `SUM_STAGES` | 53.394 | 53.428 | +0.06% | 145.686 | 145.763 | +0.05% | 630.35 | 629.51 | 538.41 | 524.42 |
| `raddbg` | `FUNC_BODY` | 55.367 | 55.440 | +0.13% | 159.775 | 159.380 | -0.25% | 589.13 | 589.16 | 715.32 | 734.49 |
| `raddbg` | `ENCODE` | 4.503 | 4.492 | -0.24% | 15.876 | 15.837 | -0.25% | 33.92 | 33.92 | 6.83 | 6.38 |
| `raddbg` | `SUM_STAGES` | 147.623 | 147.857 | +0.16% | 477.700 | 477.266 | -0.09% | 1248.59 | 1249.12 | 1080.32 | 1072.89 |

Symbol sizes (`raw/out/nm/*_p0.txt`): `wf_scan_addr_taken_cold` `0x2a6 -> 0x276` (`-48 B`); `wf_lower_function` (`0x761`), `wf_lower_function_body_fast` (`0xa09`), `wf_encode_flush` (`0xca2`), and `wf_flush_mops_cold` (`0x21`) are unchanged in size and address.

## 7. Gates, Policy & Runtime Parity Receipts

- `raw/out/policy_and_dco.txt` — `single_return`, `style` (self-test + check), `dco audit`, git rev/tree SHAs
- `raw/gates/build_sh.log` & `raw/gates/call_graph.log` — `./build.sh --config Release` and `./build.sh check-call-graph --config Release`
- `raw/out/wf_bench_selftest.txt` — `wf_bench --self-test` (7/7 perf JSON reader + 2/2 `--pair` state checks)
- `raw/gates/gate_built_{build,self,tile,ctest,sqlite,lua,musl,rad,san}.log` — 9/9 PASS with `buster-ld`
- `raw/gates/gate_clang_{ctest,sqlite,lua,musl,rad}.log` — 5/5 runtime gates PASS with `clang`
- `raw/out/parity/runtime_parity.tsv` — 15/15 byte-equal across `ld.bfd`, `ld.lld`, `buster-ld` + 220/220 `c-testsuite`
- `scripts/run_gates.sh`, `scripts/run_ab_5278.sh`, `scripts/dead_save_census.py`, `scripts/make_ovf_observer.py`, `scripts/summarize_5278.py` — reproducible harness and parser scripts

---
Agent session: 89a9b461-c642-4be2-909f-4ee625c5f3e0 (Google Antigravity conversation ID; no share URL is exposed)
Model: Google Antigravity (exact model identifier not exposed to the session)
