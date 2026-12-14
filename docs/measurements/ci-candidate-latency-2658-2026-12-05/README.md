# Merge-queue latency and runner time, December 5, 2026

## Passing candidate

The first attempt for merged PR #4188 passed in **14m32s and 323 separately rounded runner-minutes**, including Integration qualification and Coverage record. Both numbers beat the issue's limits of 16m24s and 481. The issue's reference predates the December 5 controls and includes work by other contributors between the two runs. [Qualifying run](https://github.com/buster14a/buster/actions/runs/47562753143) · [Issue reference](https://github.com/buster14a/buster/actions/runs/43481767714) · [All accounting records](criterion-methods.tsv)

| Complete workflow | Wall | Runner-minutes, summed | Runner-minutes, each job rounded up |
| --- | ---: | ---: | ---: |
| Issue reference | 33m17s | 962.52 | 1,024 |
| Qualifying candidate | 14m32s | 270.02 | 323 |
| Reduction | 56.3% | 71.9% | 68.5% |

Using the issue's earlier endpoint, through the last verdict before the two final jobs, the same comparison is 32m47s to 14m00s and 962.10 to 269.57 summed runner-minutes. All 84 executed jobs on the qualifying candidate succeeded. The five correctness rows each dealt all 172 inventory headings exactly once across four shards at O3. There were 852 passes, eight existing policy skips, zero failures and zero commands left unstarted. Every heading's outcome matched #4185. Each instrumented shard passed its fatal, symbolized detector probes. The qualification job accepted native, all four vector configurations, and the fuzz row. This ordinary cost-table change selected no auxiliary workflows. The adjacent #4186 candidate selected build and self-host checks and took 33m50s and 449 rounded runner-minutes. [Coverage by shard and detector](qualified-candidate-coverage.tsv) · [All selected jobs](qualification-jobs.tsv) · [Adjacent queue run](https://github.com/buster14a/buster/actions/runs/47560821089)

All three sanitizer owners reused compiler objects from passing run #4185, two first-parent links away. ASan and MSan each hit 28 of 28 cacheable calls and TSan hit 37 of 37. Both helpers verified the current instrumented IR and native build graph, and both owners accepted the resulting checker. The checker steps took 3s for ASan and 4s for MSan. TSan verified the baked tables on independent start 23. MSan verified them on start one. In the previous #4186 run, the selected ancestor preceded a build-graph change, and every cacheable call compiled. [Compiler-object receipts](parent-object-queue.tsv) · [Checker receipts](linked-checker-queue.tsv) · [Timed steps](qualification-steps.tsv) · [Verified hosted tool cache](queue-verified-tools.tsv)

Against the first December 5 control, 170 common TSan headings on EPYC 9V45 used 9,863.5 CPU-seconds before and 7,334.2 after. The 170 common MSan headings on that model went from 7,614.7 to 5,671.2. The ASan comparisons cover 22 common headings on EPYC 9V45 and 64 on EPYC 9V74, down 19.1% and 10.9%. Against the issue's older reference, the 59 common TSan headings on EPYC 9V45 fell 29.2%, while 56 common plain-vector headings on EPYC 9V74 grew 4.0%. The final fuzz and vector verdicts arrived 840s and 834s after creation. Within the correctness work, TSan finished last, followed by ASan and MSan. The individual job and command timings identify those costs for future work. [Matched CPU models and headings](same-model-command-totals.tsv) · [Per-command timings](qualification-commands.tsv) · [Product pickup timings](later-product-publication-to-use.tsv)

A second independent first-attempt queue candidate, #4190, passed both thresholds in **15m49s**, with **294.25 summed runner-minutes and 352 rounded**. It also ran the selected self-host workflow. All 91 executed jobs succeeded. Each of the 172 inventory headings in each of the five configurations had the same outcome as #4188. The official gate recorded complete coverage. This run verified all 93 cacheable sanitizer compiler inputs against a passing producer four first-parent links away. [Second queue run](https://github.com/buster14a/buster/actions/runs/47563892160) · [Per-job accounting](criterion-methods.tsv)

## Baseline and accounting

The issue's reference run took 32.8 minutes and 962 runner-minutes. Its 106 jobs through the last vector verdict took 1,967 seconds wall and 962.10 total job-minutes. Including Integration qualification and Coverage record gives 1,997 seconds from workflow creation to completion, 962.52 job-minutes and 1,024 if each executed job is rounded up separately. This report uses the stricter acceptance limits of 984 seconds for the entire workflow and 481 separately rounded job-minutes. [Baseline jobs](baseline-job-timings.tsv) · [Both accounting methods](criterion-methods.tsv)

Four of the five successive baseline candidates below took 1,401–1,467 seconds and 430–440 rounded job-minutes. The candidate that also checked fresh, incremental, failed and switched builds took 2,026 seconds and 508 rounded job-minutes. [Issue #2658](https://github.com/buster14a/buster/issues/2658) · [Original run](https://github.com/buster14a/buster/actions/runs/43481767714)

| Passing queue run | Wall | Sum of rounded job minutes | Potential preparation overlap |
| --- | ---: | ---: | ---: |
| [47512925047](https://github.com/buster14a/buster/actions/runs/47512925047) | 24m 27s | 439 | 11 s |
| [47512966769](https://github.com/buster14a/buster/actions/runs/47512966769) | 23m 45s | 430 | 17 s |
| [47512968475](https://github.com/buster14a/buster/actions/runs/47512968475) | 33m 46s | 508 | 19 s |
| [47513710657](https://github.com/buster14a/buster/actions/runs/47513710657) | 23m 21s | 433 | 19 s |
| [47514021872](https://github.com/buster14a/buster/actions/runs/47514021872) | 23m 43s | 440 | 33 s |


The original run's vector inventories and the December 5 controls provide two references for CPU-model comparisons. For each sanitizer, CPU model and reference, the comparison includes command headings that occur once on that model in both runs. The totals are child CPU-seconds summed over those headings. Counts can vary with the hardware draw and inventory changes. On #4164, 170 common TSan headings on EPYC 9V45 used 7,439.9 CPU-seconds versus 9,863.5 on the first December 5 control. The 170 common MSan headings used 5,757.6 versus 7,614.7. [Original vector commands](baseline-vector-commands.tsv) · [Matched CPU-model totals](same-model-command-totals.tsv)

## Test work by sanitizer

Average CPU seconds per candidate, summing every part of each command family. The runner reports child CPU for commands run in parallel. Each command record includes its actual CPU model. Each candidate uses a mixture of runner models. [Per-command data](commands.tsv) · [Per-step data](vector-steps.tsv)

| Family | Address | Memory | Thread |
| --- | ---: | ---: | ---: |
| Semantic driver diagnostics and emission against Clang | 1,729 | 2,140 | 2,741 |
| Typed postorder checking and source fixtures | 654 | 768 | 1,129 |

## Verified first-parent build reuse

Of 240 passing merge-group workflows returned from December 1 through collection on December 5, local Git could resolve 234 first parents. For 233, the parent had a passing workflow in the same window. Only 44 of those parents had finished when the child started. At 150 seconds after each child's creation, 52 parents had finished. In the five baselines, all 15 address, thread and memory sanitizer build steps started 1,013–1,368 seconds before their first parent finished. [Queue parents](candidate-parents.tsv) · [Sanitizer builders](builder-parents.tsv)

As a sensitivity check, subtract the complete thread-sanitizer build step's duration from the last thread shard's completion time, relative to workflow creation. The resulting 988–1,200 seconds already exceed 984 seconds in all five candidates, even granting an instantaneous build and omitting final qualification. This replay holds other scheduling constant. [Per-run calculation](thread-lower-bound.tsv)

## Measurement method

The Actions workflow-runs endpoint for `9700x.yml` supplies the merge-group SHA, creation, and update times. Use the job and step timestamps from the matching attempt’s jobs endpoint. A shell step can run quietly after its last log line, so the step log alone can undercount its duration. The five baselines above are attempt 1. Compute wall as workflow update minus creation. Sum elapsed seconds over all non-skipped jobs for the unrounded measure. Round each job up independently to minutes before summing for the historical runner-minute comparison. These elapsed-time estimates include self-hosted jobs. [Workflow totals](baseline.tsv) · [All job timestamps](jobs.tsv)

For the overlap replay, take the smaller of the preparation job duration and the time from the later of selector and evidence completion to measurement-policy completion. Actual scheduling and runner dispatch can alter the result. PR #4142 makes this overlap possible. [Workflow change](https://github.com/buster14a/buster/pull/4142)

To reproduce the first-parent calculation, request all pages of `actions/workflows/9700x.yml/runs` with `event=merge_group`, `status=success` and `created=2026-12-01..2026-12-05`. Resolve each candidate's first parent with `git rev-parse <head-sha>^1` and join to the passing workflow by exact SHA. A positive parent lead means the parent finished before the child started. Later queries for this date range include later candidates. For job-level evidence, request all pages of `actions/runs/<run>/attempts/1/jobs` and the archive from `actions/runs/<run>/attempts/1/logs`. For vector commands, use the job's selected `BUSTER_VECTOR_ITEM`, recorded CPU model and inventory's “passed in … s, … s of CPU” lines. The same draw candidate number occurs in several matrices, so match the full matrix name when joining a sanitizer job.

## Local compiler comparison

With Clang 23.1.4, vector Release, MemorySanitizer, origin tracking level 2 and `-O3`, the checker and driver kept the same check counts with zero failures. Each command ran pinned to a single logical CPU of the same EPYC 9V74. Several tests ran on separate CPUs at once. The driver used the in-process mode and the same pinned Clang server. These local compiler builds used whole-unit native code generation. Hosted queue and 9700X measurements use the separately built products from those environments. [Local observations](local-msan.tsv) · [Compiler PR #4146](https://github.com/buster14a/buster/pull/4146)

| Command | Baseline wall | PR wall | Checks in each |
| --- | ---: | ---: | ---: |
| Typed checker part 6/8 | 194.9 s | 144.0 s | 91,095 |
| Semantic driver part 2/16 | 55.2 s | 40.8 s | 13,695 |
| Semantic driver part 8/16 | 169.9 s | 61.2 s | 13,099 |
| Semantic driver part 13/16 | 176.2 s | 67.1 s | 19,325 |

Run `test-checker --seed 133 --part 6/8` or `test-checker-driver --executable "$compiler" --in-process --clang-server "$server" --part N/16` from the checkout. Use the same official Clang on PATH and its `clang -print-resource-dir` as `BUSTER_CLANG_RESOURCE_DIR`, set `BUSTER_ORACLE_CACHE=check`, and time the command with `taskset -c CPU`. The interleaved target-version spot check also produced byte-identical ELF objects, SHA-256 `4d9979fe63ddb7e3c413d4a929282f89bf45d1057546b6cc19e04a937c0c0db2`. It included two interleaved multiversioned functions, a target-clones function and 600 ordinary target-attributed declarations.

## Ryzen 7 9700X comparison

On the locked Ryzen 7 9700X, ThreadSanitizer checker part 6/8 took 107.303 seconds before and 63.948 seconds after the change. Driver part 8/16 took 71.191 seconds before and 30.745 seconds after. Both revisions passed all 91,095 checker and 13,099 driver checks. Each observation used the same four logical CPUs (4,12,5,13), Clang 23.1.4, vector Release, ThreadSanitizer and `-O3`. Both compilers used the normal parallel native build. The driver used the same verified Clang 23.1.4 server built from the pinned LLVM release. The host's trimmed tool installation omits the static Clang archives needed to link that server locally. [Raw timings](9700x-tsan.tsv)

## Passing merge-queue qualification

| Merged change | Passing queue run | Wall | Job-minutes | Sum of rounded job-minutes | Actual policy and tools overlap |
| --- | --- | ---: | ---: | ---: | ---: |
| [#4142](https://github.com/buster14a/buster/pull/4142) | [47519286940](https://github.com/buster14a/buster/actions/runs/47519286940) | 23m02s | 377.77 | 429 | 14 s |
| [#4146](https://github.com/buster14a/buster/pull/4146) | [47521496113](https://github.com/buster14a/buster/actions/runs/47521496113) | 23m06s | 379.47 | 431 | 30 s |

Both workflows passed under 481 rounded job-minutes. Their walls exceeded 16m24s by 398 and 402 seconds. On the second run AddressSanitizer item 1 drew an EPYC 9V74, built the compiler and Clang oracles in 507 seconds and ran its suite in 624 seconds. That item finished last among the correctness producers. MemorySanitizer item 1 drew an EPYC 9V45 and spent 491 seconds building and 522 seconds in its suite. The thread and memory owners’ separate main.c compiles took 91 and 55 seconds. [Totals](qualification.tsv) · [Jobs](qualification-jobs.tsv) · [Step timings](qualification-steps.tsv)

The table compares only inventory headings that ran on the same CPU model in both candidates. Each cell sums the runner-reported CPU seconds for those matching headings. The CPU mix differed between the two runs.

| Sanitizer | CPU model | Command family | Matched headings | Before #4146 | With #4146 |
| --- | --- | --- | ---: | ---: | ---: |
| Address | EPYC 9V74 | Semantic driver | 8 | 716.6 | 474.1 |
| Address | EPYC 9V74 | Typed checker | 3 | 194.7 | 190.0 |
| Thread | EPYC 9V45 | Semantic driver | 13 | 2,152.2 | 1,366.7 |
| Thread | EPYC 9V45 | Typed checker | 8 | 874.5 | 739.1 |
| Memory | EPYC 9V45 | Semantic driver | 17 | 2,155.8 | 1,352.8 |
| Memory | EPYC 9V45 | Typed checker | 8 | 764.2 | 686.0 |

Join by sanitizer, CPU model and inventory heading between the two runs. The semantic-driver family includes the heading that exercises differential mode. [Per-command data](qualification-commands.tsv)

## Recalibrating shard costs after #4146

The first two consecutive passing candidates containing #4146 supplied the training logs (47521496113 and 47521497233). The next two passing candidates supplied independent holdouts (47522122467 and 47522745624). All four ran the five active rows with four items each. The new deal shortened the predicted longest shard in all ten row/holdout pairs. The largest reductions were 81.2 and 111.0 seconds for ASan, 43.1 and 21.1 for MSan, and 114.9 and 11.1 for TSan. Each comparison uses the same held-out command times for both schedules. Actual workflow time also includes builds, transfers, dispatch and final qualification. [Held-out results](recalibrated-shards.tsv)

Use the whole-job text logs in each run's attempt 1 log archive. Select the twenty correctness candidates that recorded both a selected vector item and a passing test inventory, including the native plain row. Run `costs collect --tests tools/ci/correctness.tests --output TRAIN LOG...` with the first two runs’ forty logs. Repeat separately with the twenty logs from each held-out run to produce HOLDOUT. For each of the five common cost files, run `costs plan --tests tools/ci/correctness.tests --costs HOLDOUT/ROW.costs --deal DEAL/ROW.costs --shards 4` using first the checked-in costs at `78e19d727`, then TRAIN.

## Same-run checker build experiment

On the locked Ryzen 7 9700X, with Clang 23.1.4, four jobs on CPUs 4,12,5,13 and the queue’s explicit vector MSan Release settings (`-O3`, `BUSTER_DEBUG_INFO=0`, `BUSTER_LINKER=lld`), a fresh complete compiler took 291.0 seconds in Ninja. The checker-only native target took 195.6 seconds in a separate clean tree at the same path. Finishing that tree after the checker had been built took another 158.5 seconds of Ninja time. The two builds produced identical configuration records, checker IR and native objects, and complete compilers. A preliminary 293.6-second full build used different linker/debug settings and is excluded from this comparison. [Build timings](9700x-msan-build.tsv)

The checker-only target was `Release/codegen/main_unit_checker/native.o`. Both complete builds used target `compiler`. The output SHA-256 values were `bd0528038a62344d8edad956e46ffc3997dc0ce90a5c5c28d6f5a7113553292e` for the IR, `cd45d480d04132879e7b3b669dd078b891b0b92735ac2e59deaae93638e9d923` for the native object and `5f7a238254dd345b599aaca24d3ee8b343671bc216ccfcd9314bdb6945c0ccde` for the compiler. These are isolated stage timings. The hosted owner also generates checker IR independently, verifies the toolchain and downloads the object. Its complete elapsed time requires a real queue run. [Implementation](https://github.com/buster14a/buster/pull/4152)

## AddressSanitizer checker build and late MSan delivery

On the locked Ryzen 7 9700X, the ordinary clean vector ASan compiler took 261.3 seconds in Ninja. With the verified checker handoff, the owner’s fresh link inputs and its independently instrumented checker IR took 196.1 seconds. Verification at the Ninja edge and the final link took 1.2 seconds. The isolated donor took 194.6 seconds. Each stage ran separately on CPUs 4,12,5,13 with four build jobs, Clang 23.1.4, Release, sanitizer optimization level 3, debug info disabled and LLD. The two complete compilers had the same SHA-256, `ec54ff65b79af1a20be8645403f8be2337657df1a55879baa7e0c922646758d9`. Running the branches separately isolates the compilation stages. Actions transfer and identity checking add time in the actual distributed run. [Stage timings](9700x-asan-build.tsv) · [PR #4155](https://github.com/buster14a/buster/pull/4155)

The first passing queue candidate with the recalibrated costs took 21m33s and 417 per-job rounded runner-minutes (367.65 unrounded). Its MSan owner spent 295 seconds on the other link inputs and its own checker IR. It finished looking for the helper at 13:44:27 UTC. The donor published at 13:44:50. The owner completed its local fallback at 13:47:10, 163 seconds after the lookup ended. MSan item 2 finished last. In #4155 the owner continues checking for the exact artifact while Ninja builds its local fallback. [Queue run](https://github.com/buster14a/buster/actions/runs/47525958323) · [Workflow totals](qualification.tsv) · [Job steps and CPU models](qualification-steps.tsv)

## First hosted same-run handoffs

The passing #4152 candidate took 33m30s and 463 rounded job-minutes. Changing the build system selected the separate fresh/incremental build regression, which determined that workflow’s wall time. The MSan EPYC 9V45 owner received and verified its donor’s object. The owner spent 351 seconds from starting the other inputs through finishing its compiler and Clang oracles. The preceding #4146 EPYC 9V45 owner spent 491 seconds on its ordinary build and oracles. [#4152 queue run](https://github.com/buster14a/buster/actions/runs/47525627798) · [Per-step data](qualification-steps.tsv)

The two consecutive ordinary candidates after #4153 both received their MSan donor’s object. The #4128 and #4130 MSan owners, also EPYC 9V45, finished in 340 and 318 seconds by the same definition. The whole candidates took 20m43s and 406 rounded job-minutes, and 21m48s and 415 rounded job-minutes. AddressSanitizer item 4 finished last on both. Both ran on EPYC 9V74, with suites of 572 and 577 seconds. [#4128 queue run](https://github.com/buster14a/buster/actions/runs/47526609788) · [#4130 queue run](https://github.com/buster14a/buster/actions/runs/47526638316) · [Totals](qualification.tsv)

## Cold Tier 1 table generation

The vector MSan profile sampled user CPU every millisecond while the first 48 numeric c-testsuite entries ran at Tier 0 and Tier 1. Of 11,248 samples, 1,629 landed in MemorySanitizer's memory-range check. The return addresses of 1,182 of those samples mapped to the Tier 1 generator's binary transition loop. PR #4159 indexes normalized states and preserves the grammar's rule order while looking up candidate rules.

The reference compiler was built from `30c686262ca4468341133123e15272b6f3797edc`. The updated compiler was built from `9311b66d3d8e0b0f7f4d0818336fd13b40e1cca7`. Both rebuilt the 9,245,568-byte backend section twice under MSan. Across the two executables, all 13 BURS data symbols matched byte for byte, including the state rules, the operator maps and the transition pool. Both selection manifests had SHA-256 `9813f9c93e3fced9558db4bae30361b8dcb3ed3b8d0bb989b88220b709a50b12` and 1,553,425 checks with zero failures. The 48-program assembly sample passed all 96 round trips and 477 checks on each build. These checkouts differ in other source changes and build settings, so their timings do not isolate this patch. [Table digests](tier1-generator-tables.tsv) · [Compiler PR #4159](https://github.com/buster14a/buster/pull/4159)

On the locked Ryzen 7 9700X, the same source tree and vector MSan Release configuration ran in before/after/after/before order on CPUs 4,12,5,13. Forty-eight fresh Tier 1 compiles of a small C file fell from 3.522–3.543 s to 1.221–1.222 s. The first 48 c-testsuite entries at both tiers fell from 22.011–22.384 s to 15.112–15.764 s. The emitted object and complete selection manifest matched. The comparison used the 9700X's existing #4146 source, with only the generator patch changed between products. [All 12 timings and product digests](9700x-tier1-generator.tsv)

## ASan and MSan handoffs in the queue

The #4155 candidate passed in 37m38s and 455 rounded runner-minutes. Its changes selected the separate full build-regression job. The next ordinary candidate, #4133, passed in 22m05s and 413 rounded runner-minutes. Both owners logged Ninja verifying the sanitizer checker's optimized IR and native code. On #4133, the ASan owner's build of the final compiler and Clang tools took 12 s on EPYC 9V74, and the MSan owner's took 9 s on EPYC 9V45. TSan items 2, 3 and 4 ran their correctness inventories in 862, 868 and 863 s on EPYC 9V74. [#4155 run](https://github.com/buster14a/buster/actions/runs/47528938703) · [#4133 run](https://github.com/buster14a/buster/actions/runs/47529802450) · [Per-job and per-command receipts](qualification-commands.tsv)

## Indexed generator in the queue

The #4159 merge group passed in 18m11s with 386 rounded runner-minutes. The next two ordinary passing candidates took 20m10s with 404 rounded minutes (#4135) and 19m02s with 394 (#4144). On EPYC 9V74, TSan item 2's complete c-testsuite assembly-output command took 321.7 seconds wall and 251.8 seconds CPU before #4159 (#4133). It took 256.7 seconds wall and 185.8 seconds CPU on #4135. The same command on EPYC 9V45 took 226.7 seconds wall and 165.3 seconds CPU on #4159, and 215.7 seconds wall and 155.9 seconds CPU on #4144. These are measurements of actual queue commits, which include other changes and different CPU draws. [Workflow totals](qualification.tsv) · [Per-command CPU models and times](qualification-commands.tsv)

## Verified tables in sanitizer PIEs

The locked Ryzen 7 9700X ran the vector Release builds of both sanitizers at `-O3` on CPUs 4,12,5,13. Each comparison used the same link, with the original cold ELF and its published table-initialized ELF in cold/baked/baked/cold order. A fresh instrumented process verified the 9,145,920 table bytes at a different load address. Each assembly observation checked the first 48 numeric c-testsuite cases at both tiers. All 96 round trips and all 477 checks passed. Both products of each pair emitted the same small object, SHA-256 `1fc006c62668675c78c07ccccfee0b91b72d7394ddb2dbe256ae0ed51ad6304d`. The 9700X source included the indexed Tier 1 generator in both products.

| Workload | MSan cold | MSan baked | TSan cold | TSan baked |
| --- | ---: | ---: | ---: | ---: |
| 48 fresh Tier 1 compiles | 1.221–1.226 s | 0.284–0.286 s | 1.597–1.617 s | 0.402–0.417 s |
| 48 assembly cases at both tiers | 14.880–14.990 s | 3.729–3.763 s | 14.946–15.063 s | 4.799–4.850 s |

The two executable SHA-256 values in each row identify the cold link and the product after rewriting the tables and build ID. The raw observations include wall, user and system time. [All 16 timings](9700x-pie-tables.tsv) · [Compiler PR #4160](https://github.com/buster14a/buster/pull/4160)

## First two ordinary candidates with PIE baking

The #4148 merge group passed in 18m48s with 390 rounded job-minutes. Its MSan owner verified baked tables and its TSan owner reported the same load address and selected cold tables. The next group, #4161, passed in 19m09s with 388 rounded job-minutes. Both instrumented owners in that group selected cold tables for the same reason. The last vector jobs were ASan items on EPYC 9V74 in both workflows. The 16m24s latency goal remained open. [#4148 run](https://github.com/buster14a/buster/actions/runs/47535986021) · [#4161 run](https://github.com/buster14a/buster/actions/runs/47535987697) · [CPU models and timings](qualification-steps.tsv)

## First-parent compiler objects on the 9700X

On the locked Ryzen 7 9700X, clean build directories at the same path built the vector TSan Release compiler with Clang 23.1.4, four jobs on CPUs 4,12,5,13, optimization level 3, LLD and debug info disabled. The producer took 109.7 s in Ninja. It verified all 35 reusable objects against the product and exported a 98,821,192-byte directory in 0.554 s. In uncached/restored/restored/uncached order, the complete compiler took 108.0, 42.8, 42.6 and 107.5 s in Ninja. Both restores hit all 35 records and compiled the two unsupported inputs locally. These are isolated compiler builds. Queue dispatch, archive transfer, tool installation and the test inventory contribute separately to a hosted candidate. [Timing and compiler digests](9700x-parent-objects.tsv) · [PR #4167](https://github.com/buster14a/buster/pull/4167)

Both restored compilers and links matched the producer byte for byte. All 19 CMake unit outputs matched across all five builds. The two independent uncached builds produced identical partition bitcode but different native code for backend partition 5, so their final ELF digests differed. The producer also differed from the first uncached build in checker partition 4. Every retained published compiler passed the table self-check. The source was `b8076050b9d9c945c01a8ef593cfcdbc74fdb383` in every trial. [Per-object SHA-256 receipts](9700x-parent-object-digests.tsv)

The #4160 merge group passed in 36m47s with 444 rounded job-minutes. Its CMake change selected the additional fresh-build regression, which determined the workflow duration. The next ordinary groups #4165 and #4163 passed in 19m06s/391 and 19m26s/393. Both selected cold tables on both PIE owners. Together with #4148 and #4161, these four ordinary candidates met the throughput target and missed the wall target by 144–182 seconds. [#4160 queue run](https://github.com/buster14a/buster/actions/runs/47535985093) · [#4165 queue run](https://github.com/buster14a/buster/actions/runs/47537645353) · [#4163 queue run](https://github.com/buster14a/buster/actions/runs/47537684915) · [Workflow totals](qualification.tsv)

## ASan shard costs after the startup changes

The next ASan cost table used the first three passing queue groups containing the indexed generator (47532525979, 47532612866 and 47534108847). Four subsequent ordinary candidates supplied held-out command times. The trained table reduced the predicted slowest ASan shard in all four, by 21.7, 11.8, 25.9 and 24.7 seconds. For each comparison, `costs plan` received the same held-out measurements, four shards and the same inventory. Only the deal file changed. These predictions cover the suite and the first shard's measured extra work. They exclude product preparation and dispatch. [Held-out results](asan-held-out-shards.tsv) · [CPU model and command timings](qualification-commands.tsv)

## Independent verifier and hosted first-parent producer

The locked 9700X ran the original and independent post-link verifiers in direct/independent/independent/direct order, for each sanitizer on the same freshly linked PIE. Every run used CPUs 4,12,5,13, checked the complete section at a different load address and reproduced the same published compiler for its row. All four independent trials succeeded on their first start. The original source-compile and assembly workload timings are above. [Eight post-link timings and digests](9700x-independent-verifier.tsv) · [Compiler PR #4171](https://github.com/buster14a/buster/pull/4171)

The first ordinary merge group after the first-parent object implementation, #4151, started while its parent was still running. All five builders selected local compilation. The ASan and MSan owners verified 26 records each and the TSan owner verified 35. The queue passed in 21m59s and 409 rounded runner-minutes. TSan item 3 on EPYC 9V74 finished last among the correctness jobs. Its suite took 849 s. [#4151 queue run](https://github.com/buster14a/buster/actions/runs/47539585090) · [Per-row source and object counts](parent-object-queue.tsv) · [Complete workflow totals](qualification.tsv)

The MSan assembly-output inventory command on EPYC 9V45 took 65.2 and 70.0 s wall (41.4 and 44.7 s CPU) on the two ordinary candidates whose builders verified the baked tables, #4148 and #4151. The three ordinary candidates that retained cold tables took 137.8–150.4 s wall and 98.8–107.1 s CPU on the same model. Each is the complete command on its own tested queue revision. [Per-command measurements](qualification-commands.tsv)

## First-parent history and independent PIE verification on the queue

The first ordinary merge group with the independent verifier, #4168, passed in 20m26s and 396 rounded runner-minutes. MSan verified the tables on the second start. TSan retained cold tables after all eight processes loaded at the baker's address. The five object-cache participants had an unpassed immediate parent and compiled locally. ASan took 418 s from the start of the other inputs to completion of the owner's compiler on EPYC 9V74. ASan item 4 on the same model ran its inventory in 589 s and finished last. [Workflow](https://github.com/buster14a/buster/actions/runs/47540900934) · [Per-row receipts](parent-object-queue.tsv) · [Timings and CPU models](qualification-steps.tsv)

Among the 234 historical queue commits with available parent data, 220 could reach an already passing commit from the sample within eight first-parent links at dispatch, with a passing run less than one day old. Forty-three matched at one link. This retrospective is limited to ancestors represented in the sample. The earlier immediate-parent count above included a matched run outside that set. An eligible source can still miss on changed compiler inputs. A local replay of #4173's commit at 16:43 UTC resolved all three GitHub artifact IDs and digests for passing #4172 at distance two in 2.528 seconds. This timed preparation and metadata lookup. Hosted object downloads and compiler cache hits are measured separately. [Historical source and distance by commit](queue-ancestor-history.tsv) · [Real lookup receipts](ancestor-lookup.tsv)

## Recovery fixtures and the Clang server

The complete vector ASan runtime-fixture contract suite ran four times on the exclusively locked Ryzen 7 9700X with CPUs 4,12,5,13. Only the Clang oracle for the three explicit-root recovery invocations varied. The standalone Clang trials took 29.603 and 29.500 s, and the two server trials took 21.721 and 21.681 s. Each run passed all 128 checks, including the missing source and the restored source. The same compiler and fixture tree served every trial. [CPU and wall times with digests](9700x-recovery-fixture.tsv)

The #4167 and #4171 queue groups passed in 43m40s/464 rounded runner-minutes and 32m29s/445. Both selected the additional fresh-build regression. The ordinary #4172 and #4166 groups passed in 19m35s/395 and 21m03s/407. Their parents were still running when preparation looked for compiler objects. In both groups the MSan builder verified the tables on start one. TSan verified on starts eight and six, respectively. On EPYC 9V45, the complete TSan assembly-output check took 114.9 and 119.3 s (70.8 and 72.4 s CPU). On the same model with cold tables it took 223.8 and 202.2 s (162.5 and 147.0 s CPU) in #4171 and #4168. These are separate tested queue commits. [#4172 run](https://github.com/buster14a/buster/actions/runs/47541742994) · [#4166 run](https://github.com/buster14a/buster/actions/runs/47541825657) · [Per-command CPU and wall times](qualification-commands.tsv) · [Builder decisions](parent-object-queue.tsv)

## Thread and memory sanitizer shard costs after independent table verification

The three training merge groups were #4171 (47540855736), #4168 (47540900934) and #4172 (47541742994). Each contributed its four per-command logs per row to the existing CPU-normalized cost generator. In these runs MSan verified the precomputed tables three times and TSan once. Holding each later candidate's command times fixed, the resulting four-shard assignment reduced the predicted slowest MSan shard by 24.8–46.7 s and the slowest TSan shard by 14.5–56.3 s across the three subsequent candidates #4166, #4173 and #4154. Each prediction uses only that candidate's log costs to score both deals. The workflow duration also includes setup, compilation and the other configurations. [All six comparisons](pie-held-out-shards.tsv)

## Reusing compiler objects across a changed checker

On the locked 9700X, passing queue commit b29ebbdc (#4172) produced 35 verified vector TSan records. Two first-parent links away, 6570ebc (#4173) includes #4166's checker changes. Clean and restored builds alternated in direct/restored/restored/direct order, each in a fresh directory at the same path with Clang 23.1.4 and four jobs on CPUs 4,12,5,13. The compiler, CMake/Ninja trees, build-rule revisions and the installed Arch package versions were bound into the same extra-input digest on both revisions.

Both restored builds hit 19 of 35 eligible records, missed 16 and compiled two unsupported inputs directly. Ninja took 109.5, 93.4, 92.8 and 109.3 s. User CPU fell from 401.6–402.0 s to 243.2–243.6 s. The four consumer builds produced the same 19 CMake unit outputs and passed the independent baked-table check. The first restored executable's digest differed from the other three. Both that restored compiler and the first direct compiler passed 2,683 initializer checks on the changed checkout. [Complete timings and ELF digests](9700x-two-link-builds.tsv) · [Per-unit digests](9700x-two-link-units.tsv)

## Typed checker Clang oracle

The eight local TSan partitions passed 840,993 checks. Running each eligible Clang invocation both ways compared 4,108 statuses and pairs of output streams with zero differences. The locked Ryzen 7 9700X then ran the two most Clang-intensive partitions on source 6570ebc with the proposed typed-checker server patch, one vector TSan Release binary, the same Clang 23.1.4 and CPUs 4,12,5,13. The full part 1 took 17.308/17.532 s standalone and 13.167/13.168 s served, with 1,363 calls served each time. Part 3 took 21.681/21.993 s standalone and 16.087/16.305 s served, with 1,033 calls served. Test counts were identical between modes on each machine's revision. [Wall and CPU times, checks and executable digests](9700x-typed-checker.tsv) · [Local differential counts](typed-checker-differential.tsv)

## First hosted restores from earlier passing commits

The #4175, #4174 and #4150 merge groups all verified and downloaded #4173's row archives, respectively two, three and four first-parent links away. Each of the 15 participating jobs verified its ancestry and archive. Their producers predated the compiler launcher change, which is an input to every cache key. The three owners in each candidate accordingly recorded zero hits. The groups passed in 20m20s/417, 19m47s/387 and 21m05s/396 (wall/rounded runner-minutes). #4175 also selected the self-host harness regression. ASan item 4 on EPYC 9V74 was the last correctness shard in all three. [Artifact and object receipts](parent-object-queue.tsv) · [Job totals and wall time](qualification.tsv) · [CPU models and step times](qualification-steps.tsv)

The complete ASan runtime-fixture contract suite on EPYC 9V74 went from 149.6 s wall/123.0 s CPU on #4175 to 122.5/96.0 on #4150 after #4174. On EPYC 9V45 the MSan suite went from 172.5/135.7 to 139.2/108.2 on #4174 and 128.9/100.2 on #4150. The ordered trials above isolate the oracle change on the 9700X. [Per-command measurements](qualification-commands.tsv)

## Self-contained GNU assembler fixtures

The native debug, unwind and emitted-code tests now write their generated machine code and debug or frame data as byte directives in the assembly source. The existing diagnostic binary files remain available. On the locked four-CPU 9700X, two separate empty ccache stores built the original and updated vector TSan Release compilers on 6570ebc. The complete cold Ninja builds took 110.3 and 110.7 s. The old producer verified and exported 35 records. Its backend and link translation units contained a runtime assembly directive that ccache conservatively declined. The updated producer verified all 37.

Each measured restore started with a clean build tree, a fresh local cache and a read-only verified source of the same version. In original/updated/updated/original order, Ninja took 44.2, 10.4, 10.6 and 44.1 s. Each version's 19 CMake unit outputs matched its own fresh producer. All six compilers reproduced the baked tables. Both variants passed the complete external debug, unwind and emitted-code cross-checks, including GDB and perf. An independent GNU as run recreated the original binary-file directives from each updated fixture's retained input files. All 12 complete relocatable objects matched the objects used by the updated tests byte for byte. [Per-build timing, hits and digests](9700x-assembly-fixture-builds.tsv) · [Per-fixture assembler receipts](9700x-assembly-fixture-objects.tsv)

## Link-owned fixture emitter and native checker handoff

The final assembly fixture implementation keeps the byte emitter in the link compiler unit. On the locked four-CPU 9700X, clean TSan builds took 110.8 and 111.2 seconds. With each version's own verified records, the original and updated builds alternated at 44.5, 10.7, 10.8 and 44.0 seconds. Both updates hit 37 of 37 records. Each restored compiler reproduced its producer's 19 unit outputs. Both versions passed the debug, unwind and emitted-code external tests. Reassembling the original binary-file directives reproduced all 12 complete objects used by the updated tests. [Build timings](9700x-owned-assembly-fixture-builds.tsv) · [GNU assembler object comparisons](9700x-owned-assembly-fixture-objects.tsv)

On the same locked 9700X, the verified ASan checker handoff used queue state 71f2cb44 as the producer and its actual first-parent successor b29ebbdc (#4172) as the consumer. That change updated the ASan cost table. Every consumer started with a fresh build tree and local store and received the same verified optimized-IR record. With four jobs on CPUs 4,12,5,13, two local native builds took 69.09 and 68.93 seconds. The interleaved verified restores took 1.86 and 1.87 seconds, including current IR production, build-graph comparison, extraction and hashing. These are elapsed times for the helper command. The source archive was 39,038,925 bytes. Its creation and GitHub transfer are outside those timings.

All four consumers reproduced the producer's optimized IR and native object digests. The same-attempt owner checked the helper identity and Ninja's verifier compared the local IR and native bytes. The producer linked the object into its compiler, checked 9,148,096 baked bytes and passed 81 link tests. The producer's ccache counts include its full build. The four consumer counts cover the measured helper. [Paired checker timings and hashes](9700x-linked-checker.tsv)

## Native checker publication and the frozen musl oracle

The first producer under #4181 accepted independent ASan and MSan helpers. Each owner confirmed 28 compiler-object records and uploaded 29 files, including its linked checker. The protected run passed in 21m01s and 408 separately rounded runner-minutes. Its source artifact predated the new cache identity, so each owner compiled all of its current records. The next group, #4182, started before this producer passed. [Checker handoffs](linked-checker-queue.tsv) · [Object receipts](parent-object-queue.tsv)

The frozen musl command in #4182 took 46.9 CPU-seconds on ASan EPYC 9V74, compared with 72.1 on #4181. TSan EPYC 9V45 took 71.9 versus 159.8 CPU-seconds. Both TSan products used cold tables. On the locked 9700X, all five report files from standalone, served and differential runs matched. [Per-command data](qualification-commands.tsv) · [9700X comparison](9700x-musl-checker-oracle.tsv)

## Independent verifier starts and reading the linked image

Eight of 18 TSan owners through #4164 exhausted all eight starts. Each kept the cold executable. The other ten TSan owners needed one to eight starts. All 18 MSan products verified. Every sample is a fresh first-attempt queue build. [Queue outcomes and actual CPU models](eight-start-queue-cohort.tsv)

A private mapping of the linked ELF lets a verifier whose address matches the baker inspect the ELF headers and stored tables without copying the entire file. On the locked 9700X, ordinary TSan post-link took 1.277–1.287s before and 1.144–1.147s after. MSan took 2.785–2.867s before and 2.417–2.531s after. Each prospective product passed the independent verifier on its first start and rebuilt the same table bytes twice. Tiny compiled objects matched across all four trials per configuration.

The controlled TSan comparison used the same updated linked ELF throughout. For the fixed-address trial, a per-process personality setting kept the baker and verifier at the same address. Both eight and 32 starts produced the original cold ELF byte-for-byte, in 0.639–0.646s and 1.006–1.026s respectively. In the late-mapping comparison, only the baker and first eight verifier starts used that setting. The ninth verifier then ran ordinarily, at a genuinely different address. The eight-start control kept the cold ELF. Both 32-start trials accepted the independently verified tables on the ninth start. On the resulting products, the same assembly command took 14.755s and 14.851s on the controls and 4.654s and 4.648s on the verified products. All 96 tier/case pairs and 477 checks passed with identical reports. The production change leaves process personality, ELF placement and detector options untouched. [Individual trials](9700x-pie-mapping-window.tsv)

## Queue assignment pickup and later candidates

Across eight earlier candidates, the five sanitizer product owners and checker helpers took their first-draw assignments a median 12.517 seconds after GitHub logged the finalized assignment. In the first three candidates using #4183, the same 15 observations had a median of 2.749 seconds. The per-candidate medians were 1.029, 3.653 and 3.176 seconds. These timestamps come from different runner clocks. One decision preceded the logged finalization by 38 milliseconds. [All 176 winners, CPU models and timestamps](assignment-publish-to-take.tsv) · [First-draw change](https://github.com/buster14a/buster/pull/4183)

The ordinary #4170 and #4184 queue candidates passed in 20m52s/393 and 20m34s/393, respectively, including the final coverage record and rounding each job up. Both accepted the current same-run checker on the ASan and MSan owners. Their helpers generated a fresh native checker. Both took compiler records from a passing ancestor three first-parent links away, with 8/28, 9/28 and 10/37 hits for ASan, MSan and TSan. #4183 also selected the additional fresh-build regression and completed in 38m18s/441. In #4184 the selector reported an EPYC 7763 and passed all 225,000,750 qualification self-checks. The historical selector jobs did not report their CPU models. [Per-job and full-run accounting](criterion-methods.tsv) · [Checker receipts](linked-checker-queue.tsv) · [Selector step timings](queue-selector-step.tsv)

## Experimental request buffering

The existing Clang server handled 1,363 requests for typed-checker part 1. A local trace counted 242,296 server reads with the existing protocol implementation and 8,228 with a buffered reader. On the exclusive four-CPU 9700X the server-only elapsed timings overlapped. With client and server batching together, TSan part 1 took 13.161–13.178 seconds versus 13.285–13.300, and part 3 took 14.942–15.191 versus 15.023–15.028. Mixed client/server versions passed, as did the independent comparisons on both parts, with 307,704 and 22,566 checks. The experiment remains outside the queue changes. [Every 9700X trial](9700x-oracle-request-buffering.tsv)

## Reusing an exact, verified hosted tool cache

The preparation job verified the complete release set, then on a hit staged a copy of every file and checked it again. Each consumer also read and hashed the same verified cache immediately after the cache check, with both recovery steps skipped. The proposed change uses the preparation result on exact verified hits and checks the consumer handoff again whenever bytes were recovered. Setup and installation still verify the release inputs before extraction.

The locked 9700X used the actual six release archives and license from the candidate's lockfile, on CPUs 4,12,5,13 and a tmpfs with 1.27 GB of input files. Old/new/new/old elapsed times for preparation were 1.905, 0.533, 0.533 and 1.850 seconds. For a consumer's cache-hit verification they were 1.064, 0.533, 0.532 and 1.077 seconds. These timings exclude the remote cache transfer and tool installation. [All trials and CPU times](9700x-verified-tool-handoff.tsv) · [Earlier queue preparation stages](queue-tool-cache-prepare.tsv)

The first queue build using the extended PIE verification window verified TSan's tables on independent start 13 and MSan's on start 1. Both owners ran on EPYC 9V45. The CMake change invalidated the previous build graph and all three sanitizer products compiled their inputs. The workflow, including its selected build regression, passed in 32m27s and 439 separately rounded job-minutes. [Queue run](https://github.com/buster14a/buster/actions/runs/47557972772) · [Per-product receipts](parent-object-queue.tsv)

## Sanitizer shard timings after the Clang oracle changes

The first three consecutive passing candidates with the updated typed-checker command supplied 60 suite logs. The next ten passing candidates were held out. The same measured command durations scored both four-shard assignments in each holdout. The longest modeled ASan shard fell in all ten, by a median 31.5 seconds. MSan fell in all ten by a median 27.1 seconds. TSan fell in eight by up to 97.4 seconds and grew in two by 2.3 and 3.6 seconds. Its median reduction was 14.75 seconds. The estimates include each first shard's measured extra work. Builds, transfer and final qualification contribute separately to the candidate wall time. [All 30 comparisons](post-oracle-held-out-shards.tsv) · [Generated cost hashes and source runs](post-oracle-cost-inputs.tsv) · [Individual queue command timings and CPU models](qualification-commands.tsv)

The locked Ryzen 7 9700X ran the 16 production semantic-driver partitions with one TSan O3 compiler and Clang 23.1.4 on CPUs 4,12,5,13. The full set of 172 headings determined each assignment. The 16 selected headings ran their original commands and the other 156 ran an empty shell command for this timing experiment. Each trial ran all 6,044 units and 281,783 checks. Each part's Buster, Clang server and child invocation counts matched across trials. The longest shard on the original assignment took 88.743 and 88.532 seconds in the flanking trials. The two updated trials between them took 72.340 and 72.071 seconds. The harness keeps the Bash system-time field verbatim, including one malformed fractional value. The runner's own CPU measurement is recorded separately. [Per-shard timings](9700x-oracle-shard-costs.tsv) · [Per-part checks, executions and timings](9700x-oracle-shard-commands.tsv)

## Product lookup after publication

In 13 consecutive passing queue candidates, all 156 product consumers entered their wait before the owner published. The median time between the successful artifact finalization and the consumer confirming a served product was 7.09 seconds. The longest was 15.98 seconds. Forty-one consumers waited more than 10 seconds. The draw script had used the larger of the general 15-second draw interval and the 10-second product interval even when the artifact listing succeeded. [All 156 producer and consumer timestamps](product-publication-to-use.tsv)

The real draw script ran under the exclusive four-CPU 9700X lock with a local artifact fixture and one optional job-state request per case. With publication after 3, 12 and 18 seconds, the original lookup returned after 15, 15 and 30 seconds. Using the product interval after a successful listing returned after 10, 20 and 20 seconds. The phase at 12 seconds grows by five seconds. The regression fixture also checks the 30- and 60-second failed-listing pauses followed by a healthy 10-second pause. [Paired lookup timings and call counts](9700x-product-poll.tsv)

## Deferred c-testsuite checker oracle

The locked 9700X ran the original 220 c-testsuite sources from revision 5c7275656d751de0e68b2d340a95b5681858ed07 through the vector TSan O3 checker with eight deferred lanes and identifier-order seed 153. All five runs accepted all 220 inputs and produced byte-identical result tables. Standalone Clang took 5.252 and 5.282 seconds. The two interleaved server trials took 3.928 and 3.924 seconds. Each served 221 eligible invocations, with the remaining 14 run as children. The differential run checked all 221 invocations both ways and found zero differences. [All timings, counts and report hashes](9700x-deferred-corpus-oracle.tsv)

The same instrumented checker ran the frozen SQLite and musl semantic mutants with the original seeds and options. The locked host verified the complete frozen corpus manifests before each paired command. SQLite's eight mutants and musl's 96 mutants produced identical result files in every trial. The native-style differential control compared 11 SQLite and 105 musl Clang requests with zero differences. The initial standalone trial took 29.764 seconds. An additional warm server/standalone/standalone/server series took 25.521, 26.294, 26.314 and 25.481 seconds for the two commands together. [All nine paired-command trials, oracle counters and output hashes](9700x-semantic-mutant-oracle.tsv)

## Hosted frozen-oracle comparison

On #4190, each vector configuration served all 221 eligible c-testsuite, 11 SQLite and 105 musl oracle requests. Native executed all 337 both ways and found zero differences. Against #4188, the deferred c-testsuite heading on the same EPYC 9V45 model went from 20.9s to 15.6s under TSan and 20.9s to 14.1s under MSan. ASan on EPYC 9V74 went from 16.5s to 10.3s. The frozen-mutant heading had mixed results. On EPYC 9V45, ASan took 32.7s versus 37.1s before, MSan took 47.4s versus 48.3s and TSan took 111.1s versus 105.9s. The native differential control on that model took 16.1s versus 13.7s for the earlier standalone run. [Hosted per-corpus oracle receipts](queue-frozen-oracle-counters.tsv) · [All measured headings and CPU models](qualification-commands.tsv)

## Hosted product pickup and final queue results

The first two protected candidates with the 10-second healthy product-poll interval had 12 waiting consumers each. Median publication-to-consumption time was 6.095s on #4189 and 7.790s on #4190. The earlier 15-second interval had 93 observations on EPYC 9V45 with a median of 7.586s and a maximum of 15.881s. The 10 later observations on that model had a median of 7.139s and a maximum of 10.977s. On EPYC 9V74, 83 earlier observations had a median of 6.645s and a maximum of 15.975s. The 13 later observations had a median of 6.161s and a maximum of 10.183s. The timestamps come from separate runners and include the API call. [Earlier product waits](product-publication-to-use.tsv) · [Both intervals on later candidates](later-product-publication-to-use.tsv)

Both follow-up PRs merged. #4189 also selected fresh-build regressions, self-host and Tier 1 problem checks. Its complete workflow took 32m29s, 343.12 summed runner-minutes and 409 rounded. #4190 selected self-host and finished in 15m49s with 352 rounded. All 20 shards on each run matched #4188's per-heading outcomes, and each required sanitizer probe produced its symbolized report. [Follow-up shard coverage](follow-up-coverage.tsv) · [Product-poll queue run](https://github.com/buster14a/buster/actions/runs/47563620793) · [Oracle queue run](https://github.com/buster14a/buster/actions/runs/47563892160)
