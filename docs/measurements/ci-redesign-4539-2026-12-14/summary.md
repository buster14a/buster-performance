## Outcomes of every completed run

| Phase | Workflow | Event | Completed | Success | Failure | Cancelled | Other |
| --- | --- | --- | ---: | ---: | ---: | ---: | ---: |
| 0 baseline | `9700x.yml` | `merge_group` | 60 | 32 | 0 | 28 | 0 |
| 2 (Phases 1-2) | `9700x.yml` | `merge_group` | 58 | 14 | 0 | 44 | 0 |
| 3 | `9700x.yml` | `merge_group` | 7 | 5 | 0 | 2 | 0 |
| 4 | `9700x.yml` | `merge_group` | 25 | 17 | 0 | 8 | 0 |
| 5 | `9700x.yml` | `merge_group` | 29 | 26 | 0 | 3 | 0 |
| 0 baseline | `9700x.yml` | `pull_request` | 80 | 72 | 6 | 2 | 0 |
| 2 (Phases 1-2) | `9700x.yml` | `pull_request` | 79 | 46 | 24 | 9 | 0 |
| 3 | `9700x.yml` | `pull_request` | 9 | 3 | 5 | 1 | 0 |
| 4 | `9700x.yml` | `pull_request` | 145 | 77 | 22 | 46 | 0 |
| 5 | `9700x.yml` | `pull_request` | 136 | 64 | 54 | 18 | 0 |
| 0 baseline | `build.yml` | `pull_request` | 30 | 19 | 1 | 10 | 0 |
| 4 | `build.yml` | `pull_request` | 2 | 1 | 0 | 1 | 0 |
| 5 | `build.yml` | `pull_request` | 5 | 3 | 0 | 2 | 0 |
| 0 baseline | `selfhost.yml` | `pull_request` | 30 | 30 | 0 | 0 | 0 |
| 4 | `selfhost.yml` | `pull_request` | 2 | 2 | 0 | 0 | 0 |
| 5 | `selfhost.yml` | `pull_request` | 9 | 8 | 0 | 1 | 0 |

## Wall latency of passing first attempts (minutes)

| Phase | Workflow | Event | n | min | p50 | p90 | max |
| --- | --- | --- | ---: | ---: | ---: | ---: | ---: |
| 0 baseline | `9700x.yml` | `merge_group` | 32 | 16.7 | 21.7 | 31.5 | 39.5 |
| 2 (Phases 1-2) | `9700x.yml` | `merge_group` | 14 | 23.6 | 27 | 33.6 | 37.4 |
| 3 | `9700x.yml` | `merge_group` | 5 | 24 | 26.5 | 27.5 | 27.5 |
| 4 | `9700x.yml` | `merge_group` | 17 | 25.6 | 26.6 | 29.2 | 39 |
| 5 | `9700x.yml` | `merge_group` | 26 | 16.9 | 20.2 | 22.2 | 23.9 |
| 0 baseline | `9700x.yml` | `pull_request` | 72 | 10.1 | 11.6 | 12.5 | 16.2 |
| 2 (Phases 1-2) | `9700x.yml` | `pull_request` | 46 | 10.4 | 11.9 | 13.2 | 28.3 |
| 3 | `9700x.yml` | `pull_request` | 3 | 12 | 12.2 | 13 | 13 |
| 4 | `9700x.yml` | `pull_request` | 77 | 8.7 | 10.9 | 12.7 | 20.9 |
| 5 | `9700x.yml` | `pull_request` | 63 | 7.9 | 10.5 | 11.7 | 13.6 |
| 0 baseline | `build.yml` | `pull_request` | 19 | 26.4 | 35.8 | 40.2 | 42.3 |
| 4 | `build.yml` | `pull_request` | 1 | 27.8 | 27.8 | 27.8 | 27.8 |
| 5 | `build.yml` | `pull_request` | 3 | 14.7 | 14.8 | 15.5 | 15.5 |
| 0 baseline | `selfhost.yml` | `pull_request` | 30 | 7.9 | 9.9 | 11.1 | 11.9 |
| 4 | `selfhost.yml` | `pull_request` | 2 | 8 | 8 | 9.5 | 9.5 |
| 5 | `selfhost.yml` | `pull_request` | 8 | 5.8 | 6.2 | 12.2 | 12.2 |

## Hosted runner time and jobs of passing first attempts (`9700x.yml`)

Runner-minutes sum each job that ran on a hosted runner; the rounded column rounds each job up to a whole minute first, as GitHub bills.

| Phase | Event | n | runner-min p50 | (min-max) | rounded p50 | (min-max) | jobs p50 | candidates p50 | throwaway p50 | (min-max) |
| --- | --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| 0 baseline | `merge_group` | 32 | 358.7 | 302.6-403.5 | 412 | 355-469 | 84 | 69 | 46 | 46-50 |
| 2 (Phases 1-2) | `merge_group` | 14 | 371 | 323-433.5 | 434 | 382-493 | 84 | 69 | 46 | 46-50 |
| 3 | `merge_group` | 5 | 337.8 | 328-369.3 | 391 | 382-434 | 78 | 63 | 42 | 42-46 |
| 4 | `merge_group` | 17 | 317.1 | 309.4-383.4 | 372 | 362-447 | 78 | 63 | 42 | 42-46 |
| 5 | `merge_group` | 26 | 311.4 | 253.3-377.8 | 365 | 304-446 | 78 | 63 | 42 | 42-50 |
| 0 baseline | `pull_request` | 72 | 48.9 | 44.8-55.1 | 63 | 59-69 | 22 | 12 | 8 | 8-8 |
| 2 (Phases 1-2) | `pull_request` | 46 | 45.6 | 42.3-66.2 | 61 | 57-82 | 22 | 12 | 8 | 8-8 |
| 3 | `pull_request` | 3 | 48.1 | 44.4-50.1 | 62 | 60-66 | 22 | 12 | 8 | 8-8 |
| 4 | `pull_request` | 77 | 40.4 | 32.9-52.8 | 55 | 49-67 | 22 | 12 | 8 | 8-8 |
| 5 | `pull_request` | 63 | 39.2 | 31.4-52.8 | 54 | 47-69 | 22 | 12 | 8 | 8-12 |

## Runs that failed at an artifact transfer

Every completed run of every outcome; a transfer failure is a failed step whose name says it downloads, uploads or publishes an artifact.

| Phase | runs | runs with a failed transfer step |
| --- | ---: | ---: |
| 0 baseline | 200 | 1 |
| 2 (Phases 1-2) | 137 | 0 |
| 3 | 16 | 0 |
| 4 | 174 | 0 |
| 5 | 179 | 0 |

## AVX-512 draw qualification of passing first attempts (`9700x.yml`)

Qualification counts the draws' probe artifacts (`-probe-L-C-yes*` against `-no`) over the whole sample.

| Phase | Event | n | probes | qualified | rate |
| --- | --- | ---: | ---: | ---: | ---: |
| 0 baseline | `merge_group` | 32 | 2241 | 1422 | 63.5% |
| 2 (Phases 1-2) | `merge_group` | 14 | 975 | 696 | 71.4% |
| 3 | `merge_group` | 5 | 324 | 219 | 67.6% |
| 4 | `merge_group` | 17 | 1083 | 730 | 67.4% |
| 5 | `merge_group` | 26 | 1670 | 1152 | 69% |
| 0 baseline | `pull_request` | 72 | 864 | 521 | 60.3% |
| 2 (Phases 1-2) | `pull_request` | 46 | 552 | 393 | 71.2% |
| 3 | `pull_request` | 3 | 36 | 26 | 72.2% |
| 4 | `pull_request` | 77 | 924 | 621 | 67.2% |
| 5 | `pull_request` | 63 | 760 | 522 | 68.7% |

## Auxiliary workflows inside passing first-attempt queue runs

Span: the first auxiliary job's start to the last one's end, for the runs whose change selected the workflow.

| Phase | Workflow | runs | span p50 (min) | (min-max) | runner-min p50 |
| --- | --- | ---: | ---: | ---: | ---: |
| 0 baseline | `build-pgo.yml` | 2 | 0.2 | 0.2-0.2 | 0.2 |
| 2 (Phases 1-2) | `build-pgo.yml` | 1 | 0.2 | 0.2-0.2 | 0.2 |
| 3 | `build-pgo.yml` | 1 | 0.2 | 0.2-0.2 | 0.2 |
| 4 | `build-pgo.yml` | 2 | 0.2 | 0.2-0.2 | 0.2 |
| 0 baseline | `build.yml` | 4 | 30.6 | 30-38 | 31.9 |
| 2 (Phases 1-2) | `build.yml` | 2 | 29 | 29-29 | 29.7 |
| 3 | `build.yml` | 1 | 25.6 | 25.6-25.6 | 26.5 |
| 4 | `build.yml` | 2 | 27.9 | 27.9-28.3 | 28.5 |
| 5 | `build.yml` | 2 | 15.5 | 15.5-16.9 | 36.9 |
| 0 baseline | `selfhost.yml` | 7 | 9.9 | 8.1-11 | 10.8 |
| 2 (Phases 1-2) | `selfhost.yml` | 1 | 9.1 | 9.1-9.1 | 10.2 |
| 3 | `selfhost.yml` | 2 | 8 | 8-9 | 8.8 |
| 4 | `selfhost.yml` | 2 | 7.4 | 7.4-17.6 | 8.4 |
| 5 | `selfhost.yml` | 2 | 5.7 | 5.7-10.9 | 6.7 |

## Artifact volume of passing first-attempt queue runs, from their logs

Every upload line ("Artifact NAME has been successfully uploaded! Final size is N bytes") of the run's job logs, so artifacts whose 1-day retention has expired still count.

| Phase | runs | artifacts p50 | (min-max) | GB p50 | (min-max) |
| --- | ---: | ---: | ---: | ---: | ---: |
| 0 baseline | 20 | 287 | 287-301 | 1.83 | 1.83-1.91 |
| 2 (Phases 1-2) | 14 | 287 | 287-313 | 2.06 | 1.96-2.06 |
| 3 | 2 | 279 | 279-291 | 1.64 | 1.64-1.65 |
| 4 | 16 | 266 | 266-292 | 1.59 | 1.59-1.69 |
| 5 | 26 | 266 | 266-312 | 1.59 | 1.59-1.69 |

Largest artifact families, mean MB per run:

| Family | 0 baseline | 2 (Phases 1-2) | 3 | 4 | 5 |
| --- | ---: | ---: | ---: | ---: | ---: |
| `compiler-objects-vector-memory-ON-N` | 369 | 387 | 373 | 370 | 370 |
| `compiler-objects-vector-address-ON-N` | 269 | 281 | 271 | 273 | 269 |
| `vector-product-ON-N-memory-H` | 177 | 198 | 194 | 192 | 191 |
| `vector-product-ON-N-address-H` | 138 | 150 | 148 | 147 | 146 |
| `compiler-objects-vector-thread-ON-N` | 130 | 139 | 135 | 133 | 133 |
| `vector-product-ON-N-thread-H` | 110 | 117 | 116 | 115 | 115 |
| `hosted-inputs-N-N-parent-objects-offline` | 78 | 104 | 104 | 104 | 104 |
| `vector-product-ON-N-none-H` | 88 | 90 | 89 | 86 | 86 |
| `libfuzzer-frontend-N` | 128 | 149 | 0 | 0 | 0 |
| `libfuzzer-elf-override-N` | 118 | 139 | 0 | 0 | 0 |
| `libfuzzer-crash-replay-proof-N` | 117 | 139 | 0 | 0 | 0 |
| `sanitizer-checker-memory-ON-N-H` | 57 | 56 | 53 | 53 | 53 |

## Transfer retries in the sampled queue runs

download-retry: `.github/actions/download-artifact-retry` (#4541) printed "Artifact download attempt N/3 failed" and retried. parent-retry: `tools/ci/parent-objects.sh` retried an ancestor archive download.

| Phase | runs read | download-retry | parent-retry |
| --- | ---: | ---: | ---: |
| 0 baseline | 20 | 0 | 0 |
| 2 (Phases 1-2) | 14 | 0 | 2 |
| 3 | 2 | 0 | 0 |
| 4 | 16 | 1 | 0 |
| 5 | 26 | 0 | 0 |

## Parent-object reuse by vector builders of the sampled queue runs

A builder is the item that compiles its configuration's compiler. Hits are ccache's remote-storage hits (the restored ancestor archive) over cacheable calls; build s sums the job's successful "Build ..." steps.

| Phase | Item | builders | used an ancestor | hits / cacheable | hit rate | build s p50 | (min-max) |
| --- | --- | ---: | ---: | ---: | ---: | ---: | ---: |
| 0 baseline | native n1 | 20 | 0 | 0 / 0 | - | 203 | 192-240 |
| 2 (Phases 1-2) | native n1 | 14 | 0 | 0 / 0 | - | 221 | 199-276 |
| 3 | native n1 | 2 | 0 | 0 / 0 | - | 185 | 185-221 |
| 4 | native n1 | 16 | 0 | 0 / 0 | - | 171 | 155-200 |
| 5 | native n1 | 26 | 0 | 0 / 0 | - | 169 | 150-212 |
| 0 baseline | native n2 | 20 | 0 | 0 / 0 | - | 204 | 179-260 |
| 2 (Phases 1-2) | native n2 | 14 | 0 | 0 / 0 | - | 229 | 193-281 |
| 3 | native n2 | 2 | 0 | 0 / 0 | - | 199 | 199-206 |
| 4 | native n2 | 16 | 0 | 0 / 0 | - | 175 | 149-207 |
| 5 | native n2 | 26 | 0 | 0 / 0 | - | 174 | 149-205 |
| 0 baseline | native n3 | 20 | 0 | 0 / 0 | - | 230 | 187-261 |
| 2 (Phases 1-2) | native n3 | 14 | 0 | 0 / 0 | - | 252 | 189-282 |
| 3 | native n3 | 2 | 0 | 0 / 0 | - | 207 | 207-228 |
| 4 | native n3 | 16 | 0 | 0 / 0 | - | 184 | 150-196 |
| 5 | native n3 | 26 | 0 | 0 / 0 | - | 187 | 149-229 |
| 0 baseline | native n4 | 20 | 0 | 0 / 0 | - | 233 | 202-303 |
| 2 (Phases 1-2) | native n4 | 14 | 0 | 0 / 0 | - | 248 | 196-328 |
| 3 | native n4 | 2 | 0 | 0 / 0 | - | 240 | 240-254 |
| 4 | native n4 | 16 | 0 | 0 / 0 | - | 193 | 158-247 |
| 5 | native n4 | 26 | 0 | 0 / 0 | - | 196 | 156-246 |
| 0 baseline | vector a1 | 20 | 16 | 218 / 588 | 37.1% | 371 | 44-428 |
| 2 (Phases 1-2) | vector a1 | 14 | 14 | 192 / 441 | 43.5% | 366 | 93-471 |
| 3 | vector a1 | 2 | 2 | 7 / 62 | 11.3% | 309 | 309-357 |
| 4 | vector a1 | 16 | 16 | 161 / 513 | 31.4% | 326 | 280-398 |
| 5 | vector a1 | 26 | 26 | 361 / 810 | 44.6% | 329 | 79-399 |
| 0 baseline | vector m1 | 20 | 18 | 245 / 588 | 41.7% | 313 | 43-367 |
| 2 (Phases 1-2) | vector m1 | 14 | 14 | 196 / 441 | 44.4% | 308 | 93-489 |
| 3 | vector m1 | 2 | 2 | 7 / 62 | 11.3% | 297 | 297-406 |
| 4 | vector m1 | 16 | 16 | 180 / 496 | 36.3% | 307 | 242-394 |
| 5 | vector m1 | 26 | 26 | 398 / 816 | 48.8% | 268 | 84-433 |
| 0 baseline | vector n1 | 20 | 0 | 0 / 0 | - | 219 | 207-272 |
| 2 (Phases 1-2) | vector n1 | 14 | 0 | 0 / 0 | - | 235 | 209-261 |
| 3 | vector n1 | 2 | 0 | 0 / 0 | - | 196 | 196-219 |
| 4 | vector n1 | 16 | 16 | 185 / 640 | 28.9% | 163 | 149-196 |
| 5 | vector n1 | 26 | 26 | 411 / 1040 | 39.5% | 158 | 36-205 |
| 0 baseline | vector t1 | 20 | 20 | 302 / 760 | 39.7% | 180 | 39-198 |
| 2 (Phases 1-2) | vector t1 | 14 | 13 | 190 / 567 | 33.5% | 180 | 54-240 |
| 3 | vector t1 | 2 | 2 | 7 / 80 | 8.8% | 163 | 163-199 |
| 4 | vector t1 | 16 | 16 | 178 / 640 | 27.8% | 176 | 160-227 |
| 5 | vector t1 | 26 | 26 | 406 / 1040 | 39% | 169 | 34-197 |

## Fuzz campaigns of the sampled queue runs

Each libFuzzer "Done N runs" line with the seed it reported; the ELF column counts the campaigns whose log showed the ELF import's entry.

| Phase | runs read | campaigns | runs each | seeds | ELF entry | jobs |
| --- | ---: | ---: | --- | --- | ---: | ---: |
| 0 baseline | 20 | 40 | 10000 | 133 | 20 | 40 |
| 2 (Phases 1-2) | 14 | 28 | 10000, 10001 | 133 | 14 | 28 |
| 3 | 2 | 4 | 10000 | 133 | 2 | 2 |
| 4 | 16 | 32 | 10000 | 133 | 16 | 16 |
| 5 | 26 | 52 | 10000 | 133 | 26 | 26 |

## Inventory headings executed by each configuration of the sampled queue runs

Distinct headings the parallel runner reported (passed, skipped by policy or failed) across a configuration's shards, per run: min-max over the sample.

| Phase | runs | native none | vector none | address | thread | memory |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| 0 baseline | 20 | 176-176 | 176-176 | 176-176 | 176-176 | 176-176 |
| 2 (Phases 1-2) | 14 | 169-177 | 169-177 | 169-177 | 169-177 | 169-177 |
| 3 | 2 | 169-169 | 169-169 | 169-169 | 169-169 | 169-169 |
| 4 | 16 | 165-169 | 165-169 | 165-169 | 165-169 | 165-169 |
| 5 | 26 | 165-165 | 165-165 | 165-165 | 165-165 | 165-165 |

## Critical path of passing first-attempt queue runs

The last job to end in each run, leaving out the qualification and record jobs that wait for all the others:

| Phase | runs | vector row | build.yml | fuzz row | native row | other |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| 0 baseline | 32 | 25 | 4 | 3 | 0 | 0 |
| 2 (Phases 1-2) | 14 | 13 | 1 | 0 | 0 | 0 |
| 3 | 5 | 4 | 1 | 0 | 0 | 0 |
| 4 | 17 | 15 | 2 | 0 | 0 | 0 |
| 5 | 26 | 22 | 0 | 3 | 1 | 0 |

When each vector configuration's last item ended, minutes after the run's creation (p50 over the runs whose logs were read), and how often each configuration ended last:

| Phase | runs | none | address | thread | memory | last: address | thread | memory | none |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| 0 baseline | 20 | 11.9 | 21 | 18.7 | 18.3 | 17 | 2 | 1 | 0 |
| 2 (Phases 1-2) | 14 | 13.5 | 25.8 | 24.6 | 22 | 6 | 7 | 1 | 0 |
| 3 | 2 | 11.8 | 22.9 | 23.3 | 21.7 | 0 | 2 | 0 | 0 |
| 4 | 16 | 12.3 | 25.4 | 24.7 | 21.6 | 11 | 5 | 0 | 0 |
| 5 | 26 | 10.4 | 17.8 | 18.1 | 17.5 | 12 | 8 | 6 | 0 |
