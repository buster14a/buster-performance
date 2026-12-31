# `wf_bench --pair --both-orders` verification and fault-injection record (`buster#7191`)

Verification logs and pre-fix / post-fix independent mutation-testing evidence for
[buster14a/buster#7191](https://github.com/buster14a/buster/issues/7191) on branch `neon/astra-7187-7191`.

- **Pre-fix review head:** `e8e4a96a253a05c609df4c143b3b0d6b8363e917`
- **Final reviewed-fix head:** `afef6d4ac8ea699b5028106c293e834e01ed3589`
- **Changed files in buster:** `src/buster/tools/dev/bench.c`, `docs/commands/wavefront-timing.md`, `docs/wavefront-debug-info.md`
- **9700X plain controls:** not checked here (held pending explicit post-review clearance; `#6915` and `#7195` remain on hold with no run)

## Independent fault injections (disposable `git archive` copies)

Each fault was applied independently in a disposable `/tmp` copy extracted via `git archive <sha> src`, compiled with `clang -O2 -Wall -Wextra -Werror`, and tested with `./wf_bench --self-test`. Zero fault variants were committed to the branch.

| Fault | Mutation | Pre-fix (`e8e4a96a`) | Post-fix (`afef6d4a`) | Evidence |
| --- | --- | --- | --- | --- |
| A | `wfb_both_orders_files_ci`: `sets - 1u` -> `2u * sets - 1u` | `build=0`, `self-test=1` (`numeric=0`, `slow0-FR` mismatch) | `build=0`, `self-test=1` (`numeric=0`, `slow0-FR` mismatch) | `faults-pre-e8e4a96a/fault-A.*`, `faults-post-afef6d4a/fault-A.*` |
| B | `wfb_pair_main`: live `bo_data` collection `step.rep == 1u` -> `step.rep == 0u` | `build=0`, `self-test=0` (**escaped**) | `build=0`, `self-test=1` (`live=0`, caught by live-vs-`--read-raw` summary equality) | `faults-pre-e8e4a96a/fault-B.*`, `faults-post-afef6d4a/fault-B.*` |
| C | `wfb_both_orders_step`: disable F/R round alternation (`parity = 0u`) | `build=0`, `self-test=1` (`numeric=0 cap=0 corrupt=0`, **`live=1` escaped**) | `build=0`, `self-test=1` (`numeric=0 cap=0 live=0 corrupt=0`, literal file-identity check catches `live=0`) | `faults-pre-e8e4a96a/fault-C.*`, `faults-post-afef6d4a/fault-C.*` |

## Exact-head checks (`afef6d4ac8ea699b5028106c293e834e01ed3589`)

- `self-test.log`: `clang -O2 -Wall -Wextra -Werror` build + `./build/wf_bench --self-test` PASS — all 26/26 T & C oracle rows within `5e-7`, `#7191` 3-row table exact to 4 decimals, `asymmetric-FR` distinct 6-decimal centres verified, 8x1024 capacity without truncation, live 2x3 literal file-identity order + `{out}` new/existing + exact live-vs-readback summary equality, 28 pre-spawn CLI refusals (exit 2, 0 spawns, 0 copies, untouched output & raw), and 35 corrupt/mismatched raw refusals (exit 1).
- `asan-ubsan-noleak-self-test.log`: `clang -O1 -g -fsanitize=address,undefined -fno-omit-frame-pointer` full `--self-test` PASS with `ASAN_OPTIONS=detect_leaks=0:halt_on_error=1 UBSAN_OPTIONS=print_stacktrace=1:halt_on_error=1` (`detect_leaks=0` because untouched `bench_line.c` self-test spawns child `wf_bench --line serve` processes that do not free arena strings on exit).
- `cli-refusals-and-corrupt.log` & `cli-san-refusals-and-corrupt.log`: direct CLI verification under both normal `-O2` and ASan+UBSan+LSan (`detect_leaks=1:halt_on_error=1`) binaries — all-plain swapped names, repeated name, right labels with mismatched `A1!=A2` and `B1!=B2`, trailing `:::`, overflowing `--reps` (all exit 2, 0 spawns, 0 copies, untouched pre-existing output and raw sentinel); live run vs `--read-raw` exact 6-decimal summary match; 12 corrupt raw-file CLI cases including mislabeled header with matching `label=`/`prev=`, non-newline-terminated footer, embedded NUL + hidden extra bytes in sample and footer, short cycle-enabled `first`/`sample` rows, missing `order=initial` on `first`, missing final round, single-order round, missing/duplicate/misplaced samples (all exit 1, 0 sanitizer/leak errors).
- `clang-analyze.log`: 0 warnings in changed/added code (6 pre-existing warnings in untouched lines).
- GCC C17 build (`cc -std=c17 -O0 -Wno-format-truncation`): exit 0, 0 warnings.
- `consumers.log`: `queue-facts --self-test .` (469 checks, 0 failures; compiles with `#include "../dev/bench.c"`), `queue-plan --self-test` (3417 checks, 0 failures), `bench-run-fixtures` (71+4 checks, 0 failed), `changes --self-test` (1104 checks, 0 failures), `wf_opt_bench --self-test` (PASS 8/8).
- `repo-checks.log`: `single_return` (0), `style self-test` (18/18), `style check` (0 failures), `inventory check` (192 entries, 0 problems), `source-checks` (51 checks passed), `guide-size` (`wavefront-timing.md` 58,148/60,000 bytes; `wavefront.md` untouched at 59,928/60,000 bytes), `git diff --check` clean, `queue-conflicts --local` clean, `dco audit` (7/7 signed).
- `selector-and-queue-facts.log`: `changes --event pull_request` (`code=true`, `measure=,wavefront,`), `queue-facts changed origin/main HEAD` (`none of its 3 files is a source of a timed program`).
- `check-builds.log`: `./build/wf_bench --check-builds` with pinned toolchain PASS — `wf_bench --check-builds: --sweep and --linker can build afef6d4ac beside 1 old revision` (selected by `.github/workflows/comparison-builds.yml` for `bench*.c`; all 6 placement checks and driver mode checks passed).
