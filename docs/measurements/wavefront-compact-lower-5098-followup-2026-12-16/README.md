# Wavefront Compact Lowering Core Follow-Up (#5098) — 2026-12-16

Raw 9700X (`benchpress`, AMD Ryzen 7 9700X, CPU 2, SMT sibling offline, `exclusive.sh`) measurement receipts for the branch-elimination and zero-bloat direct-emit follow-up on [buster14a/buster#5098](https://github.com/buster14a/buster/issues/5098).

- **Base**: `main` @ `23b722aa`
- **Head**: `agy/5098-lower-opt` (`src/buster/compiler/c_wavefront_lower.c` only)
- **Host compiler**: staged Clang 23.1.4 (`-O3 -march=znver5 -fno-strict-aliasing`)

## Summary of Changes

1. **Zero-`HOT_BE`-bloat `wf_eval_expr` shrinking & branch collapse (`-153 B` in `wf_eval_expr`)**:
   - Pass pre-packed `d_osp` directly from all 9 callers, moving `expr_outer_live` save/restore to the only 2 rare callers (`wf_lower_expr_slice_ex`, `wf_expr_postfix_slow_io_cold`).
   - Add `BUSTER_WF_ROLE_AFTER_TDEF` (`0x20`) and `BUSTER_WF_ROLE_DECL_AFTER` (`0x40`) to `wf_role_lut[256]`; gate `LPAREN` typedef lookup on `kinds[p + 2]`.
   - Single `ik = kinds[p]` load + merged `RPAREN` check; hoist `p += 1u` right after `(push_op | otop) == 0u` (with `p -= 1u` on rare `push_op == 0u` / `0x1f0000u`) to break the Zen 5 loop-carried token-index dependency chain (`p += nz`) and avoid stack-spill round-trips.
   - Branchless `cmp_reg_lv` and 1-compare `need_mv` (`((uint32_t)vtop & 0x6fu) <= WF_REG_RDX && rslot < 5u`).
   - Collapse `ASSIGN` fast-path guards (`4 -> 1` branch) and `BINOP` `b_fast`/`bad_l`/`bad_r`/`sz_bad` guards (`8 -> 4` branches, killing the 3-branch `sz_ok` chain) without adding register spills.
2. **`wf_eval_direct_call_hot` (`-25 B`) & zero-`HOT_BE`-bloat `gp_var` variadic fast path**:
   - 1-branch product `((uint32_t)(ak1 - WF_TOK_RPAREN) * (uint32_t)(ak1 - WF_TOK_COMMA)) == 0u` in `wf_eval_direct_call_hot` and `wf_eval_call_1nl_pm`.
   - Branchless `INT`/`STR`/`CHAR` `cmov` (eliminating `jmp *%rdx` indirect jump table), `tzcnt` `leaf_mask` emit loop, branchless `lut_op`/`ld_op`, and constant `p += 2u` with direct `goto wf_call_emit` on `WF_TOK_RPAREN`.
   - All-leaf GP variadic fast path inside `wf_expr_call_slow_cold` (`+0 B` in `.text.wf_hot_be` and `.text.wf_warm_be`), eliminating `~1,400` stack-spill mops and `-9.0 KB` to `-11.7 KB` of generated `.text` on `sqlite3.c`.
3. **Statement dispatch, local decls, warm assign alias, and `amp_mask` fix (`-79 B` in `wf_lower_function_body_fast`)**:
   - Sentinel `eng->ctrl[0]` (`ctrl_st = 1u << 8`) eliminating `csp > 0` checks; removed redundant `p < body_end` checks; branchless `nbd` on `if`/`while`/`} else`; merged `if`/`while` product check ordered before `LPAREN`/`RETURN`; single XOR-OR `RBRACE` `else` test.
   - Branchless `bad_asg` and bitwise `ur` in `wf_stmt_local_decl_warm` (with ASan-safe 8-entry `wf_callee_regs[8]`).
   - Handle `wf_val_reg(lv) == dst` alias in `wf_expr_binop_io_cold` plain assignment (`~358` fewer cold escapes).
   - Fixed `amp_mask[w1]` tail-masking in `wf_lower_function`.

## Key Results

### Hot `.text.wf_hot_be` Footprint (`section_sizes.txt`, `nm_cand_p0.txt`, `znver5`)

| Section / Symbol | Base (`23b722aa`) | Head (`cand`) | Delta |
| --- | ---: | ---: | ---: |
| `.text.wf_hot_be` | 10,427 B (10.18 KB) | **10,146 B (9.91 KB <= 12 KB)** | **-281 B** |
| `.text.wf_warm_be` | 17,982 B (17.56 KB) | 18,305 B (17.88 KB) | +323 B |
| `.text.wf_hot_enc` | 3,384 B (3.30 KB) | 3,384 B (3.30 KB) | +0 B |
| `wf_eval_expr` | 4,481 B | 4,328 B | **-153 B** |
| `wf_lower_function_body_fast` | 2,650 B | 2,571 B | **-79 B** |
| `wf_lower_function` | 1,710 B | 1,728 B | +18 B |
| `wf_eval_direct_call_hot` | 1,467 B | 1,442 B | **-25 B** |
| `wf_encode_flush` | 3,384 B | 3,384 B | +0 B |

### Paired Non-Multiplexed `--perf-stages` (`base_perf_stages.txt` vs `cand_perf_stages.txt`)

All 5 single-TU corpora ran at `100.00%` counter running share and improved on `uninstrumented_ref`, `FUNC_BODY` cycles, `ENCODE` cycles, `BRANCH_M`, `BMISS_K`, `L1I_MS_K`, and `FE_NOOP_M`:

| Corpus | Metric | Base (`23b722aa`) | Head (`cand`) | Delta |
| --- | --- | ---: | ---: | ---: |
| `sqlite3.c` (5 reps) | `uninstrumented_ref` | 8.333 ms (44.082 M cyc) | **8.040 ms (42.947 M cyc)** | **-3.52% (-2.57% cyc)** |
| | `FUNC_BODY` cycles / insns | 21.458 M / 46.892 M | **20.664 M / 46.449 M** | **-3.70% / -0.94%** |
| | `FUNC_BODY` `BRANCH_M` / `BMISS_K` | 7.305 M / 404.99 K | **6.831 M / 367.43 K** | **-6.49% / -9.27%** |
| | `FUNC_BODY` `L1I_MS_K` / `FE_NOOP_M` | 150.07 K / 98.798 M | **141.92 K / 93.615 M** | **-5.43% / -5.25%** |
| | `ENCODE` cycles / mops | 1.639 M / 311,310 | **1.607 M / 309,882** | **-1.95% / -1,428 mops** |
| `shell.c` (5 reps) | `uninstrumented_ref` | 2.748 ms | **2.705 ms** | **-1.56%** |
| | `FUNC_BODY` cycles / `BMISS_K` | 6.043 M / 97.48 K | **5.866 M / 90.49 K** | **-2.93% / -7.17%** |
| | `FUNC_BODY` `L1I_MS_K` / `FE_NOOP_M` | 57.32 K / 27.213 M | **54.20 K / 25.633 M** | **-5.44% / -5.81%** |
| `raddbg_main.c` (3 reps) | `uninstrumented_ref` | 30.174 ms | **29.738 ms** | **-1.44%** |
| | `FUNC_BODY` cycles / `BMISS_K` | 63.386 M / 710.81 K | **63.281 M / 682.79 K** | **-0.17% / -3.94%** |
| | `FUNC_BODY` `L1I_MS_K` / `FE_NOOP_M` | 744.87 K / 255.451 M | **672.41 K / 246.831 M** | **-9.73% / -3.37%** |
| `radbin_main.c` (3 reps) | `uninstrumented_ref` | 9.350 ms | **9.240 ms** | **-1.18%** |
| | `FUNC_BODY` cycles / `BMISS_K` | 19.960 M / 229.57 K | **19.745 M / 215.05 K** | **-1.08% / -6.32%** |
| | `FUNC_BODY` `L1I_MS_K` / `FE_NOOP_M` | 233.04 K / 78.177 M | **210.07 K / 75.097 M** | **-9.86% / -3.94%** |
| `lnk.c` (3 reps) | `uninstrumented_ref` | 11.569 ms | **11.524 ms** | **-0.39%** |
| | `FUNC_BODY` cycles / `BMISS_K` | 28.992 M / 374.04 K | **28.600 M / 352.56 K** | **-1.35% / -5.74%** |
| | `FUNC_BODY` `L1I_MS_K` / `FE_NOOP_M` | 375.20 K / 125.116 M | **335.30 K / 119.752 M** | **-10.63% / -4.29%** |

### 3-Placement Paired Cold `wf_bench` (`wf_bench_part1.txt`, `wf_bench_part2.txt`, `raw/*.raw`)

| Corpus | `p0` ratio | `p1040` ratio | `p2096` ratio | 3-placement mean | Cold median (`base -> cand`) |
| --- | ---: | ---: | ---: | ---: | --- |
| `sqlite3.c` (15 reps) | 0.9754 | 0.9757 | 0.9792 | **-2.32%** | 8.858 -> **8.682 ms** (1.073 -> **1.095 GB/s**) |
| `shell.c` (15 reps) | 0.9791 | 0.9943 | 0.9833 | **-1.44%** | 3.424 -> **3.374 ms** |
| `lua_batch` 33u (9 reps) | 0.9915 | 0.9875 | 0.9885 | **-1.08%** | 9.421 -> **9.318 ms** |
| `musl_batch` 1,336u (5 reps) | 1.0005 | 0.9880 | 0.9910 | **-0.68%** | 28.564 -> **28.351 ms** |
| `lnk.c` (7 reps) | 0.9950 | 0.9997 | 0.9976 | **-0.26%** | 13.555 -> **13.539 ms** |
| `raddbg_main.c` (5 reps) | 0.9938 | 1.0051 | 1.0046 | +0.12% (flat) | 34.892 -> 34.922 ms (`--perf-stages` -1.44%) |
| `radbin_main.c` (7 reps) | 0.9993 | 1.0020 | 1.0033 | +0.15% (flat) | 11.043 -> 11.059 ms (`--perf-stages` -1.18%) |

### Generated-Program Runtime Gate (`runtime_gate.txt`, `rt_*.raw`, `<= 2%` regression limit)

Generated `sqlite3.o` `.text` shrank by **-11,734 B** (`2,240,984 -> 2,229,250 B`).

| Benchmark | Base med | Head (`cand`) med | Per-round ratio | Output |
| --- | ---: | ---: | ---: | --- |
| SQLite `speedtest1 --size 25 --memdb` | 715.403 ms | **711.855 ms** | **0.9974 (-0.26%)** | Hash `7557766 d92a9814...` identical |
| Lua `arithmetic.lua` | 0.562 ms | 0.549 ms | **0.9674 (-3.26%)** | byte-equal |
| Lua `calls.lua` | 0.610 ms | 0.616 ms | 1.0061 (+0.61%) | byte-equal |
| Lua `closures.lua` | 0.243 ms | 0.245 ms | **0.9801 (-1.99%)** | byte-equal |
| Lua `strings.lua` | 0.268 ms | 0.274 ms | 1.0011 (+0.11%) | byte-equal |
| Lua `tables.lua` | 0.556 ms | 0.558 ms | **0.9961 (-0.39%)** | byte-equal |

### Correctness, Sanitizer & Policy Gates (`wf_gates.txt`)

- `wf_gates`: **9/9 PASS** (`37.60s`) — `build`, `self` (`--test`, preamble pool, value fixtures across 65 tile targets), `tile` (`4k==24k==48k`), `ctest` (`220/220`), `sqlite` (`sys0`+`cli14`), `lua` (`33u x 3 link orders x 5 scripts`), `musl` (`1,336/1,336`), `rad` (`5/5` + `8/8` tests), `san` (ASan+UBSan + `BUSTER_WF_CHECK_LABELS`).
- `./build.sh --config Release`: PASS (`12.0s`); `./build.sh check-call-graph --config Release`: PASS (`0 cycles, 15 allowed, 0 split variables`); `./build/compiler test-call-graph`: PASS (`38/38`).
- `single_return check`: PASS (`0 functions break the rule`, no allowlist additions).

## Files

- `section_sizes.txt`, `nm_base_p0.txt`, `nm_cand_p0.txt`: `.text.wf_*` section sizes and `nm -n -S` symbol dumps for `buster-wf-cc-p0`.
- `base_perf_stages.txt`, `cand_perf_stages.txt`: paired non-multiplexed `--perf-stages` receipts across all 5 single-TU corpora.
- `wf_bench_part1.txt`, `wf_bench_part2.txt`, `raw/*.raw`: 3-placement paired cold `wf_bench` logs and raw per-round samples across all 7 corpora.
- `runtime_gate.txt`, `rt_*.raw`: paired SQLite `speedtest1` and Lua 5-script runtime receipts.
- `wf_gates.txt`: full 9/9 `wf_gates` log.
