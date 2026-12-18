# Wavefront `#5275` — Local Aggregate Init Fast Paths & Brace-Elision Pre-Check (`wf_init_local_mem_cold`)

9700X verification and paired cold A/B measurement record for [`buster14a/buster#5275`](https://github.com/buster14a/buster/issues/5275) (Part of [`#4961`](https://github.com/buster14a/buster/issues/4961)), incorporating the `c_wavefront_lower.c:11590 -> wf_infer_expr_type_cold` handoff from [`#5275#issuecomment-7836541641`](https://github.com/buster14a/buster/issues/5275#issuecomment-7836541641) and `wavefront-5276-5245-5278-funcbody-census-2026-12-18` (`3b929f529`).

## Provenance & Scope Hygiene

- **Host:** `benchpress` (AMD Ryzen 7 9700X, Linux `6.14.0-37-generic`, CPU 2 pinned, SMT sibling `cpu10` offline, governor `performance`, per-command `exclusive.sh` lock).
- **Toolchain:** `benchpress` pinned Clang `23.1.4` (`-O3 -march=znver5 -fno-strict-aliasing -Wall -Wextra -Werror`).
- **Base commit (measured A/B baseline):** `46bb39a4f08dba3b5a96c359d0ce1ffec1acf281` (`buster14a/buster` `main`).
- **Rebased PR tip (verified conflict-free on `origin/main` `08d8ee9`):** `ac13a1d07e0b009a92cf76aaf75ff2db4ce52ab0` (`wf-5275-local-init-fast-paths`).
- **Hot/warm/normal section byte identity (`raw/section_compare.txt`):**
  - `.text.wf_hot_be` (`10,263 B`), `.text.wf_hot_fe` (`18,778 B`), `.text.wf_hot_enc` (`3,234 B`), `.text.wf_warm_be` (`18,665 B`), `.text.wf_warm_fe` (`223,107 B`), `.text.wf_cold` (`13,264 B`), and `.text` (`86,363 B`) are **100% `BYTE_IDENTICAL`** (`delta = +0 B`).
  - Only `.text.unlikely.` changed (`303,847 -> 311,335 B`, `+7,488 B`).

## Verification Gates

- **All `9/9` `wf_gates` (`buster-ld` default linker):** `build` (`30.59s`), `self` (`7.16s`, incl. new `local_init.c` + 65 tile targets `16..80`), `tile` (`0.19s`), `ctest` (`220/220`, `0.33s`), `sqlite` (`1.30s`), `lua` (`33u x 3 orders x 5 scripts`, `0.48s`), `musl` (`1,336/1,336`, `0.12s`), `rad` (`5/5` unity builds + `raddbg-assets` + `8/8` official tests, `6.30s`), `san` (ASan+UBSan+label check across `--test`, SQLite14, Lua 33u, RAD `raddbg_main`, musl 1,336u, c-testsuite 220u, all value fixtures incl. `local_init.c`, `0.51s`) — **ALL PASS** (`gates/gate_*.log`).
- **External linker parity:** `--linker clang` (`ctest` 220/220, `sqlite`, `lua`, `rad`) **4/4 PASS** (`gates/gate_*_clang.log`); `ld.lld` link+run on `local_init.c` byte-equal vs `clang -O0`; `EvEmpty a[2] = { 0 };` (`#5375`) properly refused (`gates/extra_checks.log`).
- **Policy & call-graph checks:** `single_return` (`0`), `style` (`0`), `changes --self-test` (`730/730`), `costs --self-test` (`178/178`), `./build.sh check-call-graph --config Release` (`0` cycles), `nm -u wf_cc.o` glibc gate PASS, `build/dco audit` PASS.

## 1. 3-Placement Paired Cold A/B (`WF_PAD_BYTES={0,1040,2096}`, `reps=15`)

`wf_bench --cpu 2 --reps 15 --pair` (round 0 warm-up discarded, `repeat=2`, `#5266` after-itself & after-other medians; `summary/ab_paired_summary.tsv`, `raw/pair_*.summary.txt`, `raw/pair_*_p*.raw`).

| Corpus | `p0` base (ms) | `p0` head (ms) | `p0` self | `p1040` self | `p2096` self | **med3 self** | **geomean self** | **med3 other** | **geomean other** |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| **`raddbg`** | 33.949 | 33.572 | **0.9889** | **0.9836** | **0.9897** | **0.9889 (-1.11%)** | **0.9874 (-1.26%)** | **0.9887 (-1.13%)** | **0.9886 (-1.14%)** |
| **`lnk`** | 11.564 | 11.507 | **0.9951** | **0.9871** | **0.9996** | **0.9951 (-0.49%)** | **0.9939 (-0.61%)** | **0.9943 (-0.57%)** | **0.9943 (-0.57%)** |
| **`radbin`** | 8.990 | 8.950 | **0.9955** | **0.9890** | **0.9986** | **0.9955 (-0.45%)** | **0.9944 (-0.56%)** | **0.9950 (-0.50%)** | **0.9946 (-0.54%)** |
| `sqlite3` | 8.347 | 8.350 | 1.0004 | 0.9822 | 1.0022 | 1.0004 (+0.04%) | 0.9949 (-0.51%) | 1.0011 (+0.11%) | 0.9957 (-0.43%) |
| `shell` | 3.162 | 3.166 | 1.0013 | 0.9870 | 1.0054 | 1.0013 (+0.13%) | 0.9979 (-0.21%) | 1.0012 (+0.12%) | 0.9970 (-0.30%) |
| `lua` (33) | 7.793 | 7.823 | 1.0038 | 0.9899 | 1.0075 | 1.0038 (+0.38%) | 1.0004 (+0.04%) | 1.0014 (+0.14%) | 0.9996 (-0.04%) |
| `musl` (1336) | 25.343 | 25.432 | 1.0035 | 0.9913 | 1.0036 | 1.0035 (+0.35%) | 0.9994 (-0.06%) | 1.0060 (+0.60%) | 1.0026 (+0.26%) |

## 2. Cold 4-PMC `perf stat` (`100.00%` Running Share) & `perf record` on `raddbg`

### 4-PMC Cold `perf stat -j -r 10` (`summary/perf_stat_raddbg.tsv`, `raw/perf_stat_raddbg_*.jsonl`)

| Event | Base | Head | Delta | Delta % | Variance (B / H) | Running Share |
|---|---:|---:|---:|---:|---:|---:|
| **`cycles:u`** | 160,140,645 | 157,089,942 | **-3,050,703** | **-1.91%** | 0.21% / 0.14% | **100.00%** |
| **`instructions:u`** | 491,141,492 | 479,738,916 | **-11,402,576** | **-2.32%** | 0.00% / 0.00% | **100.00%** |
| **`branches:u`** | 72,474,317 | 69,186,722 | **-3,287,595** | **-4.54%** | 0.00% / 0.00% | **100.00%** |
| **`branch-misses:u`** | 1,219,728 | 1,214,964 | **-4,764** | **-0.39%** | 0.08% / 0.09% | **100.00%** |

### Symbol Self-Cycle Profile (`perf record -e cycles:u -c 100003`, 20× `raddbg`, `summary/perf_symbols_raddbg.tsv`)

| Symbol | Base Share (Samples) | Head Share (Samples) | Delta Samples | Delta % |
|---|---:|---:|---:|---:|
| **`wf_infer_expr_type_cold`** | 1.66% (541) | **0.41% (132)** | **-409** | **-75.60%** |
| **`wf_init_local_mem_cold`** | 1.28% (417) | **0.82% (264)** | **-153** | **-36.69%** |
| `wf_init_walk_postfix` (new) | 0.00% (0) | 0.23% (75) | +75 | new |
| `wf_init_is_matching_struct_expr_cold` (new) | 0.00% (0) | 0.20% (64) | +64 | new |
| `wf_init_find_elem_end_cold` (new) | 0.00% (0) | 0.16% (53) | +53 | new |
| **Combined target budget** | **2.94% (958)** | **1.82% (588)** | **-370** | **-38.62%** |

## 3. `--perf-stages 5` (`100.00%` Running Share) & Object `.text` Savings

### `--perf-stages 5` (`summary/perf_stages_summary.tsv`, `raw/stages_*.txt`)

| Corpus | `Δ mops` | Total Cycles (B -> H, `Δ%`) | `FUNC_BODY` Cycles (B -> H, `Δ%`) | `FUNC_BODY` Insns (B -> H, `Δ%`) | `FUNC_BODY` Branches (B -> H) | `FUNC_BODY` L1I Misses (B -> H) |
|---|---:|---:|---:|---:|---:|---:|
| **`raddbg`** | **-3,036** | 152.59M -> 150.54M (**-1.34%**) | 57.24M -> 55.28M (**-3.44%**) | 171.73M -> 160.38M (**-6.61%**) | 28.14M -> 24.86M | 704.4K -> 653.8K |
| **`lnk`** | **-1,066** | 54.08M -> 53.83M (**-0.46%**) | 21.43M -> 21.28M (**-0.69%**) | 55.00M -> 54.56M (**-0.79%**) | 8.60M -> 8.51M | 340.8K -> 294.2K |
| **`radbin`** | **-635** | 41.26M -> 41.11M (**-0.37%**) | 11.89M -> 11.81M (**-0.62%**) | 34.60M -> 34.38M (**-0.64%**) | 5.49M -> 5.45M | 165.8K -> 145.8K |
| `sqlite3` | +0 | 42.25M -> 42.14M (-0.26%) | 20.39M -> 20.36M (-0.16%) | 45.87M -> 45.87M (+0.00%) | 6.74M -> 6.74M | 164.4K -> 148.4K |
| `shell` | -6 | 14.55M -> 14.49M (-0.42%) | 5.90M -> 5.88M (-0.31%) | 14.76M -> 14.76M (-0.01%) | 2.18M -> 2.18M | 62.4K -> 56.8K |

### Generated `.text` Size & Object Parity (`raw/obj_text_census.tsv`)

| Corpus | Base `.text` (B) | Head `.text` (B) | Delta (B) | Delta % | Object Parity |
|---|---:|---:|---:|---:|---|
| `raddbg` | 5,505,761 | 5,485,247 | **-20,514** | **-0.3726%** | diff (packed string init + `{0}`) |
| `lnk` | 1,762,571 | 1,755,085 | **-7,486** | **-0.4247%** | diff (packed string init + `{0}`) |
| `radbin` | 1,096,968 | 1,092,487 | **-4,481** | **-0.4085%** | diff (packed string init + `{0}`) |
| `musl1336` | 1,201,388 | 1,200,154 | **-1,234** | **-0.1027%** | `1,288/1,336` byte-equal |
| `shell` | 503,828 | 503,788 | **-40** | **-0.0079%** | diff |
| `sqlite3` | 1,567,056 | 1,567,056 | +0 | +0.0000% | **byte-equal** |
| `lua33` | 418,055 | 418,055 | +0 | +0.0000% | **`33/33` byte-equal** |
| **Total** | **12,055,627** | **12,021,872** | **-33,755** | **-0.2800%** | |

## 4. Generated-Program Runtime Parity (`<= 2%` Gate, `summary/runtime_parity.tsv`)

- **`radbin --rdi --thread_count:1`** (`.rdi` output byte-equal; `radbin` `.text` shrank `-4,481 B` / `-0.41%`): `after itself 0.9598 (-4.02%)`, `after other 0.9986 (-0.14%)` — **PASS**.
- **`sqlite3 speedtest1 --size 5 --memdb`** (`sqlite3.o` byte-equal): `after itself 1.0044 (+0.44%)`, `after other 1.0037 (+0.37%)` — **PASS**.

## Directory Layout

- `README.md` — this summary report.
- `summary/` — machine-parsed TSV tables (`ab_paired_summary.tsv`, `perf_stages_summary.tsv`, `perf_stat_raddbg.tsv`, `perf_symbols_raddbg.tsv`, `runtime_parity.tsv`).
- `raw/` — host/toolchain `provenance.txt`, `binaries.sha256`, `section_compare.txt`, `nm_base_p0.txt`, `nm_head_p0.txt`, `obj_text_census.tsv`, 21 `wf_bench --pair` raw sample dumps + summaries, `--perf-stages 5` logs, 4-PMC `perf stat -j` JSONL files, `perf record` / `perf report` outputs, and runtime parity raw/summary logs.
- `gates/` — all 9/9 `wf_gates` logs (`buster-ld`), 4/4 `--linker clang` logs, and `extra_checks.log` (`EvEmpty` refusal + `ld.lld` parity).
- `locks/` — per-command `exclusive.sh` host snapshots (`cpu10/online`, `scaling_governor`, `/proc/loadavg`, top processes) and stderr logs.
- `scripts/` — exact runner scripts (`run_final_5275.sh`, `run_part2_5275.sh`).
- `SHA256SUMS` — SHA-256 manifest of every file in this record.
