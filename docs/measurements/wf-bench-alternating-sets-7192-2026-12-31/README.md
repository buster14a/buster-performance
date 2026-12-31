# buster#7192 verification and fault-injection record (`wf_bench --sweep` alternating sets)

Pre-timing verification, review round 1 fault injections (pre-edit and post-edit), targeted LSan/ASan/UBSan checks, and archived-sweep CLI replay evidence for
[buster14a/buster#7192](https://github.com/buster14a/buster/issues/7192)
(`wf_bench --sweep`: alternate odd sets and validate order receipts).

- **Repository:** `buster14a/buster`
- **Branch:** `neon/astra-7187-7192`
- **Merge base:** `2e171310fce52cd0307a8fbc513c6270e79eb66e`
- **Latest `origin/main` at check time:** `9459439deaad18ab904ef396ead54a6827fd42f2`
- **Round 1 pre-edit head (fault injections A, B, C):** `5a21371663afa2de41778c07aefed579af00e085`
- **Final reviewed head:** `2909164703a56a531fe59645d02ff6c5ba1ca70b`
- **Host:** `minipc` (correctness, fault injections, replays, policy and sanitizer checks only; **no 9700X timing run yet** — Done when 4 waits for independent review clearance and explicit go-ahead)

## Fault injections (A, B, C)

| Fault | Pre-edit (`5a21371663`) | Post-edit (`2909164703a56a531fe59645d02ff6c5ba1ca70b`) | Evidence |
| --- | --- | --- | --- |
| **A:** live `wfb_pair_main` leaves set 3 fixed on 4-set retest (set 1 still alternating) | `compile=0`, `self-test=1` (caught by 4-set live inode schedule check) | `compile=0`, `self-test=1` (caught by 4-set live inode schedule check) | `faults-pre/fault-A.*`, `faults-post/fault-A.*` |
| **B:** `wfs_pair_clear` stores second repeats by physical quartet place instead of logical arm | `compile=0`, `self-test=1` overall (caught by `q>=1.008` rows + bounds); **demonstrated `q=1.0060` 4-row block alone was numerically invariant (`PASS_INVARIANT`)** because `(q+1)` cancelled out | `compile=0`, `self-test=1`, caught by **both** `q>=1.008` rows and new independent `#7192 genuine early-stop single-slot/asymmetric checks (q=1.0060): FAIL` | `faults-pre/fault-B.*`, `faults-pre/fault-B-q10060-demo.log`, `faults-post/fault-B.*` |
| **C:** remove only `wfs_print`'s mixed-retest order refusal (keep mixed first-pass refusal) | `compile=0`, `self-test=1` (caught by mixed-retest fixture) | `compile=0`, `self-test=1` (caught by mixed-retest fixture) | `faults-pre/fault-C.*`, `faults-post/fault-C.*` |

## Final checks on `2909164703a56a531fe59645d02ff6c5ba1ca70b`

| Check | Exit | Log |
| --- | ---: | --- |
| `wf_bench --self-test` (`clang -O2 -Wall -Wextra -Werror`) | 0 | `logs/wf-bench-self-test.log` |
| `wf_bench --self-test` (`cc -std=c17 -O0 -Wno-format-truncation`) | 0 | `logs/wf-bench-cc-self-test.log` |
| Direct CLI `--sweep-receipt` (legacy fixed / alt / bad order=fixed / `--sweep time` untagged) | 0 / 0 / 2 / 2 | `logs/cli-receipt-check.log` |
| `wf_bench --self-test` (ASan+UBSan, `detect_leaks=0`, including 23 numeric overflow/wrap/INT_MIN/overlong cases) | 0 | `logs/asan-ubsan-head-noleak.log` |
| Targeted LSan+ASan+UBSan (`detect_leaks=1`) of pure `#7192` production code | 0 (0 B leaked) | `logs/targeted-lsan-pure-7192.log` |
| Targeted LSan+ASan+UBSan (`detect_leaks=1`) of `wfs_test_alt_table` + `wfs_test_alt_refusals` | 1 (484 B / 9 allocs from untouched base `wfs_settings`/`wfs_corpora`; 0 B from `#7192`) | `logs/targeted-lsan-fixtures-7192.log` |
| Full `wf_bench --self-test` default LSan (`detect_leaks=1`), base `2e171310fc` vs head `2909164703a56a531fe59645d02ff6c5ba1ca70b` | 1 / 1 (base: 462,883 B / 11,956 allocs -> head: 251,531 B / 4,738 allocs, -45.7% bytes / -60.4% allocs) | `logs/asan-lsan-base.log`, `logs/asan-lsan-head.log` |
| `queue-facts --self-test .` (469 checks; normal & ASan+UBSan `detect_leaks=0`) | 0 / 0 | `logs/queue-facts-self-test.log`, `logs/queue-facts-asan-noleak.log` |
| `queue-plan --self-test src/tests/tools/ci/queue-plan` (3,417 checks) | 0 | `logs/queue-plan-self-test.log` |
| `receipt --self-test` (139 records) | 0 | `logs/receipt-self-test.log` |
| `changes --self-test` (1,104 checks) | 0 | `logs/changes-self-test.log` |
| `src/tests/tools/ci/bench-run.c` fixture | 0 | `logs/bench-run-test.log` |
| `wf_bench --check-builds` (`2909164703a56a531fe59645d02ff6c5ba1ca70b` beside `98cfd653df`) | 0 | `logs/check-builds.log` |
| Archived sweep CLI replays (4/4 byte-identical via `cmp` & SHA-256: `7190-mixed-v2`, `7175-cc`, `7175-opt`, `7175-cxx`) | 0 | `logs/replay-archived.log` |
| Updated-order CLI report: ordinary PR speed evidence vs mixed `sweep-v2` zero evidence | 0 | `logs/updated-order-evidence.log` |
| `style self-test` + `style check` | 0 / 0 | `logs/style-self-test.log`, `logs/style-check.log` |
| `single_return check` + `source-checks` | 0 / 0 | `logs/single-return-check.log`, `logs/source-checks.log` |
| `inventory check` (192 entries, 393 ways) | 0 | `logs/inventory-check.log` |
| `queue-conflicts --local` | 0 | `logs/queue-conflicts-local.log` |
| `dco status` + `dco audit --base origin/main --head HEAD` (7/7 signed) | 0 / 0 | `logs/dco-status.log`, `logs/dco-audit.log` |
| `git diff --check`, `git status`, `docs/commands/wavefront*.md` <= 60,000 B (`wavefront-timing.md` = 59,730 B) | 0 | `logs/git-diff-check.log`, `logs/git-status.log`, `logs/doc-sizes.log` |

## Post-review 9700X validation status

Not run yet. Per issue #7192 Done when 4, the two 9700X validation sweeps wait for independent review clearance and explicit go-ahead.
