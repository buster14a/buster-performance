# buster#5298 scalar FUNC_BODY hot-path slice on the 9700X

Next bounded slice of [buster#5298](https://github.com/buster14a/buster/issues/5298) / [buster#4961](https://github.com/buster14a/buster/issues/4961): trim the scalar `FUNC_BODY`
lowering hot path without changing emitted objects. Base is `6929515dc` (`origin/main`), head is
`bcdd6aa5a` (the PR commit). Host: benchpress (Ryzen 7 9700X), CPU 2, CI clang
`efdd1dbd089b99bfcfcde7b8eb1236163f2e88df5a981cca4f783ec9cb5e0378/bin/clang` with
`-O3 -g -march=znver5 -fno-strict-aliasing -Wall -Wextra -Werror`. Every build, gate, `perf stat`
and `wf_bench` run took its own `~/buster-fast-bench/exclusive.sh` grant (`lock5298.sh`).

## Change

One bounded set of hot-path changes in `src/buster/compiler/c_wavefront_lower.c` (`change.patch`):

- `BUSTER_WF_ROLE_QUAL` bit in the 256-byte token-role table compacts the `const`/`volatile`/`restrict`
  qualifier tests in `wf_parse_fast_type_warm` and the warm local-declaration modifier loop.
- `wf_eval_direct_call_hot` tests the common fast-call condition first and moves lazy prototype
  materialization into the rare arm.
- `wf_emit_return_convert_cold` moves the narrow/widen return conversions behind a single cold helper;
  the special return-type predicate becomes two bitmask tests.
- `wf_realign_frame_cold` derives the frame bounds from engine state instead of passing two extra
  hot-path arguments; `wf_scan_addr_taken_check_warm` moves the `&`-mask range scan into a warm helper.
- `wf_bind_pop_to(eng, 0)` moves into `wf_finish_func_sym_cold`, and the two semicolon/empty-result tests
  in `wf_stmt_expr_warm` become one condition (with the C3 skip census hook preserved under trace builds).

## Size, parity and gates

| section | base (B) | head (B) | delta |
| --- | ---: | ---: | ---: |
| `.text.wf_hot_be` | 11,264 | 10,814 | -450 |
| `.text.wf_warm_be` | 19,148 | 19,303 | +155 |
| hot + warm | 30,412 | 30,117 | -295 |

`wf_bench --check-placements` PASS on the three built placements (`BUSTER_WF_HOT_PAD_BYTES` 0, 1040,
2096; 5/5 hot symbols have three distinct `addr & 0xfff` values).

- **Object parity (`parity.log`, `parity5298.sh`):** 1,594 objects byte-identical: SQLite `sqlite3.c`,
  `shell.c`, RAD `raddbg_main.c`, `radbin_main.c`, `lnk.c`, Lua 33 units, musl 1,336 units and
  c-testsuite 220 units. RAD objects pin `__TIME__`/`__DATE__` in both arms because `lnk.c` embeds them.
  The local `sqlite3` build also matches the pre-rebase baseline SHA `37e3f810...`.
- **`wf_gates` default (`gates_all.log`):** all 10 gates PASS (`build`, `self`, `tile`, `ctest`
  220/220, `sqlite`, `lua` 33, `musl` 1,336/1,336, `rad` 5/5 + 8/8, `skip` C3 censuses, `san`
  ASan+UBSan+label check), 34.92 s.
- **Fresh sanitizer gates (`gates_san.log`):** `--only msan` PASS (21.11 s, origins clean) and
  `--only tsan` PASS (7.90 s), each with a fresh temporary directory.
- **Style / one-return:** `style self-test` 18/18, `style check` 0 failures, `single_return check`
  0 functions break the rule.
- **Correctness check added during review:** piecewise removal of the final `eng->cur_fn_name_id = 0`
  would accept file-scope `__func__` after a function; it was restored. Both arms now refuse
  `int x = (int)sizeof(__func__);` after a function with the same undeclared-identifier diagnostic.

## `perf stat` on all seven corpora (p0, `-r 15`)

`perfstat5298.sh` runs a fresh compiler process per reading with
`perf stat -x, -r 15 -e instructions:u,cycles:u,branches:u,branch-misses:u,instructions:k` on
`taskset -c 2`. `perf_other5298.sh` does the same with `-r 5` for the batch corpora. Raw lines are
in `results4/final_*_p*.stderr` and `results4/other_*.err`. Instructions and branches are deterministic
to a few instructions across placements.

| corpus | base instr | head instr | delta | base br | head br | delta br |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| sqlite3 | 104,281,100 | 104,019,772 | -261,328 (-0.251%) | 14,051,004 | 13,942,899 | -108,105 |
| raddbg | 488,973,895 | 488,402,673 | -571,222 (-0.117%) | 67,858,487 | 67,563,056 | -295,431 |
| radbin | 136,102,939 | 135,944,949 | -157,990 (-0.116%) | 20,514,554 | 20,428,923 | -85,631 |
| lnk | 165,717,472 | 165,468,520 | -248,952 (-0.150%) | 24,230,109 | 24,095,368 | -134,741 |
| lua33 | 97,583,287 | 97,539,551 | -43,736 (-0.045%) | 15,998,325 | 15,958,985 | -39,340 |
| ctest220 | 22,785,915 | 22,765,869 | -20,046 (-0.088%) | 3,798,109 | 3,787,702 | -10,407 |
| musl1336 | 324,628,627 | 324,655,736 | +27,109 (+0.008%) | 50,135,604 | 50,087,203 | -48,401 |

Commit-bound (`instructions:u`, `branches:u`, `branch-misses:u`, `cycles:u` mean) numbers are in the
raw stderr files; the cycle deltas are layout/turbo noise at p1040/p2096. `musl1336` is the only
corpus with a tiny instruction rise (+0.008%) while its branches fall by 48,401 and its cycles
reading falls; the other six all reduce instructions and branches.

### Three placements for sqlite3 and raddbg

| corpus | pad | instr delta | branch delta | cycles base | cycles head | delta |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| sqlite3 | 0 | -261,328 (-0.251%) | -108,105 | 46,284,831 | 46,075,618 | -0.45% |
| sqlite3 | 1040 | -261,326 (-0.251%) | -108,104 | 46,181,585 | 46,120,042 | -0.13% |
| sqlite3 | 2096 | -261,329 (-0.251%) | -108,104 | 46,051,222 | 46,093,661 | +0.09% |
| raddbg | 0 | -571,222 (-0.117%) | -295,431 | 157,224,934 | 157,191,547 | -0.02% |
| raddbg | 1040 | -571,221 (-0.117%) | -295,432 | 157,322,380 | 157,385,884 | +0.04% |
| raddbg | 2096 | -571,223 (-0.117%) | -295,433 | 157,534,542 | 156,929,016 | -0.38% |

## `--perf-stages` FUNC_BODY (5 iterations, pass 1)

Logs: `results4/final_stages_*`. `FUNC_BODY` instructions and branches:

| corpus | base instr M | head instr M | delta M | base branch M | head branch M | delta M |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| sqlite3 | 49.868 | 49.675 | -0.193 | 7.343 | 7.257 | -0.086 |
| raddbg | 166.182 | 165.724 | -0.458 | 25.136 | 24.868 | -0.268 |

(Stage instruction sums are one pass average; total `perf stat` is the end-to-end measurement.)

## Paired cold wall time (`wf_bench --pair --copies 4 --reps 40 --repeat 2`)

Each arm's executable is copied to four fresh files (`--copies 4`, copy-spread control), interleaved
round by round on CPU 2. Ratio is the mean of the four after-itself medians, head/base. Raw samples
and summaries (`pair_sqlite3.log`, `pair_raddbg.log`, `results4/final_pair_*`):

| corpus | p0 | p1040 | p2096 |
| --- | ---: | ---: | ---: |
| sqlite3 | 0.9988 (8.928 / 8.939 ms) | 0.9939 (8.913 / 8.967 ms; base copy spread 2.04%) | 0.9983 (8.915 / 8.930 ms) |
| raddbg | 1.0002 (32.866 / 32.859 ms) | 0.9991 (32.862 / 32.891 ms) | 0.9976 (32.856 / 32.934 ms) |

The paired wall-time improvement is small and near the copy-spread control: sqlite3 improves at all
three placements, raddbg is level at p0 (-0.02%) and improves at p1040/p2096 (-0.09% / -0.24%).
The deterministic evidence is the retired-instruction and branch reduction above.

## Files

- `change.patch`: exact source diff against base `6929515dc`.
- `meta.txt`: commits, binaries, hashes, section sizes.
- `*.sh`: Benchpress harness as run (`build5298.sh`, `build_tools5298.sh`, `parity5298.sh`,
  `perfstat5298.sh`, `perf_other5298.sh`, `stages5298.sh`, `pair5298.sh`, `lock5298.sh`).
- `results4/`: raw `perf stat` stderr, `--perf-stages` logs and pair raw files.
- `parity.log`, `gates_all.log`, `gates_san.log`, `pair_sqlite3.log`, `pair_raddbg.log`.
