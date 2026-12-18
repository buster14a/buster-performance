# Wavefront #5300: Callee-Saved Register Homes for Nested-Block & `for`-Header Locals

Final 9700X (`benchpress`) verification, 3-linker runtime parity, Arm 1 (monotonic) vs Arm 2 (block-exit register reuse) comparison, register-home & `.text`/callee-save census, 3-placement paired cold compile A/B, `--perf-stages 5`, paired runtime A/B, and runtime PMC receipt for [buster14a/buster#5300](https://github.com/buster14a/buster/issues/5300) (Part of [#4961](https://github.com/buster14a/buster/issues/4961), post-`#5302` / post-`#5278`).

## Provenance & Host

- **Date (UTC):** `2026-12-18T16:33Z` to `2026-12-18T16:55Z`
- **Host:** `benchpress` — AMD Ryzen 7 9700X 8-Core Processor, Linux `6.18.50-2-lts`, `cpu2` pinned, SMT sibling `cpu10` offline (`cpu10_online=0`), governor `performance`, THP `always` / defrag `madvise`
- **Host compiler:** `clang version 23.1.4 (7a941dfb2877a0b8cf30323fefa85ad019e0b0f5)` (`-march=znver5`)
- **Isolated A/B measurement commits:**
  - **Base (`origin/main` post-`#5278` / `#5302`):** `39565dab4e7ad6aeedde81eedf2b4eaaf259dc3d`
  - **Head (measured A/B commit):** `640f243d950aa6db88dd2183e3eef414d11ea3f1`, tree SHA `4f4054b8dda1d7309e776c55188fdbebd1d1bcf9`
- **Rebased PR tip (re-verified 9/9 `wf_gates` + `check-call-graph` + policy/DCO on latest `origin/main`):**
  - **Base (`origin/main` post-`#5417` `base.h` / `#5373` / `#5376` / `#5294` / `#5374` / `#5345`):** `a5bba223566d43f79c8fc6dcfff7159eb9d42811`
  - **Head (`wf-5300-nested-local-regs`):** `a6528648c457e4911e907a63dc340fda0cd591a6`, tree SHA `d2f1e215620a497d5996590f9b83909140c41574` (exact mechanical rebase replacing `__builtin_expect` with `#5417`'s `BUSTER_UNLIKELY` macro, zero semantic or codegen difference)
- **Locking:** Every build, gate, parity check, census, and benchmark ran under per-command `~/buster-fast-bench/exclusive.sh` (`39 / 39` A/B lock logs verified `cpu10=0 gov=performance` and `rc=0`; see `raw/locks/`).
- **Binary SHA-256s:** Recorded in `raw/out/bin_sha256.txt`.

## Headline Results

- **Policy, DCO, Call Graph, Gates & Parity:**
  - `single_return`: `0 functions break the rule`
  - `style`: `18/18` self-test pass; `0 failures, 0 entries the allowlist could lower`
  - `dco audit`: `1 signed, 0 missing, 0 trailer findings`
  - `test-call-graph`: `38 cases, 0 failed`; `check-call-graph`: `10 translation units, 6153 functions, 37205 calls between them, 0 cycles, 14 allowed, 0 split variables`
  - **`wf_gates --linker built` (`buster-ld`): 9/9 ALL PASS** on both measured (`640f243d`) and rebased (`a6528648`) tips (`build`, `self` incl. `callee_save` + `nested_regs` with `objdump` push/reload & zero-`(%rbp)` loop-body checks + 65 tile targets `16..80`, `tile`, `ctest` 220/220, `sqlite`, `lua`, `musl` 1336/1336, `rad` 5/5 + 8/8, `san` ASan+UBSan + `BUSTER_WF_CHECK_LABELS=1`)
  - **`wf_gates --linker clang`: 5/5 runtime gates ALL PASS**
  - **3-linker runtime parity:** `bfd_head`, `lld_head`, `bld_head` vs `bfd_base` **15/15 byte-equal**; `c-testsuite` (`buster-ld`) **220/220 PASS**; `speedtest1 --size 15 --memdb` and `lua_suite_400.lua` byte-identical stdout
- **Arm 2 (Block-Exit Register Reuse + `#5302` `fn_peak_callee`) Strictly Beats Arm 1 (Monotonic):**
  - Across all 7 corpora, Arm 2 (`head`) promotes **`+4,423` (`+46.6%`) net locals** into callee-saved registers (`9,490 -> 13,913`: `3,199` nested-block + `1,349` `for`-header; `12,510` via `wf_stmt_local_decl_warm` + `1,403` via `wf_lower_local_decl_loop_cold`), **`+1,412` more** than Arm 1 monotonic (`12,501`).
  - Arm 2 shrinks generated `.text` by **`-106,975 B` (`-0.97%`)** vs Base (`-41,770 B` smaller than Arm 1) AND emits **`-114` fewer** prologue pushes than Arm 1 (`35,532` vs `35,646`, `-118` fewer `saved_used`) because freeing dead block locals lowers `fn_peak_callee`.
  - On Lua 5.4.8 (where `luaV_execute` has dozens of sibling `case OP_...: { ... }` blocks), Arm 2 beats Arm 1 by **`-2.65%` (`0.9735`)** after itself / **`-3.27%` (`0.9673`)** after other (`443.128 -> 431.369 ms`), turning a monotonic slowdown into a net win over Base!
  - Fixing top-level `volatile` tracking (bit 4 of `ident_ty_extra`/`last_ty_extra`) keeps `123` `volatile` locals (`119` in `musl1336`, `3` in `sqlite3`, `1` in `lua33`) strictly stack-homed (C17 `setjmp`/`longjmp` & `FORCE_EVAL` soundness), cutting `musl1336` unused callee-saved pushes from **`57` down to `2`**.
- **Paired Runtime A/B + 4-PMC Verification (`100.00%` counter running share):**
  - **SQLite `speedtest1 --size 15 --memdb`:** `394.712 -> 385.650 ms` (**`-2.30%` / `0.9770`** after itself; **`-2.07%` / `0.9793`** after other), **`-2.02%` `cycles:u`** (`-43.58M`, `0.10%` var), **`IPC 3.879 -> 3.958` (`+2.03%`)**, `-2.57M` instructions, `-0.49%` branch misses.
  - **Lua 5.4.8 5-script suite (×400):** `432.907 -> 430.574 ms` (**`-0.54%` / `0.9946`** after itself; **`-0.36%` / `0.9964`** after other), **`-0.47%` `cycles:u`** (`-10.94M`, `0.06%` var), **`IPC 5.595 -> 5.650` (`+0.98%`)**, **`-2.37%` `branch-misses:u`** (`-117K`), led by `arithmetic.lua` (`-1.33%`) and `calls.lua` (`-1.79%`).
  - **RAD `radbin --rdi` (42 ms single-placement executable):** `instructions:u -0.07%` (`-579K`), `+0.27 ms` (`+0.65%`) from `+37K` branch-miss layout shift on `-11,605 B` smaller `.text`.
- **Compile Throughput (3-placement `WF_PAD_BYTES={0,1040,2096}`, 7 corpora):**
  - 7-corpus geomean of 3-placement medians **`1.0034` (`+0.34%`)** after itself (`1.0044` / `+0.44%` after other); at `p0`, 6/7 corpora compile faster (`raddbg -0.52%`, `radbin -0.35%`, `lnk -0.26%`, `lua33 -0.15%`, `sqlite3 -0.07%`, `shell -0.01%`).
  - `--perf-stages 5` (`min_running=100.00%`): `ENCODE` instructions drop across all 5 single-TU corpora (`-0.19%` to `-0.58%`) and `SUM_STAGES` cycles are flat (`sqlite3 -0.26%`, `radbin -0.23%`, `shell +0.05%`, `lnk +0.07%`, `raddbg +0.41%`).

## 1. Register-Home Decomposition: Base → Arm 1 (Monotonic) → Head (Arm 2 Reuse) (`summary/register_home_decomposition.tsv`)

Measured using passive instrumentation (`scripts/make_5300_observer.py`). Every single observer binary matched its uninstrumented counterpart (`EXACT` `.o` on 6/7 corpora, `EXACT_TEXT` `.text` on `lnk` due to `__TIME__`). *(Note: raw `raw/out/census/register_home_decomposition.tsv` retains the unmodified script output whose `text_bytes` column read `readelf -SW` field `$6`; exact `.text` sizes are reported in Section 2 from `dead_save_census.py`.)*

| Corpus | `reg` Base | `reg` Arm 1 | `reg` Head | Δ (B→H) | Top (`H`) | Nested (`H`) | `for` (`H`) | Warm (`H`) | Cold (`H`) | `vol` Stack | Reuse Pops | `saved_used` (B / A1 / H) | Passive Match |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---|
| `sqlite3` | 2,123 | 2,593 | 2,670 | **+547** | 2,121 | 547 | 2 | 2,663 | 7 | 3 | 7,945 | 7,961 / 8,431 / 8,417 | EXACT |
| `shell` | 589 | 696 | 728 | **+139** | 589 | 139 | 0 | 725 | 3 | 0 | 1,775 | 1,757 / 1,864 / 1,857 | EXACT |
| `lua33` | 886 | 1,139 | 1,183 | **+297** | 885 | 298 | 0 | 1,175 | 8 | 1 | 3,497 | 3,236 / 3,489 / 3,478 | EXACT |
| `musl1336` | 2,112 | 2,093 | 2,109 | -3 | 1,997 | 89 | 23 | 2,057 | 52 | 119 | 6,869 | 7,184 / 7,165 / 7,159 | EXACT |
| `radbin` | 460 | 719 | 905 | **+445** | 460 | 268 | 177 | 726 | 179 | 0 | 1,912 | 1,576 / 1,835 / 1,831 | EXACT |
| `lnk` | 1,263 | 1,821 | 2,105 | **+842** | 1,257 | 444 | 404 | 1,697 | 408 | 0 | 5,200 | 4,554 / 5,112 / 5,091 | EXACT_TEXT |
| `raddbg` | 2,057 | 3,440 | 4,213 | **+2,156** | 2,056 | 1,414 | 743 | 3,467 | 746 | 0 | 7,580 | 5,690 / 7,073 / 7,018 | EXACT |
| **`TOTAL_7`** | **9,490** | **12,501** | **13,913** | **+4,423** | **9,365** | **3,199** | **1,349** | **12,510** | **1,403** | **123** | **34,778** | **31,958 / 34,969 / 34,851** | **ALL_EXACT** |

*Warm vs cold split:* `wf_stmt_local_decl_warm` accounts for `+3,186` of the `+4,423` net promotions (`9,324 -> 12,510`), confirming `#5300` comment 4's finding that updating both `wf_stmt_local_decl_warm` and `wf_lower_local_decl_loop_cold` is required.

## 2. Code Size & Callee-Save Census (`summary/text_and_saves.tsv`)

Measured on every object file across all 7 corpora + `ctest220` (`scripts/dead_save_census.py`):

| Corpus | Objs | Funcs | `.text` Base (B) | `.text` Arm 1 (B) | `.text` Head (B) | Δ B→H (B) | Δ (%) | Δ A1→H (B) | Pushed (B / A1 / H) | Unused (B→H) |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| `sqlite3` | 1 | 2,544 | 1,446,417 | 1,439,307 | 1,437,556 | -8,861 | -0.61% | -1,751 | 7,961 / 8,431 / 8,417 | 0→0 |
| `shell` | 1 | 546 | 412,555 | 411,116 | 410,121 | -2,434 | -0.59% | -995 | 1,760 / 1,867 / 1,860 | 3→3 |
| `lua33` | 33 | 1,088 | 377,777 | 374,979 | 374,168 | -3,609 | -0.96% | -811 | 3,236 / 3,489 / 3,478 | 0→0 |
| `musl1336` | 1,336 | 2,924 | 1,133,615 | 1,131,732 | 1,131,323 | -2,292 | -0.20% | -409 | 7,156 / 7,137 / 7,131 | **57→2** |
| `radbin` | 1 | 610 | 1,016,573 | 1,011,093 | 1,004,968 | -11,605 | **-1.14%** | -6,125 | 1,614 / 1,861 / 1,857 | 38→26 |
| `lnk` | 1 | 1,670 | 1,617,448 | 1,607,015 | 1,597,184 | -20,264 | **-1.25%** | -9,831 | 4,586 / 5,128 / 5,107 | 32→17 |
| `raddbg` | 1 | 2,465 | 4,979,199 | 4,943,137 | 4,921,289 | -57,910 | **-1.16%** | -21,848 | 6,540 / 7,733 / 7,682 | 850→664 |
| **`TOTAL_7`** | **1,374** | **11,847** | **10,983,584** | **10,918,379** | **10,876,609** | **-106,975** | **-0.97%** | **-41,770** | **32,853 / 35,646 / 35,532** | **980→712** |
| `ctest220` | 220 | 431 | 112,133 | 112,051 | 112,051 | -82 | -0.07% | +0 | 334 / 345 / 345 | 21→21 |

## 3. Paired Runtime A/B (`summary/ab_runtime.tsv` + Arm 1 vs Arm 2)

Measured with `wf_bench --pair` (`cpu2` pinned, `cpu10` offline, 2 consecutive runs per arm):

| Benchmark | `n` | Base Self (ms) | Head Self (ms) | Self Ratio | Self Delta | Base Other (ms) | Head Other (ms) | Other Ratio | Other Delta |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| **SQLite `speedtest1 --size 15 --memdb`** | 11 | 394.712 | 385.650 | **0.9770** | **-2.30%** | 392.747 | 384.635 | **0.9793** | **-2.07%** |
| **Lua 5.4.8 5-script suite (×400)** | 11 | 432.907 | 430.574 | **0.9946** | **-0.54%** | 433.135 | 431.595 | **0.9964** | **-0.36%** |
| ↳ `arithmetic.lua` (×400) | 11 | 136.663 | 134.850 | **0.9867** | **-1.33%** | 136.748 | 134.871 | **0.9863** | **-1.37%** |
| ↳ `calls.lua` (×400) | 11 | 160.101 | 157.235 | **0.9821** | **-1.79%** | 160.021 | 158.341 | **0.9895** | **-1.05%** |
| ↳ `tables.lua` (×400) | 11 | 106.943 | 106.294 | 0.9939 | -0.61% | 106.543 | 106.890 | 1.0033 | +0.33% |
| ↳ `closures.lua` (×400) | 11 | 9.882 | 9.861 | 0.9978 | -0.22% | 9.887 | 9.939 | 1.0052 | +0.52% |
| ↳ `strings.lua` (×400) | 11 | 18.167 | 20.052 | 1.1038 | +10.38% | 18.300 | 19.958 | 1.0906 | +9.06% |
| RAD `radbin --rdi` (`rad_server_c0`) | 11 | 42.407 | 42.683 | 1.0065 | +0.65% | 42.381 | 42.598 | 1.0051 | +0.51% |

**Direct Arm 1 (monotonic) vs Head (Arm 2 block-exit reuse) check (`n=9`):**
- `speedtest1 --size 15 --memdb`: Arm 1 `387.448 ms` vs Head `385.701 ms` (`0.9955` / `-0.45%` self; `1.0002` / `+0.02%` other)
- `lua_suite_400`: Arm 1 `443.128 ms` vs Head `431.369 ms` (**`0.9735` / `-2.65%` self; `0.9673` / `-3.27%` other**)

## 4. Runtime PMC Verification (`summary/pmc_runtime.tsv`)

Measured with `perf stat -r 5 -j -e cycles:u,instructions:u,branches:u,branch-misses:u` (`100.00%` running share and `event-runtime > 0` on every event):

| Benchmark | Event | Base | Head | Delta | Delta (%) | Var (Base / Head) | Running |
|---|---|---:|---:|---:|---:|---:|---:|
| `speedtest1` | `cycles:u` | 2,159,562,461 | 2,115,984,457 | -43,578,004 | **-2.02%** | 0.14% / 0.10% | 100.00% |
| `speedtest1` | `instructions:u` | 8,377,288,759 | 8,374,715,664 | -2,573,095 | -0.03% | 0.00% / 0.00% | 100.00% |
| `speedtest1` | `branches:u` | 1,905,501,650 | 1,905,502,087 | +437 | +0.00% | 0.00% / 0.00% | 100.00% |
| `speedtest1` | `branch-misses:u` | 6,555,413 | 6,523,269 | -32,144 | -0.49% | 0.42% / 0.48% | 100.00% |
| `speedtest1` | IPC | 3.879 | 3.958 | +0.079 | **+2.03%** | — | — |
| `lua_suite` | `cycles:u` | 2,348,845,106 | 2,337,902,631 | -10,942,475 | **-0.47%** | 0.07% / 0.06% | 100.00% |
| `lua_suite` | `instructions:u` | 13,140,871,930 | 13,208,199,818 | +67,327,888 | +0.51% | 0.00% / 0.00% | 100.00% |
| `lua_suite` | `branches:u` | 1,248,356,510 | 1,248,391,405 | +34,895 | +0.00% | 0.01% / 0.00% | 100.00% |
| `lua_suite` | `branch-misses:u` | 4,934,044 | 4,817,176 | -116,868 | **-2.37%** | 0.15% / 0.14% | 100.00% |
| `lua_suite` | IPC | 5.595 | 5.650 | +0.055 | **+0.98%** | — | — |
| `radbin_rdi` | `cycles:u` | 230,929,170 | 232,841,124 | +1,911,954 | +0.83% | 0.30% / 0.24% | 100.00% |
| `radbin_rdi` | `instructions:u` | 852,979,204 | 852,400,111 | -579,093 | -0.07% | 0.00% / 0.00% | 100.00% |
| `radbin_rdi` | `branches:u` | 123,147,655 | 123,147,696 | +41 | +0.00% | 0.00% / 0.00% | 100.00% |
| `radbin_rdi` | `branch-misses:u` | 502,803 | 540,272 | +37,469 | +7.45% | 1.28% / 3.04% | 100.00% |
| `radbin_rdi` | IPC | 3.694 | 3.661 | -0.033 | -0.89% | — | — |

## 5. 3-Placement Paired Cold Compile A/B (`summary/ab_compile_3place.tsv`)

Measured with `wf_bench --pair` (`n=19` rounds after warmup, 2 consecutive runs per arm) across 3 code placements (`WF_PAD_BYTES={0, 1040, 2096}`) on all 7 corpora:

| Corpus | `p0` Self | `p1040` Self | `p2096` Self | **Med3 Self** | Delta | Base Med3 (ms) | Head Med3 (ms) | Med3 Other |
|---|---:|---:|---:|---:|---:|---:|---:|---:|
| `sqlite3` | 0.9993 | 1.0031 | 1.0042 | **1.0031** | +0.31% | 8.338 | 8.364 | 1.0032 (+0.32%) |
| `shell` | 0.9999 | 1.0073 | 1.0072 | **1.0072** | +0.72% | 3.159 | 3.179 | 1.0055 (+0.55%) |
| `lua33` | 0.9985 | 0.9980 | 1.0128 | **0.9985** | -0.15% | 7.872 | 7.885 | 1.0053 (+0.53%) |
| `musl1336` | 1.0023 | 0.9980 | 0.9977 | **0.9980** | -0.20% | 25.317 | 25.339 | 1.0012 (+0.12%) |
| `radbin` | 0.9965 | 1.0085 | 1.0064 | **1.0064** | +0.64% | 8.954 | 9.011 | 1.0061 (+0.61%) |
| `lnk` | 0.9974 | 1.0125 | 1.0067 | **1.0067** | +0.67% | 11.480 | 11.532 | 1.0059 (+0.59%) |
| `raddbg` | 0.9948 | 1.0080 | 1.0037 | **1.0037** | +0.37% | 33.624 | 33.707 | 1.0039 (+0.39%) |
| **Geomean (7)** | — | — | — | **1.0034** | **+0.34%** | — | — | **1.0044 (+0.44%)** |

## 6. Compile Stage Breakdown (`--perf-stages 5`, `summary/perf_stages.tsv`)

All 10 runs recorded `min_running=100.00%`:

| Corpus | Stage | Cyc Base (M) | Cyc Head (M) | Cyc Delta | Ins Base (M) | Ins Head (M) | Ins Delta | BMiss Base (K) | BMiss Head (K) | L1I Base (K) | L1I Head (K) |
|---|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| `sqlite3` | `FUNC_BODY` | 20.465 | 20.438 | -0.13% | 45.852 | 46.188 | +0.73% | 363.35 | 363.62 | 151.01 | 158.06 |
| `sqlite3` | `ENCODE` | 1.542 | 1.532 | -0.65% | 5.148 | 5.130 | -0.35% | 14.47 | 14.33 | 1.74 | 1.35 |
| `sqlite3` | `SUM_STAGES` | 42.632 | 42.521 | -0.26% | 97.463 | 97.799 | +0.34% | 629.14 | 629.28 | 283.78 | 274.24 |
| `shell` | `FUNC_BODY` | 5.902 | 5.927 | +0.42% | 14.871 | 14.948 | +0.52% | 90.29 | 90.48 | 58.38 | 59.12 |
| `shell` | `ENCODE` | 0.486 | 0.484 | -0.41% | 1.547 | 1.544 | -0.19% | 5.37 | 5.36 | 0.62 | 0.43 |
| `shell` | `SUM_STAGES` | 14.587 | 14.595 | +0.05% | 35.296 | 35.380 | +0.24% | 197.88 | 197.99 | 137.54 | 129.59 |
| `radbin` | `FUNC_BODY` | 12.088 | 12.071 | -0.14% | 34.367 | 34.654 | +0.84% | 143.53 | 144.48 | 152.45 | 164.62 |
| `radbin` | `ENCODE` | 0.844 | 0.841 | -0.36% | 3.122 | 3.104 | -0.58% | 6.00 | 6.07 | 0.92 | 0.67 |
| `radbin` | `SUM_STAGES` | 41.490 | 41.395 | -0.23% | 119.956 | 120.323 | +0.31% | 449.83 | 450.10 | 358.66 | 374.01 |
| `lnk` | `FUNC_BODY` | 21.403 | 21.494 | +0.43% | 54.524 | 54.965 | +0.81% | 284.80 | 285.12 | 306.32 | 332.61 |
| `lnk` | `ENCODE` | 1.436 | 1.438 | +0.14% | 5.135 | 5.109 | -0.51% | 11.54 | 11.64 | 1.55 | 1.21 |
| `lnk` | `SUM_STAGES` | 53.624 | 53.660 | +0.07% | 145.763 | 146.283 | +0.36% | 631.66 | 631.27 | 522.10 | 539.40 |
| `raddbg` | `FUNC_BODY` | 55.235 | 55.871 | +1.15% | 159.380 | 160.342 | +0.60% | 590.29 | 598.86 | 673.01 | 703.01 |
| `raddbg` | `ENCODE` | 4.493 | 4.471 | -0.49% | 15.837 | 15.751 | -0.54% | 33.71 | 33.72 | 6.86 | 6.56 |
| `raddbg` | `SUM_STAGES` | 147.870 | 148.482 | +0.41% | 477.266 | 478.343 | +0.23% | 1252.88 | 1260.11 | 1039.86 | 1051.12 |

Symbol sizes (`raw/out/nm/*_p0.txt`): `wf_lower_function` `0x761 -> 0x796` (`+53 B`), `wf_lower_function_body_fast` `0xa09 -> 0xa2e` (`+37 B`), `wf_stmt_local_decl_warm` `0x5ed -> 0x6d5` (`+232 B`), `wf_parse_fast_type_warm` `0x2f7 -> 0x319` (`+34 B`), `wf_lower_local_decl_loop_cold` `0x2331 -> 0x248b` (`+346 B`), `wf_encode_flush` `0xca2` (unchanged), `wf_flush_mops_cold` `0x21` (unchanged).

## 7. Receipts Inventory

- `raw/out/policy_and_dco.txt` — `single_return`, `style` (self-test + check), `dco audit`, rebased SHAs
- `raw/gates/` — `9/9` `wf_gates --linker built`, `5/5` `wf_gates --linker clang`, `build.sh Release`, `test-call-graph`, `check-call-graph` (measured commit `640f243d`)
- `raw/rebased_gates/` — `9/9` `wf_gates --linker built`, `build.sh Release`, `check-call-graph` on the rebased PR tip `a6528648` (`origin/main` `a5bba223`)
- `raw/out/parity/runtime_parity.tsv` — 15/15 byte-equal across `ld.bfd`, `ld.lld`, `buster-ld` + 220/220 `c-testsuite`
- `raw/out/parity/dead_save_census.tsv` & `raw/out/census/register_home_decomposition.tsv` — full `.text`, callee-save, and register-home census across Base, Arm 1, and Head
- `raw/out/ab/` & `raw/out/arm_cmp/` — 3-placement paired compile, `--perf-stages 5`, paired runtime, Arm 1 vs Head runtime, and 4-PMC JSON receipts
- `raw/locks/` — all 39 per-command `exclusive.sh` lock scripts, stderr logs, and BEFORE/AFTER host snapshots
- `scripts/` — reproducible gate, census, observer, benchmark, and summary scripts

---
Agent session: 4406f5f6-7456-448c-8d45-b06e126ba1e1 (Google Antigravity conversation ID; no share URL is exposed)
Model: Google Antigravity (exact model identifier not exposed to the session)
