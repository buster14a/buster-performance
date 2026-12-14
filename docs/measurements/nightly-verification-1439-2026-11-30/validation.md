# Validation record

This record separates local offline tests, hosted pull-request qualification and historical production replay. None of these tests is a fresh nightly hardware measurement. Production acceptance remains as stated in the [main report](README.md). Fetched job logs retain their original whitespace, terminal escape codes and final blank lines; source whitespace checks apply to the Buster patch.

## Source identities

The reporting/observer change in [PR #3832](https://github.com/buster14a/buster/pull/3832) is commit `18ce685f1b5d9792b2cf2419760b4182a26b7170`, on original base `ad73e18c53513da29734c00ed8df501f3db2d631`. Its Git tree `3623d6eae6848b2c42de4fbc5a11ac077eaed849` exactly matched the locally reviewed tree. The previously inspected baseline was `cde94d260a91220001ff5bc1470f1a5f4feee0eb`; the intervening merge changed no affected CI file.

The shared jobs-response guard is the second commit, `ff0e6eaf2a4d1da37b65cb516291958b21c23858`, a direct child of the reporting head. Its tree `e1b29970b788b7bd610d15a241a113fb809005fe` exactly matched the locally reviewed and tested tree. Only `tools/ci/nightly.sh` and `tests/ci/nightly-fixtures.sh` change in that second commit.

The complete PR changes nine files: those two paths, `tools/ci/nightly.c`, `tools/ci/nightly-observe.sh`, `tools/ci/timings.sh`, `tests/ci/nightly-observe.sh`, `tests/ci/timings.sh`, `tests/ci/timings-fixtures.jq`, and `docs/ci.md`. Admission policy, retries, hardware windows, historical coverage rules and ledger formats remain unchanged.

## Local validation

| Check | Result |
| --- | --- |
| Strict C17 optimized nightly decision self-test | 444 checks, zero failures |
| Nightly decision ASan/UBSan self-test | 444 checks, zero failures, with the local leak override below |
| Full final nightly shell suite | Passed: 39 fixture-selection cases and cleanup checks; all decision, ledger, window, coordination, refusal/race, handoff and moved-pin fixtures; observer fixtures |
| Observer collector regressions | 21 scenarios passed; the old collector fails the new valid creation-skew case |
| Shared jobs-response boundary | 34 cases against both collectors: 68 replays; all 28 refused repaired responses emit zero facts |
| Timing tool | 356 optimized self-checks, 51 optimized accounting checks and 51 sanitizer accounting checks; collector/replay fixtures passed |
| Source whitespace check | `git diff --check` passed |
| Final published-commit DCO audit | Two signed commits, zero missing sign-offs, zero trailer findings |

The normal local leak-enabled nightly and timing invocations stop with LeakSanitizer's explicit diagnostic that it cannot work under ptrace. They are not represented as successful leak tests. The complete local suites passed with leak detection disabled for that environment; ASan and UBSan remained enabled. Equivalent reproduction commands are:

```sh
LSAN_OPTIONS=detect_leaks=0 bash tests/ci/nightly.sh
LSAN_OPTIONS=detect_leaks=0 bash tests/ci/timings.sh
```

This does not change repository source or hosted sanitizer settings. The final nightly fixture body took 361 seconds and its subsequent observer suite took 16 seconds; the retained `full-offline.exit` is zero. These are validation runtimes, not compiler performance measurements. The actual final local log and exit record are preserved inside [fetch-jobs-regression.tar.xz](validation/fetch-jobs-regression.tar.xz). The original reporting head's full offline suite also passed, taking 363 seconds plus 16 seconds for the observer.

The DCO audit is a structural trailer check, not independent proof of certification authority. The source repository's directed-session instructions authorize the prospective sign-off. Both commits also record Codex's contribution. The final hosted policy job independently confirms two signed commits with no missing records or trailer findings.

## Final-head hosted qualification

All four final-head workflows passed:

| Workflow | Final-head run | Result |
| --- | --- | --- |
| CI latency report | [46518961449](https://github.com/buster14a/buster/actions/runs/46518961449) | Success |
| Nightly full-cycle observer | [46518961168](https://github.com/buster14a/buster/actions/runs/46518961168) | Success |
| Nightly main measurements | [46518961310](https://github.com/buster14a/buster/actions/runs/46518961310) | Success, including repository dry run |
| Tests and Zen 5 benchmarks | [46518961676](https://github.com/buster14a/buster/actions/runs/46518961676) | Success, including CI glue, vector candidates, integration qualification and coverage recording |

Every run is `pull_request`, attempt 1, for final head `ff0e6eaf...`. Across all four workflows, **48 jobs are terminal: 26 successful and 22 intended skips, with no failures or cancellations**. The complete Tests response contains all 39 jobs, matching `total_count`; the other workflows contain 5, 2 and 2 jobs. Inventories were fetched with `per_page=100`, avoiding the 30-job wrapper truncation.

GitHub's hosted PR checkout is merge commit `a6ecd4ee8380abec30d018aa08d938cd863e6d5a`, tree `039730bf245d25bfa9bd7655df2a8b5ec4999ac8`. Its parents are main `8e88dc9f2be3d269935066bb0be27424ce614274` and the final PR head. Local tests use the exact standalone PR tree; hosted tests qualify this merge checkout. Both identities are retained in the receipts.

| Job | Verified result |
| --- | --- |
| [Nightly decisions and glue, 142202176294](https://github.com/buster14a/buster/actions/runs/46518961310/job/142202176294) | 39 selector cases; 444 optimized and 444 sanitizer checks; nightly fixtures in 255 s and observer fixtures in 13 s |
| [CI glue, 142202182582](https://github.com/buster14a/buster/actions/runs/46518961676/job/142202182582) | 444 optimized and 444 sanitizer checks; nightly fixtures in 370 s and observer fixtures in 16 s; broader cache, hosted-tool, vector, rerun and compiler-accounting fixtures passed |
| [Observer fixtures, 142202175474](https://github.com/buster14a/buster/actions/runs/46518961168/job/142202175474) | 444 optimized and 444 sanitizer checks; bounded collection and workflow fixtures passed |
| [Timing tests, 142202176362](https://github.com/buster14a/buster/actions/runs/46518961449/job/142202176362) | 356 normal checks, 51 optimized accounting checks and 51 sanitizer accounting checks |
| [Measurement storage policy, 142202181757](https://github.com/buster14a/buster/actions/runs/46518961676/job/142202181757) | Successful; DCO structural report: 2 signed, 0 missing, 0 trailer findings |
| [Repository dry run, 142204988980](https://github.com/buster14a/buster/actions/runs/46518961310/job/142204988980) | Successful; reports `done dry run`; artifact 15426851436 uploaded |

Sanitizer excerpts cover both the exact head and actual merge checkout. Their invocation text matches and retains `-fsanitize=address,undefined`, `detect_leaks=1` and `UBSAN_OPTIONS=halt_on_error=1`. The hosted logs contain successful normal sanitizer invocations, with no local leak-disable override.

[Integration qualification](https://github.com/buster14a/buster/actions/runs/46518961676/job/142208194872) explicitly reports hosted correctness and analyzer success; native correctness and measurements did not run. [Benchpress job 142208196706](https://github.com/buster14a/buster/actions/runs/46518961676/job/142208196706) is skipped with no runner allocation. The independent production observation, production timing report and nightly prepare/window/continuation jobs are likewise skipped on the PR. [Coverage recording](https://github.com/buster14a/buster/actions/runs/46518961676/job/142208295294) succeeded with plain scope.

The repository dry run exercises corrected reporting against later live repository inputs. Its artificial preparation clock is November 30 at **22:10 Madrid** (`1796073000`), with then-current main `8e88dc9f...` as its candidate December 1 pin. It reports **1,397 unmeasured states**, 45.4 arrivals/day, 11.3 first completions per closed cycle and an oldest state of 645 hours. This is a later read-only dry-run diagnostic, not a production December 1 cycle or the frozen November 30 morning capture with 1,327 outstanding states. The observations are not combined into one cohort.

Final status receipts, relevant job logs, merge identity and sanitizer source excerpts are under [validation/final-head-ff0e6eaf/](validation/final-head-ff0e6eaf/).

The original reporting head also passed all four workflows: [timing 46514593462](https://github.com/buster14a/buster/actions/runs/46514593462), [observer 46514593645](https://github.com/buster14a/buster/actions/runs/46514593645), [nightly 46514593426](https://github.com/buster14a/buster/actions/runs/46514593426) and [Tests 46514593669](https://github.com/buster14a/buster/actions/runs/46514593669). Its retained hosted receipts are separate under [validation/reporting-head-18ce685f/](validation/reporting-head-18ce685f/).

## Shared jobs evidence reproduction

The [#1439 handoff](https://github.com/buster14a/buster/issues/1439#issuecomment-7292283414) identified the shared `fetch_jobs` completeness gap, separately from #3835's `coverage()` work. Historical plain coverage intentionally permits an absent retired x86-64 row. The unchanged C predicate cannot distinguish that legitimate absence from a truncated response once the shell has discarded its envelope.

| Constructed jobs response | Original collector | Corrected collector |
| --- | --- | --- |
| Complete native-success and x86-64-failure rows | Fetch succeeds; `hosted failed 100 -` | Same |
| Failed row omitted, advertised total remains two | Fetch succeeds; `hosted reused 100 -` | Fetch fails before emitting facts; C predicate given the empty facts reports `hosted none 0 -` |
| Complete native-only list, advertised total one | Fetch succeeds; `hosted reused 100 -` | Same |
| Complete 100+1 pages | Fetch succeeds and reuses | Same |
| Complete empty list or unfinished jobs | Readable, without successful coverage credit | Same |

This is a constructed malformed HTTP-200 fixture, **not evidence of an observed live false-credit event**. The full-vector reuse path has additional successful-run and aggregate requirements; this particular false-credit reproduction concerns historical plain-row reuse. The direct probe's C verdict after a nonzero fetch is diagnostic only: actual callers already suppress reuse after failed collection. The end-to-end repository fixture verifies the real caller falls back to running hosted coverage and names no reusable source. The old transport-error case can emit partial facts, but its nonzero status already prevents caller reuse; the reproduced false positive concerns an HTTP-200 truncation with a zero fetch status.

The repair buffers all pages and validates consistent counts, object/array shape, requested run identity, unique positive job IDs and field types before emitting facts. The 65,536-job limit is the existing C reader's `BUSTER_NIGHTLY_JOBS` bound. All 28 malformed or failed repaired cases emit zero facts. The six valid controls retain their expected behavior. A coordinator fixture verifies deferral instead of writing an immutable partial ledger record, with a later complete read still harvestable.

Only `fetch_jobs()` and its comment change in the production shell. Fixture authors add realistic envelope metadata before corruption; the fake API returns those bytes unchanged. The separate `coverage()` function, historical reuse policy and scheduling rules remain unchanged.

[fetch-jobs-regression.tar.xz](validation/fetch-jobs-regression.tar.xz) retains the artificial inputs, original and repaired shell/fixture snapshots, unchanged C reader and includes, portable Bash probe/replay, all recorded outputs, and the final full-suite log. Its generated executable is omitted. All 1,148 retained files are covered by its internal manifest; independent extraction and complete byte comparison passed. [Metadata](validation/fetch-jobs-archive.json) records the verified SHA-256 and Git blob identities.

## Historical replay and independent review

Both observer production replays use the same baseline C evaluator. The original collector reports all 23 closed cycles awaiting evidence and exits 2. The correction reports eight complete, twelve failed and three interrupted cycles, with zero awaiting evidence, and exits 1. Its nonzero exit intentionally preserves historical failures. The closed cohort ends November 29.

Three previously rejected preparation inputs were supplemented by later read-only retrievals, with complete jobs pagination and verified coverage-ZIP digests. All 46 original normalized attempts, all original records and the ledger remain byte-identical. Where the retained outer artifact omitted binary coverage ZIPs, replay reconstructs envelopes from unchanged retained contents; those reconstructed envelopes are not represented as original ZIPs. The original observer artifact and the three original supplementary ZIPs remain byte-identical.

Capacity replays use the same reconstructed 1,752-state input, frozen ledger, clock and main head. Both reproduce every pinned status count and snapshot verdict. The correction identifies 1,327 outstanding states and computes 318 arrivals and 79 distinct first completions over seven closed cycles. The 79 production successes already represent distinct first coverage; duplicate overcounting and zero-admission-date behavior are demonstrated by regressions.

Two independent implementation reviews found no blocker in the original reporting/observer work. Root and an independent reviewer also approved the shared jobs guard. An assembled-report review reconciled observer receipts, status arithmetic, hardware totals, cycle boundaries, time-zone conversions and source limitations. Archive packaging independently extracted all archives, checked internal manifests, compared all file bytes with staging, verified all 39 gzip decodings and checked all 21 historical worker-source Git blob identities.

## Publication integrity

The execution workspace became unavailable after implementation, successful hosted checks and all four archive uploads. The four binary archives remain unchanged. Their previously verified SHA-256 and Git blob identities are preserved in the archive metadata and outer manifest.

The final report prose was reconstructed from the audited session findings. Metadata was recovered from retained objects and records; final hosted receipts were recovered from retained API responses or fetched again read-only from the completed jobs. This recovery does not rerun or reinterpret the tests and does not change the archived production evidence. The source PR commit and tree identities were already verified against the local code before the interruption.

The archive manifests cover the raw evidence inside each bundle. The outer `SHA256SUMS` identifies the archived files and recovered metadata it lists; `GIT-BLOBS.json` identifies the other published files by their Git blob IDs. Neither manifest includes itself. Fetched log text is not reformatted.

---
Agent session: 6b0de390-8290-83eb-b43f-bdc8f9c9907d (OpenAI session ID; no share URL is exposed)
Model: OpenAI / GPT-6 Astra Pro
Contributing tasks: /root/capacity_audit, /root/production_audit, /root/observer_audit (same session and model).
