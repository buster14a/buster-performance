# Wavefront #5274: Warm Direct-Call Lowering & Shared SysV Struct ABI Classifier (9700X)

Measurement and verification record for [buster14a/buster#5274](https://github.com/buster14a/buster/issues/5274) (Part of [#4961](https://github.com/buster14a/buster/issues/4961)), implementing Sub-Census 4D ([buster14a/buster#5274#issuecomment-7819503010](https://github.com/buster14a/buster/issues/5274#issuecomment-7819503010), `buster-performance@c8e63891a`).

## Provenance

- **Host:** `benchpress` (AMD Ryzen 7 9700X, 8 cores, SMT sibling `cpu10` offline, `cpu2` `performance` governor, Linux `6.18.50-2-lts`)
- **Compiler:** Clang `23.1.4` (`-O3 -march=znver5 -fno-strict-aliasing -Wall -Wextra -Werror`)
- **Measured base commit:** `a5bba223566d43f79c8fc6dcfff7159eb9d42811`
- **Measured head patch SHA-256:** `9ed907be039c8a249dcd6146b662a0b04b1f23648d1b69e8c4b6c03f21c89fc5`
- **`.text.wf_hot_be` SHA-256 (base == head, 100% byte-identical):** `de299e9c025485b984fae6be9118212cb10b8c64185af6dc2b285a3e12cd1eb3`
- **Host lock:** every build, gate, parity check, and benchmark ran under per-command `~/buster-fast-bench/exclusive.sh` (`locks/*.host.txt`, `locks/*.exclusive.stderr`).

## Correctness, Gates, and Parity

- **Policy checks:** `single_return check` (`0` violations), `style self-test` (`18/18`), `style check tools/ci/style-allowed.txt` (`0` failures, `0` lowerable), `check-call-graph --config Release` (`0` cycles across 10 TUs / 6,153 functions).
- **`wf_gates` (`--linker built` / `buster-ld`):** **9/9 PASS** (`build`, `self` including 30 value fixtures with new two-way Wavefront↔`clang` `call_abi.c` + 1,495 tile builds across targets `16..80`, `tile`, `ctest` 220/220, `sqlite` 14/14, `lua` 33u × 3 link orders, `musl` 1,336u + run set, `rad` 5/5 unity + 8/8 official tests byte-equal, `san` ASan+UBSan+`BUSTER_WF_CHECK_LABELS=1`).
- **`wf_gates` (`--linker clang`):** **5/5 PASS** (`ctest`, `sqlite`, `lua`, `musl`, `rad`).
- **7-corpus + `c-testsuite` runtime parity (`raw/parity/runtime_parity.tsv`):**
  - `ld.bfd` head vs `ld.bfd` base: **15/15 BYTE_EQUAL** (`sqlite3_shell` 3 SQL suites, `lua33` 6 suites, `musl_run`, `radbin --rdi` / `--breakpad`, `lnk` `windows.exe` + `windows.rdi`, `raddbg --bin --rdi`)
  - `ld.lld` head vs `ld.bfd` base: **15/15 BYTE_EQUAL**
  - `buster-ld` head vs `ld.bfd` base: **15/15 BYTE_EQUAL**
  - `c-testsuite` (`buster-ld`): **220/220 PASS** (base and head)

## Cold-Call Escape Reduction (`raw/obs/cold_call_escape_counts.tsv`)

Measured with disposable passive counters (every passive `.o` / `.text` verified `EXACT` / `EXACT_TEXT` against uninstrumented `buster-wf-cc`):

| Corpus | `wf_emit_call_full_cold` (base) | `wf_emit_call_full_cold` (head) | Delta | Reduction | `wf_eval_call_reg_warm` hits |
|---|---:|---:|---:|---:|---:|
| `raddbg` | 12,964 | 4,304 | -8,660 | **-66.80%** | 11,884 |
| `lnk` | 4,346 | 2,181 | -2,165 | **-49.82%** | 2,947 |
| `radbin` | 2,191 | 1,262 | -929 | **-42.40%** | 1,421 |
| `musl1336` | 1,367 | 637 | -730 | **-53.40%** | 994 |
| `lua33` | 248 | 108 | -140 | **-56.45%** | 151 |
| `sqlite3` | 696 | 617 | -79 | **-11.35%** | 88 |
| `shell` | 721 | 690 | -31 | **-4.30%** | 39 |

On `raddbg`, `-66.80%` (`8,660 / 12,964`) matches Sub-Census 4D's predicted `66.5%` (`8,662 / 13,019`) ceiling.

## 3-Placement Paired Cold Compile A/B (`summary/pair_compile_3pad.tsv`)

`wf_bench --cpu 2 --reps 19 --repeat 2 --pair` across `WF_PAD_BYTES={0, 1040, 2096}` (fresh-process `buster-wf-cc`, all 7 corpora faster):

| Corpus | pad=0 (base / head ms) | pad=1040 (base / head ms) | pad=2096 (base / head ms) | Mean base (ms) | Mean head (ms) | Delta (after-itself) | Delta (after-other) |
|---|---:|---:|---:|---:|---:|---:|---:|
| `raddbg` | 33.82 / 33.46 | 33.60 / 33.51 | 33.52 / 33.47 | 33.648 | 33.480 | **-0.50%** | **-0.37%** |
| `lnk` | 11.57 / 11.46 | 11.46 / 11.50 | 11.45 / 11.46 | 11.494 | 11.475 | **-0.17%** | **-0.17%** |
| `radbin` | 9.03 / 8.96 | 8.96 / 8.97 | 8.92 / 8.93 | 8.971 | 8.956 | **-0.17%** | **-0.03%** |
| `sqlite3` | 8.40 / 8.30 | 8.33 / 8.34 | 8.31 / 8.32 | 8.348 | 8.320 | **-0.34%** | **-0.42%** |
| `shell` | 3.21 / 3.16 | 3.16 / 3.17 | 3.16 / 3.16 | 3.177 | 3.162 | **-0.48%** | **-0.33%** |
| `lua33` | 7.93 / 7.81 | 7.82 / 7.85 | 7.82 / 7.82 | 7.858 | 7.829 | **-0.37%** | **-0.03%** |
| `musl1336` | 25.45 / 25.27 | 25.28 / 25.27 | 25.34 / 25.29 | 25.357 | 25.279 | **-0.31%** | +0.16% |

## Non-Multiplexed `--perf-stages 5` (`summary/perf_stages_func_body.tsv`)

All stages `min_running = 100.00%`:

| Corpus | Ref cycles base -> head | Ref delta | `FUNC_BODY` cycles base -> head | `FUNC_BODY` delta | `FUNC_BODY` insns base -> head | `FUNC_BODY` bmiss delta |
|---|---:|---:|---:|---:|---:|---:|
| `raddbg` | 150.54M -> 150.17M | -0.25% | 55.18M -> 54.59M | **-1.07%** | 159.70M -> 158.58M | -7.9K |
| `lnk` | 54.02M -> 53.85M | -0.32% | 21.40M -> 21.27M | **-0.63%** | 54.62M -> 54.43M | -1.9K |
| `radbin` | 41.31M -> 41.14M | -0.40% | 11.95M -> 11.92M | **-0.28%** | 34.49M -> 34.43M | -0.3K |
| `sqlite3` | 42.74M -> 42.31M | -1.01% | 20.52M -> 20.38M | **-0.68%** | 45.91M -> 45.87M | -0.2K |
| `shell` | 14.44M -> 14.46M | +0.12% | 5.90M -> 5.93M | +0.51% | 14.93M -> 14.90M | +1.2K |

## Cold `perf stat -r 5` & `perf record` Symbol Profile (`summary/perf_stat_rad.tsv`)

| Corpus | `cycles:u` base -> head | Delta | `instructions:u` base -> head | Delta | `branch-misses:u` base -> head | Delta |
|---|---:|---:|---:|---:|---:|---:|
| `raddbg` | 159.51M -> 157.74M | **-1.11%** | 478.94M -> 477.93M | -0.21% | 1218.2K -> 1205.0K | **-1.08%** |
| `lnk` | 55.04M -> 54.48M | **-1.03%** | 146.74M -> 146.57M | -0.12% | 611.7K -> 609.6K | -0.33% |
| `radbin` | 41.48M -> 41.07M | **-0.99%** | 118.51M -> 118.47M | -0.03% | 420.7K -> 419.7K | -0.22% |

`raddbg` call-escape symbol share (`perf record -e cycles:u`, 10 compiles, `raw/ab/perf_sym/raddbg_{base,head}.txt`):
- **Base:** `wf_emit_call_full_cold` `1.67%` + `wf_expr_call_slow_cold` `0.76%` + `wf_call_scan_args_slow_cold` `0.31%` = **`2.74%`** (`wf_eval_direct_call_hot` `0.96%`).
- **Head:** `wf_eval_call_reg_warm` `1.17%` + `wf_emit_call_full_cold` `0.58%` (`wf_expr_call_slow_cold` and `wf_call_scan_args_slow_cold` both `< 0.05%`) = **`1.75%`** (**`-0.99 pp` / `-36%` of call-escape cycles**; `wf_eval_direct_call_hot` `0.85%`).

## Generated-Program Runtime Gate (`summary/runtime_gate.tsv`)

| Workload | Paired wall (base -> head ms) | Delta (self / other) | `cycles:u` base -> head | `instructions:u` base -> head | Output parity |
|---|---:|---:|---:|---:|---|
| `sqlite3 speedtest1 --size 15 --memdb` | 392.35 -> 393.53 | +0.30% / -0.38% | 2142.92M -> 2148.39M (+0.26%) | 8377.29M -> 8375.32M (-0.02%) | Identical |
| `radbin --rdi` (`rad_server_c0`) | 42.32 -> 41.82 | **-1.19% / -1.01%** | 231.00M -> 227.54M (**-1.50%**) | 852.98M -> 847.00M (**-0.70%**) | Byte-equal `.rdi` |

## Directory Contents

- `summary/`: `pair_compile_3pad.tsv`, `perf_stages_func_body.tsv`, `perf_stat_rad.tsv`, `runtime_gate.tsv`
- `raw/`: `host_env.txt`, `hot_be_sha256.txt`, `bin_sha256.txt`, `wf_bench_selftest.txt`, `gates/*.log`, `obs/cold_call_escape_counts.tsv`, `parity/runtime_parity.tsv`, `nm/*.txt`, `ab/{pair_compile,stages,perf_stat,perf_sym,pair_runtime,pmc_runtime}/`
- `locks/`: per-command `exclusive.sh` host state and stderr logs
- `scripts/`: `run_gates_5274.sh`, `run_ab_5274.sh`, `make_5274_obs.py`, `summarize_5274.py`
- `SHA256SUMS`: SHA-256 manifest of all files in this record
