## Outcomes of every completed 9700x.yml run

| Phase | Event | Completed | Success | Failure | Cancelled | Other |
| --- | --- | ---: | ---: | ---: | ---: | ---: |
| Phase 1 | `merge_group` | 8 | 4 | 0 | 4 | 0 |
| Phase 1 | `pull_request` | 5 | 5 | 0 | 0 | 0 |
| Phase 1 | `workflow_dispatch` | 1 | 1 | 0 | 0 | 0 |
| Phase 2 | `merge_group` | 18 | 17 | 0 | 1 | 0 |
| Phase 2 | `pull_request` | 24 | 20 | 4 | 0 | 0 |
| Phase 2 | `workflow_dispatch` | 16 | 8 | 8 | 0 | 0 |
| Phase 3 | `merge_group` | 7 | 5 | 0 | 2 | 0 |
| Phase 3 | `pull_request` | 6 | 6 | 0 | 0 | 0 |
| Phase 4 | `merge_group` | 5 | 4 | 0 | 1 | 0 |
| Phase 4 | `pull_request` | 5 | 5 | 0 | 0 | 0 |
| Phase 5 | `merge_group` | 3 | 3 | 0 | 0 | 0 |
| Phase 5 | `pull_request` | 4 | 4 | 0 | 0 | 0 |
| Phase 6 | `merge_group` | 2 | 2 | 0 | 0 | 0 |
| Phase 6 | `pull_request` | 1 | 1 | 0 | 0 | 0 |
| baseline | `merge_group` | 51 | 51 | 0 | 0 | 0 |
| baseline | `pull_request` | 116 | 111 | 0 | 5 | 0 |
| baseline | `workflow_dispatch` | 17 | 15 | 2 | 0 | 0 |

## Wall time, runner-minutes, active jobs and throwaway redraws of passing first attempts

Passing first-attempt runs whose rows ran for pull requests. Runner-minutes sum completed_at - started_at over GitHub-hosted jobs that ran. Throwaway redraws are draw candidate jobs whose Check out triggering commit step did not succeed (all under 35 s).
| Phase | Event | n | wall p50 (s) | p90 | max | runner-min p50 | p90 | max | jobs p50 | p90 | throwaway p50 | p90 |
| --- | --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| Phase 1 | `merge_group` | 4 | 252 | 275 | 275 | 19.8 | 20.3 | 20.3 | 29 | 29 | 10 | 10 |
| Phase 1 | `pull_request` | 2 | 200 | 218 | 218 | 4.8 | 5 | 5 | 12 | 12 | 2 | 2 |
| Phase 2 | `merge_group` | 17 | 253 | 309 | 403 | 19 | 21.4 | 31.8 | 29 | 29 | 10 | 10 |
| Phase 2 | `pull_request` | 19 | 201 | 250 | 260 | 5 | 9.4 | 9.5 | 12 | 14 | 2 | 2 |
| Phase 3 | `merge_group` | 5 | 307 | 361 | 361 | 26.5 | 39.4 | 39.4 | 35 | 52 | 12 | 22 |
| Phase 3 | `pull_request` | 6 | 224 | 273 | 273 | 8.4 | 12.6 | 12.6 | 18 | 20 | 4 | 4 |
| Phase 4 | `merge_group` | 4 | 300 | 420 | 420 | 28.4 | 38.1 | 38.1 | 41 | 53 | 16 | 22 |
| Phase 4 | `pull_request` | 5 | 249 | 265 | 265 | 9.1 | 9.7 | 9.7 | 18 | 18 | 4 | 4 |
| Phase 5 | `merge_group` | 3 | 282 | 332 | 332 | 29.1 | 42.4 | 42.4 | 44 | 56 | 18 | 24 |
| Phase 5 | `pull_request` | 4 | 227 | 257 | 257 | 8.6 | 8.8 | 8.8 | 18 | 18 | 4 | 4 |
| Phase 6 | `merge_group` | 2 | 269 | 293 | 293 | 30.6 | 31 | 31 | 44 | 44 | 18 | 18 |
| Phase 6 | `pull_request` | 1 | 266 | 266 | 266 | 10.6 | 10.6 | 10.6 | 23 | 23 | 8 | 8 |
| baseline | `merge_group` | 51 | 279 | 338 | 440 | 53.5 | 67.1 | 71.6 | 78 | 90 | 42 | 48 |
| baseline | `pull_request` | 110 | 212 | 233 | 401 | 12.6 | 13.7 | 15.5 | 22 | 22 | 8 | 8 |

## AVX-512 draw qualification of passing first attempts

All drawn rows (vector; baseline also native and fuzz): probe artifacts `-probe-L-C-yes*` over all probe artifacts.
| Phase | Event | n | probes | qualified | rate |
| --- | --- | ---: | ---: | ---: | ---: |
| Phase 1 | `merge_group` | 4 | 60 | 48 | 80% |
| Phase 1 | `pull_request` | 2 | 6 | 5 | 83.3% |
| Phase 2 | `merge_group` | 17 | 264 | 179 | 67.8% |
| Phase 2 | `pull_request` | 19 | 57 | 35 | 61.4% |
| Phase 3 | `merge_group` | 5 | 116 | 71 | 61.2% |
| Phase 3 | `pull_request` | 6 | 36 | 26 | 72.2% |
| Phase 4 | `merge_group` | 4 | 105 | 68 | 64.8% |
| Phase 4 | `pull_request` | 5 | 30 | 25 | 83.3% |
| Phase 5 | `merge_group` | 3 | 90 | 58 | 64.4% |
| Phase 5 | `pull_request` | 4 | 24 | 17 | 70.8% |
| Phase 6 | `merge_group` | 2 | 54 | 37 | 68.5% |
| Phase 6 | `pull_request` | 1 | 10 | 6 | 60% |
| baseline | `merge_group` | 51 | 3307 | 2311 | 69.9% |
| baseline | `pull_request` | 110 | 1320 | 908 | 68.8% |

## Artifact volume from sampled run logs

Every upload line in the sampled runs logs, including 1-day artifacts expired from the API listing, joined to the run phase and event.
| Phase | Event | sampled runs | artifacts p50 | min-max | GB p50 | min-max |
| --- | --- | ---: | ---: | ---: | ---: | ---: |
| Phase 5 | `merge_group` | 3 | 113 | 113-145 | 0.16 | 0.16-0.16 |
| Phase 5 | `pull_request` | 4 | 29 | 29-29 | 0.07 | 0.07-0.07 |
| Phase 6 | `merge_group` | 2 | 113 | 113-113 | 0.16 | 0.16-0.16 |
| Phase 6 | `pull_request` | 1 | 43 | 43-43 | 0.07 | 0.07-0.07 |
| baseline | `merge_group` | 20 | 264 | 264-296 | 0.13 | 0.13-0.16 |
| baseline | `pull_request` | 10 | 50 | 50-50 | 0.01 | 0.01-0.01 |

## Critical path of passing first attempts (last job to end)

The last job to end in each run, leaving out qualification, coverage record, stale and stop jobs. Families count runs whose last job belongs to that row. End is seconds after the run creation.
| Phase | Event | n | vector | wavefront | fuzz | analyzer | glue | performance | build.yml | other | last end p50 (s) | last job dur p50 (s) |
| --- | --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| Phase 1 | `merge_group` | 4 | 4 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 218 | 6 |
| Phase 1 | `pull_request` | 2 | 2 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 172 | 6 |
| Phase 1 | `workflow_dispatch` | 1 | 1 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 302 | 10 |
| Phase 2 | `merge_group` | 17 | 10 | 0 | 6 | 0 | 0 | 0 | 1 | 0 | 217 | 8 |
| Phase 2 | `pull_request` | 19 | 19 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 169 | 7 |
| Phase 2 | `workflow_dispatch` | 8 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 8 | 1189 | 15 |
| Phase 3 | `merge_group` | 5 | 2 | 0 | 1 | 0 | 0 | 0 | 2 | 0 | 271 | 8 |
| Phase 3 | `pull_request` | 6 | 6 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 193 | 7 |
| Phase 4 | `merge_group` | 4 | 2 | 0 | 1 | 0 | 0 | 0 | 1 | 0 | 253 | 9 |
| Phase 4 | `pull_request` | 5 | 4 | 1 | 0 | 0 | 0 | 0 | 0 | 0 | 209 | 11 |
| Phase 5 | `merge_group` | 3 | 2 | 0 | 1 | 0 | 0 | 0 | 0 | 0 | 244 | 9 |
| Phase 5 | `pull_request` | 4 | 1 | 3 | 0 | 0 | 0 | 0 | 0 | 0 | 196 | 9 |
| Phase 6 | `merge_group` | 2 | 2 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 230 | 7 |
| Phase 6 | `pull_request` | 1 | 1 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 225 | 12 |
| baseline | `merge_group` | 51 | 39 | 0 | 5 | 0 | 0 | 0 | 7 | 0 | 240 | 10 |
| baseline | `pull_request` | 110 | 72 | 0 | 0 | 0 | 38 | 0 | 0 | 0 | 182 | 9 |
| baseline | `workflow_dispatch` | 15 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 15 | 1279 | 16 |

## Executed checks in passing first attempts (count of runs with a successful execution)

From the jobs listing of every passing first-attempt pull request and merge-queue run. Performance old is the baseline in-row step; Performance new is the standalone job. fl1 all counts both linker campaigns and their crash proof; fw1 all counts the Wavefront fuzzer and its proof.
| Phase | Event | n | policy | constrained | glue | performance old | performance new | analyzer old | analyzer new | wf compile | w1 | m1 MSan | t1 TSan | wf verdict | sanitizer setup | sanitizer audit | fl1 all | fw1 all | fuzz verdict |
| --- | --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| Phase 1 | `merge_group` | 4 | 4 | 4 | 4 | 0 | 4 | 4 | 0 | 4 | 0 | 0 | 0 | 0 | 4 | 4 | 4 | 0 | 4 |
| Phase 1 | `pull_request` | 2 | 2 | 2 | 0 | 0 | 0 | 2 | 0 | 2 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 |
| Phase 2 | `merge_group` | 17 | 17 | 17 | 17 | 0 | 17 | 0 | 17 | 17 | 0 | 0 | 0 | 0 | 17 | 17 | 17 | 0 | 17 |
| Phase 2 | `pull_request` | 19 | 19 | 19 | 3 | 0 | 3 | 0 | 19 | 19 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 |
| Phase 3 | `merge_group` | 5 | 5 | 5 | 5 | 0 | 5 | 0 | 5 | 5 | 5 | 0 | 0 | 5 | 5 | 5 | 5 | 0 | 5 |
| Phase 3 | `pull_request` | 6 | 6 | 6 | 2 | 0 | 2 | 0 | 6 | 6 | 6 | 0 | 0 | 6 | 0 | 0 | 0 | 0 | 0 |
| Phase 4 | `merge_group` | 4 | 4 | 4 | 4 | 0 | 4 | 0 | 4 | 4 | 4 | 4 | 4 | 4 | 4 | 4 | 4 | 0 | 4 |
| Phase 4 | `pull_request` | 5 | 5 | 5 | 0 | 0 | 0 | 0 | 5 | 5 | 5 | 0 | 0 | 5 | 0 | 0 | 0 | 0 | 0 |
| Phase 5 | `merge_group` | 3 | 3 | 3 | 3 | 0 | 3 | 0 | 3 | 3 | 3 | 3 | 3 | 3 | 3 | 3 | 3 | 3 | 3 |
| Phase 5 | `pull_request` | 4 | 4 | 4 | 0 | 0 | 0 | 0 | 4 | 4 | 4 | 0 | 0 | 4 | 0 | 0 | 0 | 0 | 0 |
| Phase 6 | `merge_group` | 2 | 2 | 2 | 2 | 0 | 2 | 0 | 2 | 2 | 2 | 2 | 2 | 2 | 2 | 2 | 2 | 2 | 2 |
| Phase 6 | `pull_request` | 1 | 1 | 1 | 0 | 0 | 0 | 0 | 1 | 1 | 1 | 0 | 0 | 1 | 0 | 0 | 0 | 0 | 0 |
| baseline | `merge_group` | 51 | 51 | 51 | 51 | 51 | 0 | 51 | 0 | 51 | 0 | 0 | 0 | 0 | 51 | 51 | 51 | 0 | 51 |
| baseline | `pull_request` | 110 | 110 | 0 | 110 | 5 | 0 | 110 | 0 | 110 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 |

## Inventory heading coverage (sampled runs)

Each inventory heading of the run commit, compared with the distinct headings the parallel runner reported for each configuration. `repeated` is the expected builder-step and skipped-inventory pair for Check unity fixture ownership without rebuilding.

| Cohort | Config | config-runs | inventory | missing | extra | repeated |
| --- | --- | ---: | ---: | ---: | ---: | ---: |
| B0 | address | 20 | 15 | 0 | 0 | 20 |
| B0 | memory | 20 | 15 | 0 | 0 | 20 |
| B0 | none | 30 | 15 | 0 | 0 | 30 |
| B0 | thread | 20 | 15 | 0 | 0 | 20 |
| P5 | address | 3 | 15 | 0 | 0 | 3 |
| P5 | memory | 3 | 15 | 0 | 0 | 3 |
| P5 | none | 7 | 15 | 0 | 0 | 7 |
| P5 | thread | 3 | 15 | 0 | 0 | 3 |
| P6 | address | 2 | 15 | 0 | 0 | 2 |
| P6 | memory | 2 | 15 | 0 | 0 | 2 |
| P6 | none | 3 | 15 | 0 | 0 | 3 |
| P6 | thread | 2 | 15 | 0 | 0 | 2 |
