# Wavefront #5302: Trim Unused Callee-Saved Prologue Pushes and Epilogue Reloads

Final 9700X (`benchpress`) verification, parity, dead-save census, 3-placement compile A/B, `--perf-stages 5`, paired runtime A/B, and runtime PMC receipt for [buster14a/buster#5302](https://github.com/buster14a/buster/issues/5302) (Part of [#4961](https://github.com/buster14a/buster/issues/4961), Wave 1 standalone off `origin/main`).

## Provenance & Host

- **Date (UTC):** `2026-12-18T12:54:57Z` to `2026-12-18T13:00Z`
- **Host:** `benchpress` — AMD Ryzen 7 9700X 8-Core Processor, Linux `6.18.50-2-lts`, `cpu2` pinned, SMT sibling `cpu10` offline (`cpu10_online=0`), governor `performance`, THP `always` / defrag `madvise`
- **Host compiler:** `clang version 23.1.4 (7a941dfb2877a0b8cf30323fefa85ad019e0b0f5)` (`-march=znver5`)
- **Base (`origin/main`):** `46bb39a4f08dba3b5a96c359d0ce1ffec1acf281`
- **Head tree SHA:** `55b99de382df4f21038c16b3a785f97a5e969064` (branch commit `f4f4d1b244606ea202588e24f431d742b9ee38fa`, benchpress verification commit `3e3bd6bb1b8af4ab4777ac1e40743679d9a1fccd`, byte-identical tree)
- **Locking:** Every build, gate, parity check, census, and benchmark ran under per-command `~/buster-fast-bench/exclusive.sh` (`45 / 45` lock logs verified `cpu10=0 gov=performance` and `rc=0`; see `raw/locks/`).
- **Binary SHA-256s:** Recorded in `raw/out/bin_sha256.txt` (all 6 `buster-wf-cc-p{0,1040,2096}` binaries, both `buster-wf` binaries, and `buster-ld`).
- **Baseline census reference:** [e9f1b89db](https://github.com/buster14a/buster-performance/commit/e9f1b89db) (`#5302#issuecomment-7824130774`).

## Headline Results

- **Policy, DCO, Call Graph, Gates & Parity:**
  - `single_return`: `0 functions break the rule`
  - `style`: `18/18` self-test pass; `0 failures, 0 entries the allowlist could lower`
  - `dco audit`: `1 signed, 0 missing, 0 trailer findings`
  - `check-call-graph`: `10 translation units, 6153 functions, 37205 calls, 0 cycles, 14 allowed, 0 split variables`
  - **`wf_gates`: 9/9 ALL PASS** (`build`, `self`, `tile`, `ctest` 220/220, `sqlite`, `lua`, `musl` 1336/1336, `rad` 5/5 + 8/8, `san` ASan+UBSan + `BUSTER_WF_CHECK_LABELS=1` across 19 value fixtures + all corpora)
  - **Runtime & linker parity:** `bfd_head`, `lld_head`, `bld_head` vs `bfd_base` **15/15 byte-equal**; `c-testsuite` (`buster-ld`) **220/220 PASS**
- **Code Size & Dead-Save Elimination (7 corpora):**
  - **`.text` shrunk by `-193,932 B` (`-1.67%`)** across the 7 corpora (`-4.55%` Lua, `-3.79%` musl, `-2.26%` SQLite, `-1.78%` lnk, `-1.65%` shell, `-1.07%` radbin, `-0.87%` raddbg; `-7.55%` c-testsuite).
  - **`21,548` dead callee-saved push/reload pairs (`43,096` instructions) eliminated (`95.38%` of all unused pushes)**, including **`100.00%`** on both `sqlite3` (`3,862 -> 0`) and `lua33` (`2,056 -> 0`).
- **Paired Runtime A/B + PMC (100.00% counter running share):**
  - **SQLite `speedtest1 --size 15 --memdb`:** `424.071 -> 405.971 ms` (**`-4.27%` / `0.9573`** after itself; **`-4.37%` / `0.9563`** after other), **`-4.18%` `cycles:u`** (`-97.10M`), **`-3.98%` `instructions:u`** (`-355.45M`), `IPC 3.852 -> 3.860`.
  - **Lua 5.4.8 5-script suite (400 iters):** `460.907 -> 443.132 ms` (**`-3.86%` / `0.9614`** after itself; **`-3.82%` / `0.9618`** after other), **`-4.13%` `cycles:u`** (`-103.84M`), **`-3.66%` `instructions:u`** (`-488.84M`), `IPC 5.317 -> 5.344`.
- **Compile Throughput (3-placement `WF_PAD_BYTES={0,1040,2096}`, 7 corpora):**
  - **Compile-time neutral:** 7-corpus geomean of 3-placement medians **`1.0007` (`+0.07%`)** after itself (`1.0041` / `+0.41%` after other); `--perf-stages 5` `SUM_STAGES` instructions are flat (`-0.00%` to `+0.02%`) across all 5 single-TU corpora as `ENCODE` instruction savings (`-0.49%` to `-1.05%`) offset the tiny `FUNC_BODY` patching cost (`+0.04%` to `+0.17%`).

## 1. Dead-Save & `.text` Census (`summary/dead_save_and_text.tsv`)

Measured on every object file produced by `base` vs `head` (`scripts/dead_save_census.py` over `objdump -d` + `readelf -S`):

| Corpus | Objs | Funcs | `.text` Base (B) | `.text` Head (B) | Delta (B) | Delta (%) | Pushed Base | Pushed Head | Dropped Pairs | Unused Base | Unused Head | Unused Cut |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| `sqlite3` | 1 | 2,544 | 1,537,189 | 1,502,431 | -34,758 | -2.26% | 11,541 | 7,679 | 3,862 | 3,862 | 0 | **100.00%** |
| `shell` | 1 | 546 | 440,753 | 433,481 | -7,272 | -1.65% | 2,539 | 1,731 | 808 | 811 | 3 | 99.63% |
| `lua33` | 33 | 1,088 | 406,580 | 388,076 | -18,504 | -4.55% | 5,132 | 3,076 | 2,056 | 2,056 | 0 | **100.00%** |
| `musl1336` | 1,336 | 2,924 | 1,198,584 | 1,153,197 | -45,387 | -3.79% | 12,141 | 7,098 | 5,043 | 5,100 | 57 | 98.88% |
| `radbin` | 1 | 610 | 1,066,486 | 1,055,056 | -11,430 | -1.07% | 2,858 | 1,588 | 1,270 | 1,319 | 49 | 96.29% |
| `lnk` | 1 | 1,670 | 1,720,545 | 1,689,837 | -30,708 | -1.78% | 7,829 | 4,417 | 3,412 | 3,457 | 46 | 98.67% |
| `raddbg` | 1 | 2,465 | 5,251,716 | 5,205,843 | -45,873 | -0.87% | 11,525 | 6,428 | 5,097 | 5,986 | 889 | 85.15% |
| **`TOTAL_7`** | **1,374** | **11,847** | **11,621,853** | **11,427,921** | **-193,932** | **-1.67%** | **53,565** | **32,017** | **21,548** | **22,591** | **1,044** | **95.38%** |
| `ctest220` | 220 | 431 | 128,434 | 118,732 | -9,702 | -7.55% | 1,412 | 334 | 1,078 | 1,099 | 21 | 98.09% |

*Note:* The remaining `1,044` unused pushes across the 7 corpora (chiefly `889` in `raddbg`) are in large functions with `fn_mops >= BUSTER_WF_PROLOG_TRIM_MAX_MOPS` (`1,792` mops), which deliberately stay untrimmed so emitted bytes remain 100% invariant across `--tile-target` values.

## 2. Paired Runtime A/B (`summary/ab_runtime.tsv`)

Measured with `wf_bench --pair` (`n=11` rounds after warmup, 2 consecutive runs per arm, `cpu2` pinned, `cpu10` offline):

| Benchmark | `n` | Base Self (ms) | Head Self (ms) | Self Ratio | Self Delta | Base Other (ms) | Head Other (ms) | Other Ratio | Other Delta |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| **SQLite `speedtest1 --size 15 --memdb`** | 11 | 424.071 | 405.971 | **0.9573** | **-4.27%** | 421.261 | 402.871 | **0.9563** | **-4.37%** |
| **Lua 5.4.8 5-script suite (×400)** | 11 | 460.907 | 443.132 | **0.9614** | **-3.86%** | 461.187 | 443.590 | **0.9618** | **-3.82%** |
| ↳ `tables.lua` (×400) | 11 | 131.625 | 119.212 | 0.9057 | -9.43% | 131.878 | 119.005 | 0.9024 | -9.76% |
| ↳ `closures.lua` (×400) | 11 | 10.445 | 9.799 | 0.9381 | -6.19% | 10.489 | 9.740 | 0.9286 | -7.14% |
| ↳ `calls.lua` (×400) | 11 | 163.665 | 154.722 | 0.9454 | -5.46% | 163.776 | 154.593 | 0.9439 | -5.61% |
| ↳ `strings.lua` (×400) | 11 | 20.637 | 21.082 | 1.0216 | +2.16% | 20.637 | 20.964 | 1.0159 | +1.59% |
| ↳ `arithmetic.lua` (×400) | 11 | 131.960 | 137.549 | 1.0424 | +4.24% | 131.999 | 137.556 | 1.0421 | +4.21% |

*Per-script note:* `tables.lua`, `closures.lua`, and `calls.lua` are C-call-heavy and drop by `-5.5%` to `-9.8%`. `arithmetic.lua` and `strings.lua` spend almost all time inside `luaV_execute` with few C call boundaries, so shrinking Lua's `.text` by `-4.55%` shifts loop alignment without cutting inner-loop instructions; the combined 5-script suite still improves by `-3.86%` wall / `-4.13%` cycles / `-3.66%` retired instructions.

## 3. Runtime PMC Verification (`summary/pmc_runtime.tsv`)

Measured with `perf stat -r 5 -j -e cycles:u,instructions:u,branches:u,branch-misses:u` (`100.00%` running share and `event-runtime > 0` on every event):

| Benchmark | Event | Base | Head | Delta | Delta (%) | Var (Base / Head) | Running |
|---|---|---:|---:|---:|---:|---:|---:|
| `speedtest1` | `cycles:u` | 2,320,513,201 | 2,223,417,694 | -97,095,507 | **-4.18%** | 0.09% / 0.09% | 100.00% |
| `speedtest1` | `instructions:u` | 8,938,604,301 | 8,583,151,735 | -355,452,566 | **-3.98%** | 0.00% / 0.00% | 100.00% |
| `speedtest1` | `branches:u` | 1,905,502,218 | 1,905,505,021 | +2,803 | +0.00% | 0.00% / 0.00% | 100.00% |
| `speedtest1` | `branch-misses:u` | 6,640,822 | 6,595,426 | -45,396 | -0.68% | 0.56% / 0.48% | 100.00% |
| `speedtest1` | IPC | 3.852 | 3.860 | +0.008 | +0.22% | — | — |
| `lua_suite` | `cycles:u` | 2,514,427,415 | 2,410,590,655 | -103,836,760 | **-4.13%** | 0.12% / 0.05% | 100.00% |
| `lua_suite` | `instructions:u` | 13,370,409,865 | 12,881,573,635 | -488,836,230 | **-3.66%** | 0.00% / 0.00% | 100.00% |
| `lua_suite` | `branches:u` | 1,248,379,281 | 1,248,442,892 | +63,611 | +0.01% | 0.00% / 0.01% | 100.00% |
| `lua_suite` | `branch-misses:u` | 4,829,290 | 4,812,684 | -16,606 | -0.34% | 0.47% / 0.29% | 100.00% |
| `lua_suite` | IPC | 5.317 | 5.344 | +0.026 | +0.49% | — | — |

## 4. 3-Placement Paired Cold Compile A/B (`summary/ab_compile_3place.tsv`)

Measured with `wf_bench --pair` across 3 code placements (`WF_PAD_BYTES={0, 1040, 2096}`) on all 7 corpora:

| Corpus | `p0` Self | `p1040` Self | `p2096` Self | **Med3 Self** | Delta | Base Med3 (ms) | Head Med3 (ms) | Med3 Other |
|---|---:|---:|---:|---:|---:|---:|---:|---:|
| `sqlite3` | 1.0037 | 0.9940 | 1.0046 | **1.0037** | +0.37% | 8.341 | 8.368 | 1.0037 (+0.37%) |
| `shell` | 1.0001 | 0.9911 | 1.0034 | **1.0001** | +0.01% | 3.166 | 3.166 | 1.0015 (+0.15%) |
| `lua33` | 1.0031 | 0.9868 | 0.9991 | **0.9991** | -0.09% | 7.819 | 7.812 | 1.0055 (+0.55%) |
| `musl1336` | 1.0102 | 0.9806 | 0.9974 | **0.9974** | -0.26% | 25.284 | 25.219 | 1.0133 (+1.33%) |
| `radbin` | 1.0054 | 0.9938 | 1.0014 | **1.0014** | +0.14% | 8.995 | 9.008 | 1.0023 (+0.23%) |
| `lnk` | 1.0054 | 0.9953 | 1.0015 | **1.0015** | +0.15% | 11.558 | 11.575 | 1.0018 (+0.18%) |
| `raddbg` | 1.0034 | 0.9983 | 1.0015 | **1.0015** | +0.15% | 34.139 | 34.161 | 1.0006 (+0.06%) |
| **Geomean (7)** | — | — | — | **1.0007** | **+0.07%** | — | — | **1.0041 (+0.41%)** |

## 5. Compile Stage Breakdown (`--perf-stages 5`, `summary/perf_stages.tsv`)

All 10 runs recorded `min_running=100.00%`:

| Corpus | Stage | Cyc Base (M) | Cyc Head (M) | Cyc Delta | Ins Base (M) | Ins Head (M) | Ins Delta | BMiss Base (K) | BMiss Head (K) | L1I Base (K) | L1I Head (K) |
|---|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| `sqlite3` | `FUNC_BODY` | 20.332 | 20.619 | +1.41% | 45.867 | 45.943 | +0.17% | 365.07 | 366.13 | 148.68 | 149.51 |
| `sqlite3` | `ENCODE` | 1.560 | 1.568 | +0.51% | 5.342 | 5.286 | -1.05% | 14.16 | 14.62 | 1.33 | 1.27 |
| `sqlite3` | `SUM_STAGES` | 42.445 | 42.689 | +0.57% | 97.683 | 97.703 | +0.02% | 628.87 | 629.56 | 266.71 | 266.58 |
| `shell` | `FUNC_BODY` | 5.875 | 5.916 | +0.70% | 14.763 | 14.779 | +0.11% | 90.63 | 90.88 | 57.84 | 59.26 |
| `shell` | `ENCODE` | 0.507 | 0.505 | -0.39% | 1.614 | 1.603 | -0.68% | 5.57 | 5.66 | 0.40 | 0.43 |
| `shell` | `SUM_STAGES` | 14.578 | 14.678 | +0.69% | 35.250 | 35.256 | +0.02% | 197.46 | 199.75 | 130.54 | 131.94 |
| `radbin` | `FUNC_BODY` | 11.843 | 11.974 | +1.11% | 34.603 | 34.622 | +0.05% | 142.00 | 142.78 | 149.09 | 154.73 |
| `radbin` | `ENCODE` | 0.877 | 0.870 | -0.80% | 3.251 | 3.231 | -0.62% | 6.19 | 6.10 | 0.71 | 0.69 |
| `radbin` | `SUM_STAGES` | 41.299 | 41.365 | +0.16% | 120.395 | 120.395 | +0.00% | 447.70 | 450.54 | 346.30 | 360.15 |
| `lnk` | `FUNC_BODY` | 21.405 | 21.448 | +0.20% | 54.996 | 55.048 | +0.09% | 286.39 | 285.62 | 310.36 | 315.41 |
| `lnk` | `ENCODE` | 1.493 | 1.480 | -0.87% | 5.396 | 5.345 | -0.95% | 11.67 | 11.55 | 1.30 | 1.28 |
| `lnk` | `SUM_STAGES` | 53.671 | 53.710 | +0.07% | 146.582 | 146.583 | +0.00% | 631.96 | 631.87 | 515.13 | 520.63 |
| `raddbg` | `FUNC_BODY` | 57.696 | 57.621 | -0.13% | 171.734 | 171.800 | +0.04% | 597.08 | 597.45 | 673.91 | 685.52 |
| `raddbg` | `ENCODE` | 4.708 | 4.676 | -0.68% | 16.591 | 16.510 | -0.49% | 34.51 | 34.44 | 7.62 | 6.81 |
| `raddbg` | `SUM_STAGES` | 150.861 | 150.891 | +0.02% | 490.738 | 490.723 | -0.00% | 1258.18 | 1256.50 | 1025.83 | 1048.20 |

Symbol sizes (`raw/out/nm/*_p0.txt`): `wf_lower_function` `0x6f2 -> 0x761` (`+111 B`), `wf_flush_mops_cold` `0x2e -> 0x21` (`-13 B`), `wf_encode_flush` unchanged (`0xca2`).

## 6. Gates, Policy & Runtime Parity Receipts

- `raw/out/policy_and_dco.txt` — `single_return`, `style`, `dco audit`
- `raw/out/check_call_graph.log` — `./build.sh check-call-graph --config Release`
- `raw/out/wf_bench_selftest.txt` — `wf_bench --self-test` (7/7 perf JSON reader + 2/2 `--pair` state checks)
- `raw/out/gates/gate_{build,self,tile,ctest,sqlite,lua,musl,rad,san}.log` — 9/9 PASS
- `raw/out/parity/runtime_parity.tsv` — 15/15 byte-equal across `ld.bfd`, `ld.lld`, `buster-ld` + 220/220 `c-testsuite`
- `scripts/run_final_5302.sh`, `scripts/dead_save_census.py`, `scripts/summarize_5302.py` — reproducible harness and parser scripts

---
Agent session: 22905a4c-40f4-4832-adb1-3bfdb28f453d (Google Antigravity conversation ID; no share URL is exposed)
Model: Google Antigravity (exact model identifier not exposed to the session)
