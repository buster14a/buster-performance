# CI latency report: shared collection budget (#5150)

Live checks of [buster#5165](https://github.com/buster14a/buster/pull/5165),
which fixes [#5150](https://github.com/buster14a/buster/issues/5150). That PR
makes `tools/ci/timings.sh` expand runs one sample at a time: first the newest
run of each workflow/event/window cohort, then each cohort's second newest, and
so on. It also adds `since`, `until`, `max_requests`, `max_seconds` and
`workflows` as dispatch inputs.

Both runs were dispatched on December 15, 2026 against branch
`antigravity/5150-timings-budget` at commit
`05e0db0690c5bcaf0309b99f21a8ff0dca72b8d0`.

| Dispatch | `split_at` (merge) | `run_limit` | Budget | API attempts | Unavailable |
| --- | --- | ---: | --- | ---: | ---: |
| [49539535313](https://github.com/buster14a/buster/actions/runs/49539535313) | 2026-12-15T10:21:47Z (#5155) | 40 | defaults: 600 requests, 600 s | 443/600 | 336 |
| [49539411490](https://github.com/buster14a/buster/actions/runs/49539411490) | 2026-12-15T12:03:31Z (#5126) | 40 | 3000 requests, 1800 s (new inputs) | 680/3000 | 50 |

`9700x.yml` run facts from each dispatch, given as complete/total per class and
cohort (from `facts.tsv`, where column 15 is 1 for a complete run):

| Class/cohort | 49539535313 (default budget) | 49539411490 (raised budget) |
| --- | ---: | ---: |
| pr/before | 17/40 | 40/40 |
| pr/after | 17/33 | 10/10 |
| queue/before | 17/40 | 40/40 |
| queue/after | 13/13 | 2/2 |
| full/before | 28/31 | 31/31 |
| main/before | 16/39 | 39/39 |
| targeted/before | 0/20 | 20/20 |
| other/before | 1/1 | 1/1 |

The default budget is the setup that failed in #5150's dispatches 49439587488
and 49439590535: they read 0 after-side `pr` and `queue` runs. With the shared
budget, both cohorts of `pr` and `queue` now have known counts above 0. This
time the 600 s time bound, not the request bound, ran out first. The
`targeted/before` rows are nightly dispatches at ranks 20 to 39 of the
`9700x.yml/workflow_dispatch/before` cohort, which the time budget did not
reach; ranks 0 to 19 of that cohort are counted under `full`. With the raised
budget, every cohort was read in full.

## Files

Each dispatch directory holds the report (`summary.md`), its settings
(`collection.json`), `facts.tsv.xz`, `notes.tsv.xz`, `requests.tsv.xz` and
`selected-order.json.xz`. The last file is the expansion order: each run's id,
cohort, rank, event and creation time. The raw API JSON is left out to stay
within the size limits. It is in the workflow artifacts (kept 14 days):

| Artifact zip | SHA-256 |
| --- | --- |
| `ci-timings-49539535313-1` | `a221155abb7a5a43cfe5faed66a57d9ff0e9678d90a85d1ad44f468f1110c2cd` |
| `ci-timings-49539411490-1` | `e7d85c13c82c7975fec271d0539c4998d20f61667da44a5c9a940e95db135066` |

To rerun, dispatch `ci-timings.yml` with the inputs above, or use
`CI_TIMINGS_REPLAY` on an extracted artifact (see `docs/ci.md`, "CI latency
baseline").
