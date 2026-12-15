# Wavefront Compact Lowering Core (#5098) — 2026-12-15

Raw 9700X (`benchpress`, AMD Ryzen 7 9700X, CPU 2, SMT sibling offline, `exclusive.sh`) measurement receipts for [buster14a/buster#5098](https://github.com/buster14a/buster/issues/5098).

- **Base**: `origin/wavefront-engine` @ `ff439ad1f`
- **Head**: `opencode/5098-wavefront-compact-lower` (`v24`)
- **Host compiler**: staged Clang 23.1.4 (`-O3 -march=znver5 -fno-strict-aliasing`)

## Key Results

### Hot `.text.wf_hot_be` footprint (`nm_v24_p0.txt`, `buster-wf-cc-p0`, `znver5`)

| Symbol | Size (B) |
| --- | ---: |
| `wf_eval_expr` | 4,481 |
| `wf_lower_function_body_fast` | 2,650 |
| `wf_lower_function` | 1,667 |
| `wf_eval_direct_call_hot` | 1,467 |
| **Total `.text.wf_hot_be`** | **10,265 B (10.02 KB <= 12 KB gate)** |
| `wf_encode_flush` (`.text.wf_hot_enc`) | 3,361 |

### B3 vs B6 Stage 2 A/B Gate (`v10`, 9700X)

- `B6` (lean `WfMop` + AVX-512 `wf_encode_flush`) decisively beat `B3` (direct branchless LUT x86-64 emission):
  - `sqlite3.c`: `FUNC_BODY + ENCODE = 24.81 M` cyc (`46.32 M` insns, `264.8 K` L1I) vs `B3` `26.23 M` cyc (`61.66 M` insns, `401.0 K` L1I).
  - `raddbg_main.c`: `FUNC_BODY + ENCODE = 71.92 M` cyc vs `B3` `82.10 M` cyc.
- `B3` was reverted and `B6` selected.

### Paired `--perf-stages` (`base_perf_stages.txt` vs `perf_stages.txt`)

| Corpus | Metric | Base (`ff439ad1f`) | Head (`v24`) | Delta |
| --- | --- | ---: | ---: | ---: |
| `sqlite3.c` (5 reps) | `uninstrumented_ref` | 9.226 ms | 8.744 ms | **-5.22%** |
| | `FUNC_BODY` cycles | 24.790 M | 22.467 M | **-9.37%** |
| | `FUNC_BODY` IPC | 1.77 | 2.10 | **+18.6%** |
| | `FUNC_BODY` `L1I_MS_K` | 496.23 K | 226.07 K | **-54.4%** |
| | `FUNC_BODY` `OC_MISS_M` | 6.861 M | 4.046 M | **-41.0%** |
| | `FUNC_BODY` `FE_NOOP_M` | 133.99 M | 109.15 M | **-18.5%** |
| | `FUNC_BODY` `BMISS_K` | 445.60 K | 414.23 K | **-7.0%** |
| | `ENCODE` cycles / mops | 1.549 M / 319,179 | 1.616 M / 311,310 | -2.5% mops |
| `raddbg_main.c` (3 reps) | `uninstrumented_ref` | 33.397 ms | 32.911 ms | **-1.46%** |
| | `FUNC_BODY` cycles | 67.961 M | 65.239 M | **-4.01%** |
| | `ENCODE` cycles | 6.019 M | 5.770 M | **-4.14%** |
| | `FUNC_BODY` `L1I_MS_K` | 1,264.01 K | 782.13 K | **-38.1%** |
| | `FUNC_BODY` `OC_MISS_M` | 16.632 M | 12.840 M | **-22.8%** |
| | `FUNC_BODY` `BMISS_K` | 799.45 K | 737.30 K | **-7.8%** |

### 3-Placement Paired Cold `wf_bench` (`wf_bench_part1.txt`, `wf_bench_part2.txt`, `raw/*.raw`)

21/21 placements across all 7 corpora are faster than `base`:

| Corpus | `p0` ratio | `p1040` ratio | `p2096` ratio | 3-placement mean | Cold median (`base -> v24`) |
| --- | ---: | ---: | ---: | ---: | --- |
| `sqlite3.c` (11 reps) | 0.9545 | 0.9569 | 0.9541 | **-4.48%** | 9.88 -> 9.44 ms (0.962 -> **1.007 GB/s**) |
| `shell.c` (11 reps) | 0.9872 | 0.9857 | 0.9882 | **-1.30%** | 3.73 -> 3.70 ms |
| `raddbg_main.c` (5 reps) | 0.9930 | 0.9924 | 0.9920 | **-0.75%** | 39.78 -> 39.49 ms |
| `radbin_main.c` (7 reps) | 0.9918 | 0.9914 | 0.9944 | **-0.75%** | 13.14 -> 13.08 ms |
| `lnk.c` (7 reps) | 0.9874 | 0.9838 | 0.9886 | **-1.34%** | 15.75 -> 15.57 ms |
| `lua_batch` 33u (9 reps) | 0.9786 | 0.9791 | 0.9797 | **-2.09%** | 10.54 -> 10.31 ms |
| `musl_batch` 1336u (5 reps) | 0.9952 | 0.9915 | 0.9901 | **-0.77%** | 30.57 -> 30.35 ms |

### Generated-Program Runtime Gate (`runtime_gate.txt`, `rt_*.raw`, `<= 2%` regression limit)

| Benchmark | Base med | Head (`v24`) med | Per-round ratio | Output |
| --- | ---: | ---: | ---: | --- |
| SQLite `speedtest1 --size 25 --memdb` | 754.511 ms | 742.918 ms | **0.9870 (-1.30%)** | Hash `2617257 6218819e...` identical |
| Lua `arithmetic.lua` | 60.255 ms | 58.602 ms | **0.9720 (-2.80%)** | byte-equal |
| Lua `calls.lua` | 35.668 ms | 35.641 ms | **0.9992 (-0.08%)** | byte-equal |
| Lua `closures.lua` | 105.606 ms | 101.859 ms | **0.9637 (-3.63%)** | byte-equal |
| Lua `strings.lua` | 68.182 ms | 68.820 ms | **1.0099 (+0.99%)** | byte-equal |
| Lua `tables.lua` | 80.627 ms | 78.632 ms | **0.9757 (-2.43%)** | byte-equal |

### Correctness & Sanitizer Gate (`wf_gates.txt`)

- `wf_gates`: **9/9 PASS** (40.42s) — `build`, `self` (`--test` + value fixtures 4/4 + 65 tile targets), `tile` (`4k==24k==48k`), `ctest` (220/220), `sqlite` (sys0+cli14), `lua` (33u x 3 link orders x 5 scripts), `musl` (1,336/1,336), `rad` (5/5 + 8/8 tests), `san` (ASan+UBSan + `BUSTER_WF_CHECK_LABELS`).

## Files

- `base_perf_stages.txt`, `perf_stages.txt`: paired `--perf-stages` receipts on `sqlite3.c` and `raddbg_main.c`.
- `wf_bench_part1.txt`, `wf_bench_part2.txt`, `raw/*.raw`: 3-placement paired cold `wf_bench` logs and raw per-round CSV/TSV samples.
- `runtime_gate.txt`, `rt_*.raw`: paired SQLite `speedtest1` and Lua 5-script runtime receipts.
- `wf_gates.txt`: full 9/9 `wf_gates` log.
- `nm_base_p0.txt`, `nm_v24_p0.txt`: sorted `nm -S` symbol tables for `buster-wf-cc-p0`.
