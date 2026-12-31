# buster#7192 pre-review verification (`wf_bench --sweep` alternating sets)

Pre-review verification and archived-sweep CLI replay evidence for
[buster14a/buster#7192](https://github.com/buster14a/buster/issues/7192)
(`wf_bench --sweep`: run odd-numbered sets in reversed arm order).

- **Repository:** `buster14a/buster`
- **Branch:** `neon/astra-7187-7192`
- **Base (`origin/main`):** `2e171310fce52cd0307a8fbc513c6270e79eb66e`
- **Head:** `5a21371663afa2de41778c07aefed579af00e085`
- **Host:** `minipc` (pre-review correctness, replay, policy and sanitizer checks only; **no 9700X timing run yet** — Done when 4 waits for independent review and explicit go-ahead)

## Summary of checks

| Check | Exit | Log |
| --- | ---: | --- |
| `wf_bench --self-test` (`clang -O2 -Wall -Wextra -Werror`) | 0 | `logs/wf-bench-self-test.log` |
| `wf_bench --self-test` (`cc -std=c17 -O0 -Wno-format-truncation`) | 0 | `logs/wf-bench-cc-self-test.log` |
| `wf_bench --self-test` (ASan+UBSan, `detect_leaks=0`) | 0 | `logs/asan-ubsan-head-noleak.log` |
| `wf_bench --self-test` (ASan+LSan default, base `2e171310fc` vs head `5a21371663`) | 1 / 1 | `logs/asan-lsan-base.log`, `logs/asan-lsan-head.log` (known pre-existing `wfb_text` leaks on both base and head) |
| `queue-facts --self-test .` (469 checks) | 0 | `logs/queue-facts-self-test.log` |
| `queue-facts --self-test .` (ASan+UBSan, `detect_leaks=0`, 469 checks) | 0 | `logs/queue-facts-asan-noleak.log` |
| `queue-plan --self-test src/tests/tools/ci/queue-plan` (3,417 checks) | 0 | `logs/queue-plan-self-test.log` |
| `receipt --self-test` (139 records) | 0 | `logs/receipt-self-test.log` |
| `changes --self-test` (1,104 checks) | 0 | `logs/changes-self-test.log` |
| `src/tests/tools/ci/bench-run.c` fixture | 0 | `logs/bench-run-test.log` |
| `wf_bench --check-builds` (`5a2137166` beside `98cfd653df`) | 0 | `logs/check-builds.log` |
| Archived sweep CLI replays (`old` vs `new` `wf_bench --sweep report` + `cmp` vs archived `report.md`) | 0 | `logs/replay-archived.log` |
| Updated-order CLI report: ordinary PR speed evidence vs mixed `sweep-v2` zero evidence | 0 | `logs/updated-order-evidence.log` |
| `style self-test` + `style check` | 0 | `logs/style-self-test.log`, `logs/style-check.log` |
| `single_return check` + `source-checks` | 0 | `logs/single-return-check.log`, `logs/source-checks.log` |
| `inventory check` (192 entries, 393 ways) | 0 | `logs/inventory-check.log` |
| `queue-conflicts --local` | 0 | `logs/queue-conflicts-local.log` |
| `dco status` + `dco audit --base origin/main --head HEAD` (4/4 signed) | 0 | `logs/dco-status.log`, `logs/dco-audit.log` |
| `git diff --check`, `git status`, `docs/commands/wavefront*.md` <= 60,000 B | 0 | `logs/git-diff-check.log`, `logs/git-status.log`, `logs/doc-sizes.log` |

## Archived sweep CLI replays (`cmp` exit 0 on all 4)

- `2c07091b7d`: `docs/measurements/wf-bench-two-program-sweep-7190-2026-12-31/sweep-cc-vs-opt0` (mixed `#7190` `sweep-v2` diagnostic, 32 raw files including 16 four-set retests, 2,381 B, SHA-256 `570118135e11d6613024cf0f435277641acb316fc6067673bb32ca8ab909b365`)
- `3949b14557`: `docs/measurements/wavefront-calls-later-names-6492-6489-6172-2026-12-30/7175-ac52e07e3a/cc` (ordinary PR sweep, 67 raw files: 55 early stops across 13..23 rounds + 3 four-set retests, 4,678 B, SHA-256 `84b74f6690301ef2c40de95f04a758994fe9c45f5af23a90bebd293692a49720`)
- `3949b14557`: `.../7175-ac52e07e3a/opt` (ordinary `buster-opt -O2` PR sweep, 66 raw files: 59 early stops + 2 four-set retests, 4,691 B, SHA-256 `8a422e9b9cc595807adf50cd1952eb48d9bc503683550eb30991fc080c6d0b32`)
- `3949b14557`: `.../7175-ac52e07e3a/cxx` (ordinary `buster-cxx` PR sweep, 8 raw files: 8 early stops, 2,299 B, SHA-256 `8fb18a506e0c8fa7ea4ffe74c83447ae4ad85135e45c595c83bfe07e6b15e415`)

## Post-review 9700X validation status

Not run yet. Per issue #7192 Done when 4, the two 9700X validation sweeps (unchanged program against itself within 1% everywhere, plus a calibrated-delay head reading that delay) wait for independent review and explicit go-ahead.
