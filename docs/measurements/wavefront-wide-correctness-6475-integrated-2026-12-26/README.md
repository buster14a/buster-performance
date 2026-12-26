# Integrated qualification for wide checked arithmetic and atomic compounds (#6475)

This is the follow-up qualification for [buster#6522](https://github.com/buster14a/buster/pull/6522), after merging the then-current main and resolving the conflict with #6488's atomic fixture. The [original record](https://github.com/buster14a/buster-performance/tree/5e1403538f6753537d99db540654d476c5d8c2f7/docs/measurements/wavefront-wide-correctness-6475-2026-12-26) remains the reference for the original three commits, exhaustive wide arithmetic matrix, default gates and equivalence run. Those checks are not claimed to have been repeated on this merge.

- Base: `8f539451917ea56c19af1570bfd5814344c2f6c4`.
- Head: `73451f8b26182a60526b124ffa5b220836ba4401`.
- Hosted PR CI: [51988847370](https://github.com/buster14a/buster/actions/runs/51988847370), success.
- Local minipc: [integrated build, self and generator gates](proof/self-gen.log) passed (93.66 seconds); the stricter atomic runner from #6488 was retained.

## Compile-time qualification

Ryzen 7 9700X, Linux, pinned single core under the shared lock, pinned Clang 23.1.4 and LLD for the compiler builds. Eight corpora and eight placements for each driver. This run uses #6512's early-pass bounds with full-round rechecks where needed and #6515's sweep admission, so the recorded round counts vary. The reports show observed medians and the gate verdict; the early bounds do not claim a precise 25-round estimate.

| Driver | Checked | Worst observed ratio | SQLite mean | Verdict |
|---|---:|---:|---:|---|
| buster-wf-cc (0C) | 64/64 | 1.0055 | 0.9985 | PASS |
| buster-wf-opt -O2 | 64/64 | 1.0066 | 0.9998 | PASS |

[0C report](cc/report.md) · [O2 report](opt/report.md) · [build/send commands](reproduce-sweeps.sh). Each directory includes the manifest, host flags, owner, raw timing summaries, build placement audit, machine record and run log. Other sessions' lock-owner details are omitted from the run log.

Both passes describe the exact pair above. Later main changes are not part of this measurement, nor is this a generated-program runtime benchmark. The PR is still self-authored and requires independent source review before a source-clear verdict.
