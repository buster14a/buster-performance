# buster#5298 scalar FUNC_BODY hot-path slice on the 9700X

Next bounded slice of [buster#5298](https://github.com/buster14a/buster/issues/5298) / [buster#4961](https://github.com/buster14a/buster/issues/4961): trim the scalar `FUNC_BODY`
lowering hot path without changing emitted objects. Base is `6929515dc` (`origin/main`), head is
`63a6fde51` (the PR head after review). Host: benchpress (Ryzen 7 9700X), CPU 2, CI clang
`efdd1dbd089b99bfcfcde7b8eb1236163f2e88df5a981cca4f783ec9cb5e0378/bin/clang` with
`-O3 -g -march=znver5 -fno-strict-aliasing -Wall -Wextra -Werror`. Every build, gate, `perf stat`
and `wf_bench` run took its own `~/buster-fast-bench/exclusive.sh` grant (`lock5298.sh`).

## Change

One bounded set of hot-path changes in `src/buster/compiler/c_wavefront_lower.c` (`change.patch`):

- `BUSTER_WF_ROLE_QUAL` bit in the 256-byte token-role table compacts the `const`/`volatile`/`restrict`
  qualifier tests in `wf_parse_fast_type_warm` and the warm local-declaration modifier loop.
- `wf_eval_direct_call_hot` tests the common fast-call condition first and routes the rare
  lazy-prototype materialization arm to `wf_eval_direct_call_after_materialize_cold`. That cold helper
  rechecks the same fast-eligibility condition after materialization and calls the fast direct-call
  body before the converting path and the slow path, preserving the original first-call routing
  (review fix on the PR).
- `wf_emit_return_convert_cold` moves the narrow/widen return conversions behind a single cold helper;
  the special return-type predicate becomes two bitmask tests.
- `wf_realign_frame_cold` derives the frame bounds from engine state instead of passing two extra
  hot-path arguments; `wf_scan_addr_taken_check_warm` moves the `&`-mask range scan into a warm helper.
- `wf_bind_pop_to(eng, 0)` moves into `wf_finish_func_sym_cold`, and the two semicolon/empty-result tests
  in `wf_stmt_expr_warm` become one condition (with the C3 skip census hook preserved under trace builds).

## Size, parity and gates

| section | base (B) | head (B) | delta |
| --- | ---: | ---: | ---: |
| `.text.wf_hot_be` | 11,264 | 10,823 | -441 |
| `.text.wf_warm_be` | 19,148 | 19,303 | +155 |
| hot + warm | 30,412 | 30,126 | -286 |

`wf_bench --check-placements` PASS on the three built placements (`BUSTER_WF_HOT_PAD_BYTES` 0, 1040,
2096; 5/5 hot symbols have three distinct `addr & 0xfff` values).

- **Object parity (`parity.log`, `parity5298.sh`):** 1,594 objects byte-identical: SQLite `sqlite3.c`,
  `shell.c`, RAD `raddbg_main.c`, `radbin_main.c`, `lnk.c`, Lua 33 units, musl 1,336 units and
  c-testsuite 220 units. RAD objects pin `__TIME__`/`__DATE__` in both arms because `lnk.c` embeds them.
  The local `sqlite3` build also matches the pre-rebase baseline SHA `37e3f810...`.
- **`wf_gates` default (`gates_all.log`):** all 10 gates PASS (`build`, `self`, `tile`, `ctest`
  220/220, `sqlite`, `lua` 33, `musl` 1,336/1,336, `rad` 5/5 + 8/8, `skip` C3 censuses, `san`
  ASan+UBSan+label check), 34.86 s.
- **Fresh sanitizer gates (`gates_san.log`):** `--only msan` PASS (21.14 s, origins clean) and
  `--only tsan` PASS (7.91 s), each with a fresh temporary directory.
- **Style / one-return:** `style self-test` 18/18, `style check` 0 failures, `single_return check`
  0 functions break the rule.
- **Correctness checks added during review:** the end-of-function `eng->cur_fn_name_id = 0` reset is
  kept so file-scope `__func__` after a function is still refused (both arms refuse it with the same
  undeclared-identifier diagnostic); the lazy-prototype first-call routing is pinned by
  `wf_eval_direct_call_after_materialize_cold`.

## `perf stat` on all seven corpora (p0, `-r 15`)

`perfstat5298.sh` runs a fresh compiler process per reading with
`perf stat -x, -r 15 -e instructions:u,cycles:u,branches:u,branch-misses:u,instructions:k` on
`taskset -c 2`. `perf_other5298.sh` does the same with `-r 5` for the batch corpora. Raw lines are
in `results5/final_*_p*.stderr` and `results5/other_*.err`. Instructions and branches are deterministic
to a few instructions across placements.

| corpus | base instr | head instr | delta | base br | head br | delta br |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| sqlite3 | 104,281,098 | 104,005,881 | -275,217 (-0.264%) | 14,051,003 | 13,941,128 | -109,875 |
| raddbg | 488,973,896 | 488,239,517 | -734,379 (-0.150%) | 67,858,487 | 67,546,877 | -311,610 |
| radbin | 136,102,939 | 135,920,219 | -182,720 (-0.134%) | 20,514,554 | 20,426,482 | -88,072 |
| lnk | 165,717,473 | 165,420,848 | -296,625 (-0.179%) | 24,230,110 | 24,090,755 | -139,355 |
| lua33 | 97,583,286 | 97,522,797 | -60,489 (-0.062%) | 15,998,324 | 15,955,560 | -42,764 |
| ctest220 | 22,785,914 | 22,764,035 | -21,879 (-0.096%) | 3,798,108 | 3,787,461 | -10,647 |
| musl1336 | 324,628,627 | 324,638,800 | +10,173 (+0.003%) | 50,135,604 | 50,083,340 | -52,264 |

The six scalar/Rad/Lua corpora reduce instructions and branches; `musl1336` has a +0.003% instruction
delta (10,173) while its branches fall by 52,264 and its p0 cycles reading falls by 0.40%. Cycle means
are noisier than instructions: `sqlite3` p0 `46.311 -> 46.085 M` (-0.49%), `raddbg` p0 `157.402 ->
157.346 M` (-0.04%); the two p1040 perf readings showed elevated cycle noise (`sqlite3` +5.1%/+5.4%,
`raddbg` +2.7%/+3.1%) while the paired cold wall time at p1040 was 0.9998 (`sqlite3`) and 0.9970
(`raddbg`), so the p1040 cycle difference is treated as noise; raw files for both readings are in
`results5/`.

### Three placements for sqlite3 and raddbg (instructions/branches)

| corpus | pad | instr delta | branch delta |
| --- | ---: | ---: | ---: |
| sqlite3 | 0 | -275,217 (-0.264%) | -109,875 |
| sqlite3 | 1040 | -275,218 (-0.264%) | -109,875 |
| sqlite3 | 2096 | -275,219 (-0.264%) | -109,877 |
| raddbg | 0 | -734,379 (-0.150%) | -311,610 |
| raddbg | 1040 | -734,381 (-0.150%) | -311,611 |
| raddbg | 2096 | -734,380 (-0.150%) | -311,613 |

## `--perf-stages` FUNC_BODY (5 iterations, pass 1)

Logs: `results5/final_stages_*`. `FUNC_BODY` instructions and branches:

| corpus | base instr M | head instr M | delta M | base branch M | head branch M | delta M |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| sqlite3 | 49.868 | 49.661 | -0.207 | 7.343 | 7.255 | -0.088 |
| raddbg | 166.182 | 165.561 | -0.621 | 25.136 | 24.852 | -0.284 |

(Stage instruction sums are one pass average; total `perf stat` is the end-to-end measurement.)

## Paired cold wall time (`wf_bench --pair --copies 4 --reps 40 --repeat 2`)

Each arm's executable is copied to four fresh files (`--copies 4`, copy-spread control), interleaved
round by round on CPU 2. Ratio is the mean of the four after-itself medians, head/base. Raw samples
and summaries (`pair_sqlite3.log`, `pair_raddbg.log`, `results5/final_pair_*`):

| corpus | p0 | p1040 | p2096 |
| --- | ---: | ---: | ---: |
| sqlite3 | 0.9991 (8.927 / 8.935 ms) | 0.9998 (8.927 / 8.929 ms) | 0.9999 (8.922 / 8.923 ms) |
| raddbg | 0.9975 (32.845 / 32.927 ms) | 0.9970 (32.918 / 33.017 ms) | 0.9970 (32.842 / 32.942 ms) |

The paired wall-time improvement is small and near the copy-spread control: sqlite3 is level to
-0.09%, raddbg improves -0.25% to -0.30% at all three placements. The deterministic evidence is the
retired-instruction and branch reduction above.

## Files

- `change.patch`: exact source diff against base `6929515dc`.
- `meta.txt`: commits, binaries, hashes, section sizes.
- `*.sh`: Benchpress harness as run (`build5298.sh`, `build_tools5298.sh`, `parity5298.sh`,
  `perfstat5298.sh`, `perf_other5298.sh`, `stages5298.sh`, `pair5298.sh`, `lock5298.sh`).
- `results5/`: raw `perf stat` stderr, second p1040 readings, `--perf-stages` logs and pair raw files.
- `parity.log`, `gates_all.log`, `gates_san.log`, `pair_sqlite3.log`, `pair_raddbg.log`.
