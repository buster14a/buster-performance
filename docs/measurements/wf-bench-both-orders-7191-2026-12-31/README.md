# `wf_bench --pair --both-orders` verification and fault-injection record (`buster#7191`)

Verification logs and pre-fix / post-fix independent mutation-testing evidence for
[buster14a/buster#7191](https://github.com/buster14a/buster/issues/7191) on branch `neon/astra-7187-7191`.

- **Merge base:** `fa5cb26a998d27c72ec11fb10936f587dca1f214`
- **Round 1 pre-fix head:** `e8e4a96a253a05c609df4c143b3b0d6b8363e917`
- **Round 1 / Round 2 pre-fix head:** `afef6d4ac8ea699b5028106c293e834e01ed3589`
- **Final reviewed head:** `7a855b03363622e9d1cc7b4f970280d68554e032`
- **Changed files in buster:** `src/buster/tools/dev/bench.c`, `docs/commands/wavefront-timing.md`, `docs/wavefront-debug-info.md`
- **9700X plain controls:** not checked here (held pending explicit post-review clearance; `#6915` and `#7195` remain on hold with no run)

## Independent fault injections (disposable `git archive` copies)

Each fault was applied independently in a disposable `/tmp` copy extracted via `git archive <sha> src`, compiled with `clang -O2 -Wall -Wextra -Werror`, and tested with `./wf_bench --self-test`. Zero fault variants were committed to the branch.

| Fault | Mutation | Pre-fix | Final (`7a855b03`) | Evidence |
| --- | --- | --- | --- | --- |
| A | `wfb_both_orders_files_ci`: `sets - 1u` -> `2u * sets - 1u` | `e8e4a96a`: `build=0`, `self-test=1` (`numeric=0`, `slow0-FR` mismatch) | `build=0`, `self-test=1` (`numeric=0`, `slow0-FR` mismatch) | `faults-pre-e8e4a96a/fault-A.*`, `faults-post-7a855b03/fault-A.*` |
| B | `wfb_pair_main`: live `bo_data` collection `step.rep == 1u` -> `step.rep == 0u` | `e8e4a96a`: `build=0`, `self-test=0` (**escaped**) | `build=0`, `self-test=1` (`live=0`, caught by live-vs-`--read-raw` summary equality) | `faults-pre-e8e4a96a/fault-B.*`, `faults-post-7a855b03/fault-B.*` |
| C | `wfb_both_orders_step`: disable F/R round alternation (`parity = 0u`) | `e8e4a96a`: `build=0`, `self-test=1` (`numeric=0 cap=0 corrupt=0`, **`live=1` escaped**) | `build=0`, `self-test=1` (`numeric=0 cap=0 live=0 corrupt=0`, literal file-identity check catches `live=0`) | `faults-pre-e8e4a96a/fault-C.*`, `faults-post-7a855b03/fault-C.*` |
| D | `wfb_both_orders_validate_args`: disable canonical arm-name check (`var_label[v][0] == '\0'`) | `afef6d4a`: `build=0`, `self-test=0` (**escaped** because shared explicit `-o` with `--out-state existing` still exited 2 for output-alias) | `build=0`, `self-test=1` (`refuse=0`, caught via valid `{out}` + positive control + exact stderr diagnostic assertions) | `faults-pre-afef6d4a/fault-D-pre.*`, `faults-post-7a855b03/fault-D.*` |

## Exact-head checks (`7a855b03363622e9d1cc7b4f970280d68554e032`)

- `self-test.log`: `clang -O2 -Wall -Wextra -Werror` build + `./build/wf_bench --self-test` PASS — all 26/26 T & C oracle rows within `5e-7`, `#7191` 3-row table exact to 4 decimals, `asymmetric-FR` distinct 6-decimal centres verified, 8x1024 capacity without truncation, live 2x3 literal file-identity order + `{out}` new/existing + exact live-vs-readback summary equality, positive plain control (`rc=0`) + 31 pre-spawn CLI refusals (`rc=2`, exact stderr diagnostics, 0 spawns, 0 copies, untouched output & raw; targeted refusals use valid `{out}` with output-sentinel/alias safety tested separately), and 35 corrupt/mismatched raw refusals (`rc=1`).
- **ASan + UBSan + LSan (`detect_leaks=1`):**
  - `both-orders-only-lsan.log`: standalone `wfb_self_test_both_orders()` (with all spawned child `wf_bench` processes also running under `ASAN_OPTIONS=detect_leaks=1:halt_on_error=1 UBSAN_OPTIONS=print_stacktrace=1:halt_on_error=1`): **PASS (exit 0, 0 ASan/UBSan/LSan findings)**.
  - `cli-san-lsan-refusals-and-corrupt.log`: direct CLI verification (positive plain control, targeted refusals with valid `{out}` + exact diagnostics, separate `--out-state new` sentinel and `--out-state existing` alias safety checks, live vs `--read-raw` 6-decimal equality, and 12 corrupt raw-file cases) under ASan + UBSan + LSan (`detect_leaks=1:halt_on_error=1`): **PASS (exit 0, 0 ASan/UBSan/LSan findings)**.
  - `base-vs-head-lsan-comparison.txt`: full `./build/wf_bench_san --self-test` with `detect_leaks=1` fails identically (exit 1) on unchanged merge base `fa5cb26a998d` (`442,811 bytes` in `11,373` allocations, 23 leak blocks, 9 `the line for the 9700X` failures) and final head `7a855b033636` (`452,077 bytes` in `11,434` allocations, 23 leak blocks, same 9 `the line for the 9700X` failures). Both report the exact same 12 unique source frames, all inside untouched `src/buster/tools/dev/bench_line.c` (`wfl_join` / `wfl_test*`) called from `bench_sweep.c:2968`; **zero new leak frames (`[]`) introduced by HEAD**.
  - `asan-ubsan-noleak-self-test.log`: full `--self-test` with `ASAN_OPTIONS=detect_leaks=0:halt_on_error=1 UBSAN_OPTIONS=print_stacktrace=1:halt_on_error=1`: **PASS (exit 0)**.
- `cli-refusals-and-corrupt.log`: direct CLI proof on production `-O2` binary matching `cli-san-lsan-refusals-and-corrupt.log` (exit 0).
- `clang-analyze.log`: 0 warnings in changed/added code (6 pre-existing warnings in untouched lines).
- GCC C17 build (`cc -std=c17 -O0 -Wno-format-truncation`): exit 0, 0 warnings.
- `consumers.log`: `queue-facts --self-test .` (469 checks, 0 failures; compiles with `#include "../dev/bench.c"`), `queue-plan --self-test` (3417 checks, 0 failures), `bench-run-fixtures` (71+4 checks, 0 failed), `changes --self-test` (1104 checks, 0 failures), `wf_opt_bench --self-test` (PASS 8/8).
- `repo-checks.log`: `single_return` (0), `style self-test` (18/18), `style check` (0 failures), `inventory check` (192 entries, 0 problems), `source-checks` (51 checks passed), `guide-size` (`wavefront-timing.md` 58,246/60,000 bytes; `wavefront.md` untouched at 59,928/60,000 bytes), `git diff --check` clean, `queue-conflicts --local` clean, `dco audit` (9/9 signed).
- `check-builds.log`: `./build/wf_bench --check-builds` with pinned toolchain passed on `afef6d4ac8` (`wf_bench --check-builds: --sweep and --linker can build afef6d4ac beside 1 old revision`; `builds_check`, `bench_builds.c`, `bench_sweep.c`, and `bench_linker.c` are byte-identical between `afef6d4ac8` and `7a855b0336`).
