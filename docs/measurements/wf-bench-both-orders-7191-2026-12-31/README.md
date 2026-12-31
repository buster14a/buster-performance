# `wf_bench --pair --both-orders` verification and fault-injection record (`buster#7191`)

Verification logs and pre-fix / post-fix independent mutation-testing evidence for
[buster14a/buster#7191](https://github.com/buster14a/buster/issues/7191) on branch `neon/astra-7187-7191`.

- **Merge base:** `fa5cb26a998d27c72ec11fb10936f587dca1f214`
- **Round 1 pre-fix head:** `e8e4a96a253a05c609df4c143b3b0d6b8363e917`
- **Round 1 / Round 2 pre-fix head:** `afef6d4ac8ea699b5028106c293e834e01ed3589`
- **Final reviewed head:** `7a855b03363622e9d1cc7b4f970280d68554e032` (PR [buster14a/buster#7208](https://github.com/buster14a/buster/pull/7208), Dot REVIEW CLEAR)
- **Changed files in buster:** `src/buster/tools/dev/bench.c`, `docs/commands/wavefront-timing.md`, `docs/wavefront-debug-info.md`
- **9700X plain controls:** PASSED on attempt 1 for both `--out-state existing` and `--out-state new` (details below and under `controls-9700x/`; `#6915` and `#7195` remain on hold with no debug or sweep runs)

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

## Ryzen 7 9700X plain controls (`controls-9700x/`, post-review on `7a855b03363622e9d1cc7b4f970280d68554e032`)

Plain `buster-cc` controls run on `benchpress` (AMD Ryzen 7 9700X, `Linux benchpress 6.18.50-2-lts #1 SMP PREEMPT_DYNAMIC Tue, 08 Sep 2026 10:48:06 +0000 x86_64 GNU/Linux`, CPU 2 pinned, CPU 10 offline: `no SMT sibling online`). All four canonical arms (`A1`, `B1`, `B2`, `A2`) execute the exact same plain `buster-cc` command with `-o '{out}'` on the pinned cold SQLite amalgamation (`sqlite3.c`, `9,507,037` bytes, corpus hash `14a3058d7a4e2831`). Each output state ran in its own short `exclusive.sh` hold (`EXCLUSIVE_OWNER=neon-7191`, `EXCLUSIVE_LINK=https://github.com/buster14a/buster/pull/7208`), with `--copies 8 --repeat 2 --reps 25 --core-cycles`. Both states passed all control criteria on attempt 1 (zero failed attempts; passing states were not repeated).

### Build, input, and raw hashes (`controls-9700x/manifest.txt`, `controls-9700x/raw-sha256sums.txt`)

- **Compiler:** pinned upstream `clang version 23.1.4 (https://github.com/llvm/llvm-project 7a941dfb2877a0b8cf30323fefa85ad019e0b0f5)`, Release + `BUSTER_HOST_ARCH=znver5` + `src/buster/app/drivers.flags` (`buster-cc` static binary).
- **`buster-cc` SHA-256:** `d4c702f61696a766035c900e4a25f020ec67f9bc8dcffc7a376315e5bf5bffc2`
- **`wf_bench` SHA-256:** `589c8adfdeab0969520b3c01e3d48a39eac73b55b27c99fa954fc4ef2dcf5f52`
- **`sqlite3.c` SHA-256:** `0a409f1633283fa31a9126b11fbfd64a1991c5d30defad07e5745d4667f5e23d` (`9,507,037` bytes; `sqlite3.h` `9e69a1353a4288450b0d5239ede11fc7f1f4c8e5eb07491fc8317eacb5b7de7e`; `sqlite3ext.h` `ac9645e5c9ff0cf176efdd6e75cb5e98f46295d38e02db5c4d208826a39ab4be`; corpus hash `14a3058d7a4e2831`)
- **`control-existing-try1.raw` SHA-256:** `e0069cd4ed8f5950e956a25ee6f66de3e1cd59ab49cdbb0475ee841d98a53f02` (`627,577` bytes)
- **`control-new-try1.raw` SHA-256:** `8c5d93e28dc2c5b4daf641a823b5c9d92e18c2a0742392a74bec7b24e40ce237` (`627,578` bytes)

### Hold metadata, isolation, and counts

| State / attempt | UTC window (duration) | `HOLD_EXIT` / `wf_bench_exit` | Lock output | Sibling line | Loadavg (before -> after) | Raw counts | Live vs local `--read-raw` |
| --- | --- | --- | --- | --- | --- | --- | --- |
| `existing/try1` | `2026-12-31T15:47:14Z` – `15:47:43Z` (~29 s) | `0` / `0` | immediate lock, 0 warnings (`control-existing-try1.lock.log`) | `no SMT sibling online` | `0.00` -> `0.39` (idle `ps` before & after) | `1` header, `32` `first`, `128` `warmup`, `3200` `sample` (`1600` `self` + `1600` `other`), `1` footer | exact byte-for-byte match (`controls-9700x/replay-diff.log`) |
| `new/try1` | `2026-12-31T15:48:12Z` – `15:48:42Z` (~30 s) | `0` / `0` | immediate lock, 0 warnings (`control-new-try1.lock.log`) | `no SMT sibling online` | `0.33` -> `0.59` (idle `ps` before & after) | `1` header, `32` `first`, `128` `warmup`, `3200` `sample` (`1600` `self` + `1600` `other`), `1` footer | exact byte-for-byte match (`controls-9700x/replay-diff.log`) |

### Exact intervals (6-decimal `wf_bench` output and 12-decimal full IEEE-754 double)

Criterion: every interval must contain `1.000000` (`lo <= 1.0 <= hi`) and stay within `0.005` on each side of its estimate (`ratio - lo <= 0.005` and `hi - ratio <= 0.005`) at full double precision (`controls-9700x/verify_control.py`, `*.precision.log`).

| State / attempt | Metric | Interval | `wf_bench` 6-decimal | Full double (12-decimal) | `ratio - lo` | `hi - ratio` | Result |
| --- | --- | --- | --- | --- | --- | --- | --- |
| `existing/try1` | `time` | `between-files` (`n=8, df=7`) | `0.999789 [0.997595, 1.001989]` | `0.999789456620 [0.997594599950, 1.001989142301]` | `0.002194856670` | `0.002199685681` | PASS |
| `existing/try1` | `time` | `between-rounds` (`R=25, k=5, df=14`) | `0.999943 [0.999765, 1.000122]` | `0.999943454251 [0.999764655505, 1.000122284974]` | `0.000178798746` | `0.000178830723` | PASS |
| `existing/try1` | `cycles` | `between-files` (`n=8, df=7`) | `0.999759 [0.997564, 1.001960]` | `0.999759315960 [0.997563557112, 1.001959907940]` | `0.002195758848` | `0.002200591980` | PASS |
| `existing/try1` | `cycles` | `between-rounds` (`R=25, k=5, df=14`) | `0.999934 [0.999743, 1.000125]` | `0.999933945917 [0.999742977208, 1.000124951104]` | `0.000190968709` | `0.000191005187` | PASS |
| `new/try1` | `time` | `between-files` (`n=8, df=7`) | `1.000189 [0.998151, 1.002231]` | `1.000189061497 [0.998151459689, 1.002230822816]` | `0.002037601809` | `0.002041761319` | PASS |
| `new/try1` | `time` | `between-rounds` (`R=25, k=5, df=14`) | `1.000371 [0.999824, 1.000919]` | `1.000371351169 [0.999823716892, 1.000919285402]` | `0.000547634277` | `0.000547934233` | PASS |
| `new/try1` | `cycles` | `between-files` (`n=8, df=7`) | `1.000156 [0.998117, 1.002198]` | `1.000155518358 [0.998116776486, 1.002198424540]` | `0.002038741871` | `0.002042906182` | PASS |
| `new/try1` | `cycles` | `between-rounds` (`R=25, k=5, df=14`) | `1.000362 [0.999791, 1.000934]` | `1.000362389940 [0.999791289460, 1.000933816644]` | `0.000571100480` | `0.000571426704` | PASS |

- **Size policy:** both raw files (`627,577` and `627,578` bytes uncompressed) are under `buster-performance`'s `1,000,000`-byte per-file limit, and the entire record directory is under `1.5 MB` (`50 MB` limit), verified with `.github/scripts/check-sizes.sh`.
- **Pinned input verification (`controls-9700x/corpora-check.log`):** local untimed `wf_bench --corpora check` with `bench_corpora.c`'s environment variables (`BUSTER_WAVEFRONT_CORPUS`, `BUSTER_WAVEFRONT_LUA`, `BUSTER_WAVEFRONT_CTEST`, `BUSTER_WAVEFRONT_RAD`) exits `0` across all 8 pinned corpora (`sqlite3` hash `14a3058d7a4e2831`, `9,507,037` bytes, flags `-w -c -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION -I@corpus/sqlite`), and `sqlite3.c` / `sqlite3.h` / `sqlite3ext.h` SHA-256 hashes match `manifest.txt` bit-for-bit. `commands.txt` separates the sanitized verbatim recorded invocations (Part A) from a clean reconstructed standalone recipe (Part B).
- **Files under `controls-9700x/`:** `commands.txt`, `corpora-check.log`, `manifest.txt`, `raw-sha256sums.txt`, `replay-diff.log`, `verify_control.py`, and for each of `control-existing-try1` and `control-new-try1`: `.raw`, `.stdout.log`, `.stderr.log`, `.meta.log`, `.lock.log`, `.replay.log`, `.precision.log`.
