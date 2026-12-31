# buster#7192 verification, fault-injection and 9700X harness validation record (`wf_bench --sweep` alternating sets)

Pre-timing verification, review round 1 fault injections (pre-edit and post-edit), targeted LSan/ASan/UBSan checks, archived-sweep CLI replays, and post-review Ryzen 7 9700X harness validation sweeps for
[buster14a/buster#7192](https://github.com/buster14a/buster/issues/7192) / [PR #7209](https://github.com/buster14a/buster/pull/7209)
(`wf_bench --sweep`: alternate odd sets and validate order receipts).

> **Timing tool validation only — no compiler performance claim and no PR speed evidence.**
> Both 9700X sweeps below validate the `wf_bench --sweep` harness itself after Dot's `REVIEW CLEAR` on `8e96a9df2db71c3b0e950b32b606632913023cd5` (PR #7209 comment `8262278038`). Even though raw `report.md` from the ordinary `--sweep report` code path prints `evidence` lines, **neither sweep is PR or queue speed evidence**. Validation 2 (`injected/`) uses artificial test binaries with a disposable 200,000 ns entry delay object linked only onto disposable head copies (zero edits to `buster`, compiler source, or compiler objects).

- **Repository:** `buster14a/buster`
- **Branch:** `neon/astra-7187-7192`
- **Merge base:** `2e171310fce52cd0307a8fbc513c6270e79eb66e`
- **Latest `origin/main` at check time:** `9459439deaad18ab904ef396ead54a6827fd42f2`
- **Round 1 pre-edit head (fault injections A, B, C):** `5a21371663afa2de41778c07aefed579af00e085`
- **Round 1 post-edit head (post-edit faults A, B, C and `--check-builds`):** `2909164703a56a531fe59645d02ff6c5ba1ca70b`
- **Reviewed & validated head:** `8e96a9df2db71c3b0e950b32b606632913023cd5`
- **Toolchain:** upstream Clang 23.1.4 (`7a941dfb2877a0b8cf30323fefa85ad019e0b0f5`), Zen 5 Release
- **`wf_bench` binary SHA-256 (built from `8e96a9df2d` with Clang 23.1.4):** `f7a0d98edc2aff4a8a0e89edd5bf7d99e9c22711f7ee3635fb958263613583ef`

## Post-review 9700X harness validations (Done when 4 — validation only)

Both sweeps ran on `benchpress` (AMD Ryzen 7 9700X 8-Core Processor) via standard `wf_bench --sweep --clocks send`, pinned to CPU 2, standard comparison line (CI first), `exclusive.sh`, `BUSTER_SWEEP_LOCK` unset, on pinned `sqlite3,shell` across the 8 standard pads (`p0`, `p528`, `p1056`, `p1584`, `p2112`, `p2640`, `p3168`, `p3696`).

### Validation 1: A/A control (`control/`, manifest `f49c63c17c31a4e4`)

- **Validation only (not PR speed evidence).** Exact merge base `2e171310fc` vs reviewed head `8e96a9df2d` with zero compiler diff; all 8 `base/p*/buster-cc` and `head/p*/buster-cc` binaries verified **byte-for-byte identical** via `cmp` and `sha256sum` before sending (`control/byte-identical-check.log`), and `--check-placements` passed (`7/7` symbols distinct across 8 pads and equal between sides).
- **Execution:** 1 clean hold of `27.55 s` (`27.37 s` timing 16 cells, `0.18 s` manifest verify; `exclusive.sh` quiet settle `0.88 s`, `0.00` busy CPUs; no SMT sibling online). `wf_bench --sweep report` exited **`0`**. All 16 raw receipts carry `order=alternating-sets` (`rounds=15..21`), zero retests required.
- **Results (all 16/16 cells within `[0.9986, 1.0065]`, well inside `[0.99, 1.01]`):**

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 1.0006 (15) | 1.0065 (21) | 0.9992 (15) | 1.0001 (15) | 1.0012 (15) | 0.9991 (15) | 1.0045 (15) | 1.0040 (15) | **1.0019** | 1.0065 | 0.9988 | 2.10% |
| shell | 0.9997 (17) | 0.9992 (17) | 0.9994 (17) | 0.9992 (17) | 1.0022 (17) | 1.0002 (15) | 1.0032 (17) | 0.9986 (17) | **1.0002** | 1.0032 | 0.9998 | 0.75% |

- Mean observed delta `((H + H') - (M + M')) / (2 * copies)`: `sqlite3` `+16,454.8 ns` (range `[-8,017.8, +56,395.2] ns`, mean `A = 8,721,094.8 ns`); `shell` `+653.1 ns` (range `[-4,570.8, +10,128.8] ns`, mean `A = 3,177,498.7 ns`).
- Artifacts: `control/report.md`, `control/manifest`, `control/revisions`, `control/owner`, `control/placements.log`, `control/byte-identical-check.log`, `control/clocks.tsv`, `control/line.log`, `control/commands-and-statuses.log`, `control/results/machine`, `control/results/run.log`, and all 16 `control/results/raw/*.raw`.

### Validation 2: Calibrated synthetic +200,000 ns head delay (`injected/`, manifest `5cbbd818f13104d6`, pre-injection `manifest.orig` `f49c63c17c31a4e4`)

- **Artificial test data / validation only — never PR or queue evidence.** Built in a separate disposable directory from exact untouched `buster-cc.o` and `buster-cc-pad.o` objects (each verified to relink byte-identically to unmodified `base/p*/buster-cc`), appending only disposable `wf_delay.o` (`wf_delay.S`, SHA-256 `879b291c4dbb7d3b075cb194d44f535093f8afb254498ba54282667fb4c41304`) and `-Wl,-e,wf_delay_start` on head copies. `wf_delay_start` lives in `.text.wf_delay_start` (placed after all `cc.order` functions; `+128 B` inside the existing last `R E` page, zero `.data`/`.rodata`/`.bss`, zero destructors or exit wrappers), spins once at process entry on raw Linux `SYS_clock_gettime(228, CLOCK_MONOTONIC_RAW=4)` until `t0 + 200,000 ns`, restores all saved registers and `%rsp`, and tail-jumps to `wf_cc_start`.
- **Pre-send proofs (`injected/`):**
  - Static ELF (`static-elf-check.log`): all 8 pads have `base_entry == wf_cc_start` (`wf_delay_start` absent) and `head_entry == wf_delay_start` with `wf_cc_start` at the exact same address; `readelf -l` differs only in entry point and `+128 B` `R E` segment size.
  - Placements (`placements.log`): `--check-placements` passed (`7/7` hot symbols distinct across 8 pads and identical addresses between `base` and delayed `head` at every pad).
  - Non-timed `minipc` invocation trace (`strace-probe-full.log`, `strace-probe-summary.log`): `base/p0/buster-cc` made `0` `clock_gettime(CLOCK_MONOTONIC_RAW)` calls; delayed `head/p0/buster-cc` executed `1` entry spin loop (penultimate stamp `+184,584 ns`, final stamp `+200,013 ns`) followed by `exit_group(0)`.
  - Modes & output equivalence (`mode-and-output-check.log`, full commands and initial errors in `commands-and-statuses.log` and `relink-and-manifest-recipe.md`): all 8 copied delayed heads passed `buster-cc` mode checks (`-O0 == -O2`, `wf_bench_plain` only); an initial wrong hardcoded path `/tmp/wf-inputs/corpus/sqlite3.c` failed (`EXIT: 1`, retained verbatim in `mode-and-output-check.log`), and corrected follow-up probes verified byte-identical `.o` outputs for `probe.o`, `/tmp/wf-inputs/corpus/sqlite/sqlite3.c`, `/tmp/wf-inputs/raddebugger/src/shell/shell.c`, and `/tmp/wf-inputs/corpus/sqlite/shell.c` (`EXIT: 0`).
- **Execution:** 2 clean holds (`94.19 s` timing 26 cells + `31.55 s` timing 6 cells; `exclusive.sh` quiet settle `0.80 s`, `0.03` busy CPUs; no SMT sibling online). `wf_bench --sweep report` exited **`1`** (expected intentional over-1% refusal). All 16 first-pass cells and all 16 4-set retest cells ran full 25 rounds (32 `order=alternating-sets` raw receipts, zero early stops).
- **Per-corpus calibration summary (full per-pad first-pass and retest table in `injected/calibration.txt`):**

| corpus | pass (copies) | mean `A` (ns) | mean observed `Δ` (ns) | `Δ` range across 8 pads (ns) | mean observed ratio | mean expected `1 + 200000/A` | ratio error | mean `main again` |
| --- | --- | ---: | ---: | --- | ---: | ---: | ---: | ---: |
| `sqlite3` | first-pass (`2`) | 8,726,446.1 | **+191,138.1** | `[+176,574.0, +224,711.5]` | `1.021905` | `1.022919` | `-0.001014` | `0.9992` |
| `sqlite3` | retest (`4`) | 8,732,117.6 | **+193,905.9** | `[+169,808.1, +219,696.0]` | `1.022210` | `1.022904` | `-0.000694` | `0.9996` |
| `shell` | first-pass (`2`) | 3,173,884.1 | **+204,348.0** | `[+197,162.0, +215,206.5]` | `1.064385` | `1.063014` | `+0.001370` | `1.0005` |
| `shell` | retest (`4`) | 3,181,036.0 | **+197,666.3** | `[+187,686.9, +202,949.2]` | `1.062139` | `1.062873` | `-0.000733` | `0.9997` |

- Artifacts: `injected/wf_delay.S`, `injected/delay-object.sha256`, `injected/relink-recipe.txt`, `injected/relink-and-manifest-recipe.md`, `injected/object-and-binary-hashes.log`, `injected/static-elf-check.log`, `injected/strace-probe-full.log`, `injected/strace-probe-summary.log`, `injected/mode-and-output-check.log`, `injected/placements.log`, `injected/manifest.orig`, `injected/manifest`, `injected/revisions`, `injected/owner`, `injected/report.md`, `injected/calibration.txt`, `injected/clocks.tsv`, `injected/line.log`, `injected/commands-and-statuses.log`, `injected/results/machine`, `injected/results/run.log`, and all 32 `injected/results/raw/*.raw`.

## Fault injections (A, B, C — exact transcripts from previous heads `5a21371663` and `2909164703`)

No fault variants exist on the pushed branch. Pre-edit transcripts (`faults-pre/`) belong to `5a21371663afa2de41778c07aefed579af00e085`; post-edit transcripts (`faults-post/`) belong to `2909164703a56a531fe59645d02ff6c5ba1ca70b`.

| Fault | Pre-edit (`5a21371663`) | Post-edit (`2909164703`) | Evidence |
| --- | --- | --- | --- |
| **A:** live `wfb_pair_main` leaves set 3 fixed on 4-set retest (set 1 still alternating) | `compile=0`, `self-test=1` (caught by 4-set live inode schedule check) | `compile=0`, `self-test=1` (caught by 4-set live inode schedule check) | `faults-pre/fault-A.*`, `faults-post/fault-A.*` |
| **B:** `wfs_pair_clear` stores second repeats by physical quartet place instead of logical arm | `compile=0`, `self-test=1` overall (caught by `q>=1.008` rows + bounds); **demonstrated that on the four `q=1.0060` rows, all four stop/refuse decisions stayed unchanged (`PASS_INVARIANT`) even though the mutant numerical ratios were wrong** (`0.996512` on rows 0–2 and `1.003500` on row 3, vs true `1.006000` — all `< 1.0075`) | `compile=0`, `self-test=1`, caught by **both** `q>=1.008` rows and independent `#7192 genuine early-stop single-slot/asymmetric checks (q=1.0060): FAIL` (asymmetric `[1,1.016,1,1]` reads mutant `1.008000` wrongly refusing vs true `1.006000` allow; flat `q=1.0060` + `+0.7M` ns on odd head slots `9`/`15` puts one main pair and one head pair on each physical side — `401.2M` ns per side before `+0.7M` — so mutant reads `401.2M/401.9M = 0.998258` wrongly allowing vs true `403.1M/400.0M = 1.007750` refuse; odd main slots `11`/`13` read true `402.4M/400.7M = 1.004243` allow vs mutant `401.9M/401.2M = 1.001745` also allow, contrasting true odd-head vs odd-main verdicts) | `faults-pre/fault-B.*`, `faults-pre/fault-B-q10060-demo.log`, `faults-post/fault-B.*` |
| **C:** remove only `wfs_print` mixed-retest order refusal (keep mixed first-pass refusal) | `compile=0`, `self-test=1` (caught by mixed-retest fixture) | `compile=0`, `self-test=1` (caught by mixed-retest fixture) | `faults-pre/fault-C.*`, `faults-post/fault-C.*` |

## Pre-timing affected checks on `8e96a9df2db71c3b0e950b32b606632913023cd5`

| Check | Exit | Log |
| --- | ---: | --- |
| `wf_bench --self-test` (`clang -std=c17 -O2 -Wall -Wextra -Werror`) | 0 | `logs/wf-bench-self-test.log` |
| `wf_bench --self-test` (`cc -std=c17 -O0 -Wall -Wextra -Werror -Wno-format-truncation`) | 0 | `logs/wf-bench-cc-self-test.log` |
| Direct CLI `--sweep-receipt` (legacy fixed / alt / bad `order=fixed` / `--sweep time` untagged) | 0 / 0 / 2 / 2 | `logs/cli-receipt-check.log` |
| `wf_bench --self-test` (ASan+UBSan, `detect_leaks=0`, including 38 warmup/predecessor/surplus/numeric-overflow/invalid-copies/overlong cases) | 0 | `logs/asan-ubsan-head-noleak.log` |
| Targeted LSan+ASan+UBSan (`detect_leaks=1`) of pure `#7192` production code | 0 (0 B leaked) | `logs/targeted-lsan-pure-7192.log` |
| Targeted LSan+ASan+UBSan (`detect_leaks=1`) of full `#7192` fixtures (`wfs_test_alt_table` + `wfs_test_alt_refusals`) | 0 (0 B leaked) | `logs/targeted-lsan-fixtures-7192.log` |
| Full `wf_bench --self-test` with `ASAN_OPTIONS=detect_leaks=1`, unchanged base `2e171310fc` vs head `8e96a9df2d` | 1 / 1 (both base and head failed `the line for the 9700X` parts 1–6, 10 and 11 because spawned `--line` helper subprocesses tripped LSan on pre-existing `bench_line.c`/`wfb_text` leaks, causing `--sweep` to stop before `--linker`/`--build-times`; parent totals: base 455,851 B / 11,574 allocs, head 252,654 B / 4,835 allocs) | `logs/asan-lsan-base.log`, `logs/asan-lsan-head.log` |
| `queue-facts --self-test .` (469 checks; normal & ASan+UBSan `detect_leaks=0`) | 0 / 0 | `logs/queue-facts-self-test.log`, `logs/queue-facts-asan-noleak.log` |
| `queue-plan --self-test src/tests/tools/ci/queue-plan` (3,417 checks) | 0 | `logs/queue-plan-self-test.log` |
| `receipt --self-test` (139 records) | 0 | `logs/receipt-self-test.log` |
| `changes --self-test` (1,104 checks) | 0 | `logs/changes-self-test.log` |
| `src/tests/tools/ci/bench-run.c` fixture (71 + 4 checks) | 0 | `logs/bench-run-test.log` |
| Archived sweep CLI replays (4/4 byte-identical via `cmp` & SHA-256: `7190-mixed-v2`, `7175-cc`, `7175-opt`, `7175-cxx`) | 0 | `logs/replay-archived.log` |
| Updated-order CLI report: ordinary PR speed evidence vs mixed `sweep-v2` zero evidence | 0 | `logs/updated-order-evidence.log` |
| `style self-test` + `style check` | 0 / 0 | `logs/style-self-test.log`, `logs/style-check.log` |
| `single_return check` + `source-checks` (51 checks) | 0 / 0 | `logs/single-return-check.log`, `logs/source-checks.log` |
| `inventory check` (192 entries, 393 ways) | 0 | `logs/inventory-check.log` |
| `queue-conflicts --local` (clean merge with `main` `9459439deaad`) | 0 | `logs/queue-conflicts-local.log` |
| `dco status` + `dco audit --base origin/main --head HEAD` (9/9 signed) | 0 / 0 | `logs/dco-status.log`, `logs/dco-audit.log` |
| `git diff --check`, `git status`, `docs/commands/wavefront*.md` <= 60,000 B (`wavefront-timing.md` = 59,814 B; `wavefront.md` untouched = 59,960 B) | 0 | `logs/git-diff-check.log`, `logs/git-status.log`, `logs/doc-sizes.log` |

## Previous-head checks not rerun on `8e96a9df2d`

- `wf_bench --check-builds` (`2909164703a56a531fe59645d02ff6c5ba1ca70b` beside `98cfd653df`, exit 0): preserved at `logs/check-builds-2909164703.log`.
- Full `wf_gates`: not run (compiler and compiler tests were untouched).
