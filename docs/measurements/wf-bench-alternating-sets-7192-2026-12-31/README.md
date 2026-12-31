# buster#7192 verification and fault-injection record (`wf_bench --sweep` alternating sets)

Pre-timing verification, review round 1 fault injections (pre-edit and post-edit), targeted LSan/ASan/UBSan checks, and archived-sweep CLI replay evidence for
[buster14a/buster#7192](https://github.com/buster14a/buster/issues/7192)
(`wf_bench --sweep`: alternate odd sets and validate order receipts).

- **Repository:** `buster14a/buster`
- **Branch:** `neon/astra-7187-7192`
- **Merge base:** `2e171310fce52cd0307a8fbc513c6270e79eb66e`
- **Latest `origin/main` at check time:** `9459439deaad18ab904ef396ead54a6827fd42f2`
- **Round 1 pre-edit head (fault injections A, B, C):** `5a21371663afa2de41778c07aefed579af00e085`
- **Round 1 post-edit head (post-edit faults A, B, C and `--check-builds`):** `2909164703a56a531fe59645d02ff6c5ba1ca70b`
- **Final head (Round 2 fixes):** `8e96a9df2db71c3b0e950b32b606632913023cd5`
- **Host:** `minipc` (correctness, fault injections, replays, policy and sanitizer checks only; **no 9700X timing run yet** — Done when 4 waits for independent review clearance and explicit go-ahead)

## Fault injections (A, B, C — exact transcripts from previous heads `5a21371663` and `2909164703`)

No fault variants exist on the pushed branch. Pre-edit transcripts (`faults-pre/`) belong to `5a21371663afa2de41778c07aefed579af00e085`; post-edit transcripts (`faults-post/`) belong to `2909164703a56a531fe59645d02ff6c5ba1ca70b` (not re-run on `8e96a9df2d`, whose Round 2 changes only fixed Fault B comments, bounded `wfs_read` counters/`copies`, freed temporary `wfs_settings`/`wfs_corpora` strings, and clarified `wavefront-timing.md`).

| Fault | Pre-edit (`5a21371663`) | Post-edit (`2909164703`) | Evidence |
| --- | --- | --- | --- |
| **A:** live `wfb_pair_main` leaves set 3 fixed on 4-set retest (set 1 still alternating) | `compile=0`, `self-test=1` (caught by 4-set live inode schedule check) | `compile=0`, `self-test=1` (caught by 4-set live inode schedule check) | `faults-pre/fault-A.*`, `faults-post/fault-A.*` |
| **B:** `wfs_pair_clear` stores second repeats by physical quartet place instead of logical arm | `compile=0`, `self-test=1` overall (caught by `q>=1.008` rows + bounds); **demonstrated that on the four `q=1.0060` rows, all four stop/refuse decisions stayed unchanged (`PASS_INVARIANT`) even though the mutant numerical ratios were wrong** (`0.996512` on rows 0–2 and `1.003500` on row 3, vs true `1.006000` — all `< 1.0075`) | `compile=0`, `self-test=1`, caught by **both** `q>=1.008` rows and independent `#7192 genuine early-stop single-slot/asymmetric checks (q=1.0060): FAIL` (asymmetric `[1,1.016,1,1]` reads mutant `1.008000` wrongly refusing vs true `1.006000` allow; flat `q=1.0060` + `+0.7M` ns on odd head slots `9`/`15` puts one main pair and one head pair on each physical side — `401.2M` ns per side before `+0.7M` — so mutant reads `401.2M/401.9M = 0.998258` wrongly allowing vs true `403.1M/400.0M = 1.007750` refuse; odd main slots `11`/`13` read true `402.4M/400.7M = 1.004243` allow vs mutant `401.9M/401.2M = 1.001745` also allow, contrasting true odd-head vs odd-main verdicts) | `faults-pre/fault-B.*`, `faults-pre/fault-B-q10060-demo.log`, `faults-post/fault-B.*` |
| **C:** remove only `wfs_print` mixed-retest order refusal (keep mixed first-pass refusal) | `compile=0`, `self-test=1` (caught by mixed-retest fixture) | `compile=0`, `self-test=1` (caught by mixed-retest fixture) | `faults-pre/fault-C.*`, `faults-post/fault-C.*` |

## Final affected checks on `8e96a9df2db71c3b0e950b32b606632913023cd5`

| Check | Exit | Log |
| --- | ---: | --- |
| `wf_bench --self-test` (`clang -std=c17 -O2 -Wall -Wextra -Werror`) | 0 | `logs/wf-bench-self-test.log` |
| `wf_bench --self-test` (`cc -std=c17 -O0 -Wall -Wextra -Werror -Wno-format-truncation`) | 0 | `logs/wf-bench-cc-self-test.log` |
| Direct CLI `--sweep-receipt` (legacy fixed / alt / bad `order=fixed` / `--sweep time` untagged) | 0 / 0 / 2 / 2 | `logs/cli-receipt-check.log` |
| `wf_bench --self-test` (ASan+UBSan, `detect_leaks=0`, including 38 warmup/predecessor/surplus/numeric-overflow/invalid-copies/overlong cases) | 0 | `logs/asan-ubsan-head-noleak.log` |
| Targeted LSan+ASan+UBSan (`detect_leaks=1`) of pure `#7192` production code | 0 (0 B leaked) | `logs/targeted-lsan-pure-7192.log` |
| Targeted LSan+ASan+UBSan (`detect_leaks=1`) of full `#7192` fixtures (`wfs_test_alt_table` + `wfs_test_alt_refusals`) | 0 (0 B leaked) | `logs/targeted-lsan-fixtures-7192.log` |
| Full `wf_bench --self-test` default LSan (`detect_leaks=1`), unchanged base `2e171310fc` vs head `8e96a9df2d` (unsuppressed pre-existing base `wfb_text`/`realpath` leaks) | 1 / 1 (base: 455,851 B / 11,574 allocs -> head: 252,654 B / 4,835 allocs) | `logs/asan-lsan-base.log`, `logs/asan-lsan-head.log` |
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

## Previous-head check not rerun on `8e96a9df2d`

- `wf_bench --check-builds` (`2909164703a56a531fe59645d02ff6c5ba1ca70b` beside `98cfd653df`, exit 0): preserved at `logs/check-builds-2909164703.log` (belongs to previous head `2909164703`; build mechanics did not change in `b95e444d28` or `8e96a9df2d`, and Round 2 limited reruns to affected checks).
- Full `wf_gates`: not run (compiler and compiler tests were untouched).

## Post-review 9700X validation status

Not run yet. Per issue #7192 Done when 4, the two 9700X validation sweeps (unchanged self-comparison and disposable 200 us delay verification) wait for independent review clearance and explicit go-ahead.
