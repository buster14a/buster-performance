# Measured hosted-runner health for #2658

This record accompanies [Buster PR #3834](https://github.com/buster14a/buster/pull/3834),
source commit `9caba6f70454960a83bb415be55cbf55d7140aea`, tree
`074807c8ad35abb2dcb9400dc905dac611ad529c`. The implementation was developed on
`cde94d260a91220001ff5bc1470f1a5f4feee0eb` and rebased onto
`ad73e18c53513da29734c00ed8df501f3db2d631`; the touched implementation and
validation dependencies did not change between those bases. `context.json`
records the source hashes and session.

## Scope and conclusion

The [released #2658 handoff](https://github.com/buster14a/buster/issues/2658#issuecomment-7268593180)
records a degraded EPYC 9V45 taking 45.7 minutes to build the MSan product in
[candidate 46344192874](https://github.com/buster14a/buster/actions/runs/46344192874).
Model ranking alone preferred that runner to ordinarily slower CPU models.

The change adds an advisory, bounded speed probe to each ISA-qualified
candidate. Three equal amounts of dependent integer work are timed using
`CLOCK_MONOTONIC`. A median greater than twice the fastest valid median in
the current draw ranks after normal candidates; unknown times rank last.
Each group retains the existing model-class and candidate-number ordering.
Every ISA-qualified runner remains eligible, including degraded or unmeasured
ones. The probe changes no workflow, item count, test, detector, configuration,
optimization, polling interval or REST allowance.

This is a precaution against conspicuous current CPU degradation. It is not a
compiler throughput estimator, a four-CPU capacity measurement, a memory/I/O
test, or a guarantee of runner health later in the job. No whole-candidate
latency reduction has been established by these local observations. The
16.4-minute goal remains open. No 9700X/benchpress was accessed or queued.

## Current queue baseline

`queue-baseline.json.gz` contains the GitHub connector extraction for the five
latest successful ordinary merge-group executions inspected before the change:
all 572 jobs, their step timestamps and URLs, and critical-job log excerpts
establishing item and CPU identity. This is a normalized extraction rather than
an untouched HTTP response. Times below are UTC on 30 November 2026.

Whole-run wall time is from `run_started_at` to the final job completion.
Actual job-minutes sum each job's elapsed time; rounded job-minutes round each
job up separately. These are historical observations from different commits
and machine draws, not before/after causal measurements of this PR.

| Candidate | Start–finish UTC | Wall | Actual job-minutes | Rounded job-minutes | Critical item |
| --- | --- | ---: | ---: | ---: | --- |
| [46504354460](https://github.com/buster14a/buster/actions/runs/46504354460), #3819 | 20:16:38–20:40:46 | 24:08 | 382.35 | 439 | ASan a2, EPYC 9V74: product wait 525 s + suite 705 s |
| [46502895126](https://github.com/buster14a/buster/actions/runs/46502895126), #3825 | 20:08:41–20:30:44 | 22:03 | 352.02 | 399 | MSan m1, EPYC 9V45: build 498 s + suite 539 s |
| [46495691862](https://github.com/buster14a/buster/actions/runs/46495691862), #3823 | 19:29:02–19:50:31 | 21:29 | 342.02 | 390 | MSan m4, EPYC 9V45: wait 495 s + suite 580 s |
| [46489856554](https://github.com/buster14a/buster/actions/runs/46489856554), #3822 | 18:56:59–19:16:41 | 19:42 | 341.28 | 396 | MSan m4, EPYC 9V45: wait 448 s + suite 540 s |
| [46488791510](https://github.com/buster14a/buster/actions/runs/46488791510), #3821 | 18:51:00–19:13:24 | 22:24 | 358.53 | 411 | MSan m1, EPYC 9V45: build 507 s + suite 550 s |

Every run ended on hosted vector correctness; an additional build workflow
did not determine completion. All five already meet #2658's original
481-runner-minute target, even under per-job rounding. None meets 16.4 minutes.

## Local probe observations

Machine: this session's shared EPYC 9V74 environment, GCC 14.2.0. These are
operational observations of the small probe, not approved compiler benchmarks.
The feature-only parent's and new probe's outputs are byte-identical in
`local/parent-features.tsv` and `local/features.tsv`.

Five exploratory runs during implementation, `local/run-1.tsv` through
`local/run-5.tsv`, gave median samples of 35.59, 36.26, 36.46, 36.88 and
37.50 ms. Their three samples together took 105.9–118.2 ms per invocation.
They precede the feature-helper extraction required by the CI policy's exact
source spelling; the measured work itself did not change.

The separate bounded contention experiment records its exact command in
`local/measure-contention.sh`, source patch in `local/probe.patch`, toolchain
in `local/compiler-version.txt`, and CPU/pinning in
`local/contention-context.tsv`. It pins the probe to logical CPU 0, first
without extra local load, then beside two temporary busy workers pinned to
the same CPU. Workers are killed and waited for, and each also stops itself
after five seconds. The shared machine's other activity is uncontrolled.

| Condition | Three median samples | Median of medians |
| --- | --- | ---: |
| No added local load | 92.71 / 77.63 / 73.67 ms | 77.63 ms |
| Two additional busy workers | 140.32 / 141.27 / 146.76 ms | 141.27 ms |

The ratio is 1.82×. This demonstrates wall-time sensitivity, but **does not
cross the conservative 2× demotion threshold**. It is not evidence that the
historically degraded runner would have been detected; that runner had no
speed sample. All successful samples produce checksum
`5565773470412979294` after exactly 16,777,216 rounds per sample. The optimized
probe disassembly retains the dependent loop and per-block clock calls.

To repeat the contention experiment, check out the source commit above in
Buster and, from that checkout, run this record's `local/measure-contention.sh`
by its absolute path. It writes observations beside itself; use a copy to
retain the original record. It is a local diagnostic, not a 9700X recipe.

## Correctness validation

- `bash tests/ci/vector-draw.sh`: 52 fixture groups passed, including 27
  deterministic C checks. Its log is `vector-draw-final.log`.
- `changes --self-test`: 1,957 checks, zero failures.
- `node tests/ci/vector-runtime.cjs`: 42 checks passed.
- `bash tests/ci/hosted-product.sh`: 48 checks passed; its log is retained.
- The C fixture under ASan/UBSan: 27 checks, zero failures. Local leak
  detection was disabled because this execution environment uses ptrace;
  repository sanitizer policy is unchanged.
- The fixture compiles for baseline x86-64 and uses a deterministic clock.
  Its inspected disassembly has baseline SSE2 but no AVX/VEX/EVEX instructions,
  so it can run on a CI glue runner that does not qualify for the compiler.
- The published GitHub tree is byte-identical to the tested local tree.

The deterministic fixtures cover clock failures, nonmonotonic/invalid times,
equal/deadline boundaries, partial samples, retained fixed work and checksum,
all median orders, exact 2× and 2×+1 selection, unknown/malformed/duplicate
scores, legacy artifacts, cross-row/attempt/draw isolation, timeouts, preserved
eligibility, product identity and unchanged REST accounting.

## First hosted PR draw

`hosted-probes.json` records the first draw of the exact source head in
[PR/plain run 46515309270](https://github.com/buster14a/buster/actions/runs/46515309270).
It includes the collector's log excerpts, completed candidates' log excerpts,
and the selected candidates' initial probe records. It is not a full sanitizer
merge-queue candidate, and the selected suites were still running at that
snapshot.

| Item | Candidate | Actual CPU | Median probe time |
| --- | ---: | --- | ---: |
| n1 | 1 | EPYC 9V45 | 28.195 ms |
| n2 | 12 | EPYC 9V45 | 27.322 ms |
| n3 | 6 | EPYC 9V74 | 32.079 ms |
| n4 | 7 | EPYC 9V74 | 32.201 ms |

The collector received all twelve verdicts in 17 seconds and two polls. All
nine qualifying candidates supplied valid measurements and the expected
checksum; their medians ranged from 27.322 to 38.464 ms. The two EPYC 7763s
and an EPYC 9V74 with a masked required feature were unqualified and skipped
timing. Every measured candidate was in the normal group. This verifies
score transport, independent ISA qualification and assignment on real hosted
runners. No degraded runner was observed, so it establishes no reduction in
degraded-runner incidents or full-queue wall time.

## Provenance

Original changes to Buster's existing CI tooling and original fixtures under
Apache-2.0 WITH LLVM-exception. No upstream implementation or data was imported.
The baseline is extracted from the linked repository's GitHub Actions records.

Agent session: `6b0de3f5-d714-83eb-ad4b-9868e453506a` (OpenAI session ID; no
share URL is exposed). Model: OpenAI / GPT-6 Astra Pro.
