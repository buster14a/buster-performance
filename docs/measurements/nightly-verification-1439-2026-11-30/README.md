# Nightly verification, observer repair and capacity accounting — 2026-11-30

This continues [#1439](https://github.com/buster14a/buster/issues/1439) and the [November 7–26 audit](https://github.com/buster14a/buster-performance/blob/9b64e5ff7a87e5604b07c48f9cf8296db5ac957d/docs/measurements/nightly-verification-1439-2026-11-26/README.md).

[Buster PR #3832](https://github.com/buster14a/buster/pull/3832) corrects two reporting defects: valid observer attempts were rejected for a one-second API timestamp difference, and capacity accounting could overcount coverage while hiding terminal coverage gaps. A later cross-review also reproduced and corrected a separate shared jobs-collection defect: a truncated HTTP-200 response could hide a failed retired test row and incorrectly grant historical plain-row reuse. That third finding is a constructed malformed-response regression, not an observed production false-credit event.

The hardware-window and serialization checks pass for all 33 November 30 executions. **None of the four newly audited full snapshots completed, and backlog capacity remains insufficient.** This report does not mark those acceptance criteria passed or close #1439. This work used existing GitHub records, offline CI-tool tests and hosted PR qualification. No 9700X access, manual dispatch or workflow rerun was performed.

## Frozen inputs and boundaries

| Input | Exact identity |
| --- | --- |
| Inspected source | `cde94d260a91220001ff5bc1470f1a5f4feee0eb` |
| PR's original base | `ad73e18c53513da29734c00ed8df501f3db2d631`; the intervening merge does not change the affected CI files |
| Reporting and observer commit | `18ce685f1b5d9792b2cf2419760b4182a26b7170`, tree `3623d6eae6848b2c42de4fbc5a11ac077eaed849` |
| Final PR head, including shared jobs validation | `ff0e6eaf2a4d1da37b65cb516291958b21c23858`, tree `e1b29970b788b7bd610d15a241a113fb809005fe` |
| Published ledger and four reports | [nightly-ledger@196179c540e6f6f6293f7900f3de0958c05393a6](https://github.com/buster14a/buster-performance/tree/196179c540e6f6f6293f7900f3de0958c05393a6/nightly), published November 30 at 16:10:42 UTC |
| Ledger Git blob | `305a97bc8b54256456fbc8062a71b2774affa6cb` |
| Latest frozen report's clock | November 30, 10:50 CET / 09:50 UTC |
| Reconstructed main-state input | 1,752 first-parent states through `a52f71bc1f09ade27570233b019b3da4b9c7df77`, the last first-parent commit before that report clock |
| Coverage scope | 1,724 states through the cycle's pin `3c81242b768e3f2a17ae180aee1c2600aff2b26b` |
| Retained observer | [Run 46334136235](https://github.com/buster14a/buster/actions/runs/46334136235), artifact 15338973507; its closed-cycle cohort ends November 29 |

The ledger and four reports were compared with their Git-blob hashes. The state input is reconstructed from first-parent commit times, changed paths and exact historical worker source blobs using the existing worker-window reader. Historical source is read as data, never executed. It reproduces all latest frozen pinned status counts. The original coordinator did not archive its complete state/path input; this reconstruction is identified separately from that missing input.

## Four more production cycles

| Cycle | Pin prefix | Snapshot run | Full measurement | Native command evidence |
| --- | --- | --- | --- | --- |
| Nov 27 | `a62529650c38` | [45920191862](https://github.com/buster14a/buster/actions/runs/45920191862) | blocked-native | 167/168 passed |
| Nov 28 | `cc7d4ffb449c` | [46090988528](https://github.com/buster14a/buster/actions/runs/46090988528) | interrupted | Cancelled hardware job; its log is unavailable |
| Nov 29 | `7629bd5331e1` | [46209245303](https://github.com/buster14a/buster/actions/runs/46209245303) | blocked-native | 168/169 passed |
| Nov 30 | `3c81242b768e` | [46332536218](https://github.com/buster14a/buster/actions/runs/46332536218) | blocked-native | 169/170 passed |

The three retained native failure logs identify the assembly sink's GNU-as cross-check, with 20 relocation errors. November 29's actual inventory is 169 commands, correcting the earlier issue comment's 168-command shorthand. The November 28 log returns `404 BlobNotFound`; its cancellation and ledger outcome are retained, but its native inventory and actual lock interval cannot be reconstructed here.

All four coordinator window jobs succeeded, lasting approximately 335–336 minutes, and their continuation jobs were skipped. The pins were recorded after the applicable preceding 22:00 Madrid opening. The latest preparation and window logs have no branch-token rejection or “Branch refused” entry. These observations establish coordination, not completion of the full measurement.

The November 30 pin was recorded on **November 29 at 22:17:10 UTC**. [#3756](https://github.com/buster14a/buster/pull/3756) merged at **22:56:05 UTC**, 38 minutes 55 seconds later. That snapshot therefore cannot validate the assembly-test fix. The next cycle's actual post-fix result remains with the existing #3756 observation claim and is not supplied by this audit.

## The independent observer: real fault and replayed repair

Both [#3649](https://github.com/buster14a/buster/pull/3649) and [#3657](https://github.com/buster14a/buster/pull/3657) merged on November 26; the latter deployed the independent calendar observer. The latest retained observer reported **23 awaiting-evidence cycles**, because three valid deferred snapshot preparations had different `created_at` values in GitHub's run and exact-attempt responses:

| Run / attempt | Run endpoint, UTC | Exact-attempt endpoint, UTC |
| --- | --- | --- |
| [42414073687 / 1](https://github.com/buster14a/buster/actions/runs/42414073687/attempts/1) | Nov 7, 21:04:18 | Nov 7, 21:04:19 |
| [44828148293 / 1](https://github.com/buster14a/buster/actions/runs/44828148293/attempts/1) | Nov 20, 22:20:33 | Nov 20, 22:20:34 |
| [46195471911 / 1](https://github.com/buster14a/buster/actions/runs/46195471911/attempts/1) | Nov 28, 22:12:23 | Nov 28, 22:12:24 |

All exact identities and the two responses' `run_started_at` values agree. The collector incorrectly treated creation-time equality as an identity requirement. Its correction normalizes creation from the canonical run response while retaining the attempt's start, status and conclusion. Run, attempt, repository, workflow, target, branch, title, coverage, chronology and deadline checks remain. Original raw JSON is not rewritten.

The new positive regression fails against the old collector and passes with the correction. Negative regressions still reject the wrong run, attempt or target and malformed dates. All 21 collector scenarios pass.

An offline replay used the same baseline C evaluator for both collectors:

| Collector | Exit | Complete | Known incomplete | Awaiting evidence |
| --- | ---: | ---: | ---: | ---: |
| Original | 2 | 0 | 0 | 23 |
| Corrected | 1 | 8 | 15 | 0 |

The corrected result preserves **12 failed and 3 interrupted cycles**. The eight completed native/full measurements are November 7, 13, 14, 19, 20, 21, 22 and 23; separate hosted-preparation diagnostics remain separate. This cohort ends November 29 because the retained observer ran during November 30's still-open window.

The original capture had skipped jobs and coverage contents for those three rejected preparations. Read-only supplemental responses collected in this session supply them, with complete job pagination and verified coverage-ZIP digests. Their later retrieval is explicit in the archive's provenance. All **46 original normalized attempts**, all original records and the ledger remain byte-identical in the repaired replay; only three previously skipped preparations add normalized evidence. Replay is a historical diagnostic, not a fresh production observation after deployment.

## Capacity and all outstanding obligations

The frozen report's 572 “carried over” states were only the retryable subset:

| Latest frozen pinned classification | States |
| --- | ---: |
| All first-parent states through the pin | 1,724 |
| Documentation-only, not required | 85 |
| Complete targeted/full coverage | 312 |
| **Outstanding non-exempt states** | **1,327** |
| Ready / retryable subset | 572 |
| Blocked-native | 628 |
| Blocked-hosted | 80 |
| Exhausted failed measurements | 47 |

There are no in-flight, preparing or needs-preparation states in this capture. The corrected report names the **755 blocked or failed states** as still unmeasured. Its oldest outstanding state is [81d5c137bfa9](https://github.com/buster14a/buster/commit/81d5c137bfa94b8b689bf6d65f91b461de9ae8ad), **633.8 hours / 26.4 days** old at the report clock. The oldest retryable state is only 291.2 hours old. These are missing completed measurement obligations; they do not imply that every affected state lacks any successful native test.

The capacity correction counts each code SHA at its first completed targeted/full coverage, ordered by completion time. A qualifying nightly first completion counts once. Repeated successes, prior manual coverage, plain-only results, documentation, unrelated PR evidence and future results cannot inflate the numerator. The denominator is up to seven closed Madrid calendar cycles, including dates with zero admissions; an open cycle is excluded. Arrival demand uses the matching deadline-to-deadline interval and includes enumerated main states after the coverage pin.

| Corrected replay metric | Value |
| --- | ---: |
| Closed cycles | Nov 24–30 inclusive: 7 |
| Arrival interval | Nov 23, 08:00 → Nov 30, 08:00 Madrid |
| Interval in Unix seconds | `[1795417200, 1796022000)` |
| Code-state arrivals | 318, or **45.4/day** |
| Arrivals after the pin, included in demand | 22 |
| Distinct first completed states | 79, or **11.3/closed cycle** |

All 79 successful admission rows in this particular production cohort are already distinct first coverage. Duplicate overcounting and missing-date bias are latent defects demonstrated by regressions, not explanations for a numerator change in this sample. The live corrections expose the entire coverage deficit and define the calendar/population boundaries.

The published old report says 43.6 arrivals/day using its rolling-time estimate. The old code on the reconstructed state input gives 44.0/day; its original complete input was not retained, and the reconstructed main head can include commits arriving during collection. The corrected 45.4/day uses the explicit closed-cycle interval above. These figures are distinct observations and definitions, not a measured increase caused by the reporting patch.

Outstanding obligations grew from **1,224 on November 26 to 1,327 on November 30**. The four newly audited cycles added three completed states while 106 more non-exempt states entered their pinned scope. Historical source failures remain real gaps. The coordinator already limits failed/interrupted hardware attempts to three **per immutable state across cycles**, not three every night; there is no unbounded retry loop to remove here.

## Hardware occupation and existing before/after evidence

Every November 30 admission has one acquisition and one release hook. All 33 intervals are disjoint and inside **01:00–07:00 UTC / 02:00–08:00 Madrid**. The first acquisition is 01:04:30.8008736 UTC; the final release is 06:38:52.5992618 UTC. Every job's metadata and full decoded log is retained.

| November 30 cohort | Executions | Lock hold |
| --- | ---: | ---: |
| Completed measurements | 2 | 594.424 s — 9 min 54.424 s |
| All unsuccessful measurements | 31 | 14,014.861 s — 3 h 53 min 34.861 s |
| Total | 33 | **14,609.285 s — 4 h 03 min 29.285 s** |
| Code-certificate refusals, a subset of unsuccessful work | 27 | 12,769.399 s — 3 h 32 min 49.399 s |

The 33 admissions cover 14 distinct states. The 27 certificate-refusal jobs cover 11 historical states and include one ledger-interrupted job. Two other failed backlog jobs stop at the Zen 5 reproduction check, with 250/251 cases; one backlog and the snapshot are blocked-native. The two completed states have no earlier completed ledger record.

These are hook hold intervals, not workflow duration or exclusive compiler execution. Derived totals retain millisecond precision; original timestamp strings preserve the finer source precision. The audit makes no claim that unoccupied workflow time was idle on the shared machine.

The original before/after PR comparison remains in the [November 6 report](../nightly-verification-1439-2026-11-06/README.md#queue-and-occupation-before-and-after): median hardware queue / lock wait changed from 767 / 45 seconds in the congested baseline to 56 / 4 seconds in the supplemental later cohort. Those populations partly overlap and do not establish controlled causality. The November 26 report preserves the later nightly and hosted timing cohorts. This continuation does not replace them with a two-success timing sample.

Current ordinary PRs and merge-queue candidates skip hardware; their hardware latency is inapplicable, not zero. Source has no main-push test trigger, and two retained policy witnesses agree: PR [46508548784](https://github.com/buster14a/buster/actions/runs/46508548784) and the exact inspected-main queue run [46504354460](https://github.com/buster14a/buster/actions/runs/46504354460). Both evidence jobs report hardware skipped, Benchpress has no runner allocation, and Integration qualification succeeded. This is a source check and two witnesses, not a census of every PR or queue run.

## Shared jobs evidence validation

The [later #1439 handoff](https://github.com/buster14a/buster/issues/1439#issuecomment-7292283414) supplied a bounded API-response reproduction. A complete historical push with a successful native row and a failed x86-64 row is correctly classified as failed. Omitting the failed row while retaining the advertised two-job count previously changed that result to reusable. A complete native-only list remains a legitimate historical case because that other row was retired.

The corrected shared collector buffers the paginated response and verifies the declared total, page shapes, exact run identity, unique positive job IDs and field types before emitting facts. Malformed or failed responses emit zero facts. Existing callers disable reuse or defer harvesting on that failure, so an incomplete response cannot create an immutable ledger row. Complete empty lists and nullable conclusions on unfinished jobs remain readable.

The portable replay passes **34 response cases against both collectors** (68 replays), including 28 repaired refusals and six valid-response controls. This is a constructed malformed-response test, not an observed production false-credit event. The separate `coverage()` work in #3835 remains outside this patch. [validation.md](validation.md) describes the actual caller regressions and diagnostic C verdicts.

## Validation and reproduction

[validation.md](validation.md) records exact source identities, regression results, local sanitizer limits, independent reviews and hosted qualification. All four final-head PR workflows passed. Their 48 jobs finished with 26 successes and 22 intended skips; the Benchpress job has no runner allocation.

The later repository dry run also passes. It uses an artificial November 30 22:10 Madrid preparation clock and then-current main `8e88dc9f...` as a candidate December 1 pin. Its 1,397 outstanding-state diagnostic is a later read-only observation, not the frozen morning capture above or an actual December 1 production cycle.

[archive-provenance.md](archive-provenance.md) and [archives.json](archives.json) describe the production, observer and capacity archives. The additional [jobs-response regression bundle](validation/fetch-jobs-regression.tar.xz) has [separate metadata](validation/fetch-jobs-archive.json). Archive SHA-256 values are in `SHA256SUMS`; each extracted archive has an internal manifest. The archives retain raw records, source URLs, full logs, replay inputs, scripts and derived tables. Git blob identities identify the accompanying prose and CI receipts.

After verifying and extracting the archives into a disposable directory, replay capacity from the Buster PR source without a network or hardware call:

```sh
cc -std=c17 -O2 -Wall -Wextra -Werror -fno-strict-aliasing \
  tools/ci/nightly.c -o /tmp/nightly-1439
/tmp/nightly-1439 plan \
  --states /path/to/capacity/states.tsv \
  --ledger /path/to/production/main-coverage.tsv --facts /dev/null \
  --now 1796032200 --main a52f71bc1f09ade27570233b019b3da4b9c7df77 \
  --mode dry-run --coordinator 46315947836 \
  --report /tmp/nightly-1439-report.md
```

This invokes the C decision tool, not the coordinator's dispatching shell. The saved baseline and corrected reports show the same status counts and snapshot verdict. Only reporting and alert text changes. Ephemeral live-run facts are empty in this post-window reconstruction and are not represented as the original coordinator capture.

The observer archive's `replay-production.sh` accepts the collector path and a new output directory. It verifies the original artifact, reconstructs ZIP envelopes from unchanged retained contents where necessary, and serves only frozen responses plus the explicitly dated supplements. The old collector intentionally returns 2; the corrected one returns 1 because the historical cohort includes failed cycles. Neither result is a new production run.

The jobs-response archive provides `bash replay.sh` to rebuild its retained C reader and replay the constructed boundary cases. Its full local suite log records exit zero. Generated executables are excluded from the archives.

## Remaining acceptance and handoff

[PR #3832](https://github.com/buster14a/buster/pull/3832) supplies the bounded observer, accounting and shared jobs validation fixes. It changes no admission policy, retry limit, window, coverage-folding rule or ledger format. The later deployed observer and the first post-#3756 full snapshot still require actual production observations.

Sustainable capacity and historical coverage remain unmet. The [#2029 policy](https://github.com/buster14a/buster/issues/2029) and its [November 23 decision request](https://github.com/buster14a/buster/issues/2029#issuecomment-7112854365) preserve exact-state obligations and leave fixed-harness historical replay to the owner. This continuation does not rewrite old workers, erase failed records or substitute later-source success for historical coverage. #1439 therefore remains open with those concrete requirements visible.

New prose, derivations and fixtures are original project material under the existing terms. Retained GitHub responses/logs and source snapshots carry their original provenance. No credentials, signed download URLs, external compiler implementation or imported test corpus is included.

---
Agent session: 6b0de390-8290-83eb-b43f-bdc8f9c9907d (OpenAI session ID; no share URL is exposed)
Model: OpenAI / GPT-6 Astra Pro
Contributing tasks: /root/capacity_audit, /root/production_audit, /root/observer_audit (same session and model).
