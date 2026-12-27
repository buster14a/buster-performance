# Which compiles match on Mod 2 main?

**All 12 v3-2 compiles matched w1's second build in this local replay.** They include ten optimizer test programs and two sanitizer drivers. The existing hosted evidence does not establish a match on separate runners. Keep the full build until it does.

The export is the [candidate that landed #6543](https://github.com/buster14a/buster/commit/afae25a2cfdcaa8aee6354ef988c7c01085ee021). Its [commit, tree and inputs](base.txt) pin this comparison. I moved my existing documentation branch with [the documented tool](https://github.com/buster14a/buster/blob/afae25a2cfdcaa8aee6354ef988c7c01085ee021/docs/commands/restructure.md) and took a fresh archive of **main** for the experiment.

## Actual invocations

[The vector draw](https://github.com/buster14a/buster/blob/afae25a2cfdcaa8aee6354ef988c7c01085ee021/.github/workflows/drawn.yml#L476-L507) retains the vector drivers on w1. [The other hosts](https://github.com/buster14a/buster/blob/afae25a2cfdcaa8aee6354ef988c7c01085ee021/.github/workflows/hosts.yml#L91-L105) run on separate workers. These are the AVX2 selections, with `clang` resolved as in the workflows.

```sh
# w1, after the vector gates and vector-layer check
"$RUNNER_TEMP/wf_gates" --only build --arch v3 --linker clang --inputs "$RUNNER_TEMP/wavefront-inputs" \
    --clang "$(command -v clang)" --tmp /dev/shm/wf_gates_v3 --keep-tmp --require-qemu

# v3-2
"$RUNNER_TEMP/wf_gates" --only build,opt,san --arch v3 --linker clang --inputs "$RUNNER_TEMP/wavefront-inputs" \
    --clang "$(command -v clang)" --tmp /dev/shm/wf_gates --require-qemu
```

For the local audit the trace executable observed Clang and we kept the outputs for byte comparison. See [the reproduction notes](../reproduce.md). The [line index](matches.tsv) locates every secondary compile in the traces by slot. The [w1 trace](second.argv.tsv) has 24 compiles, three static links, two host probes and three B2 dependency probes. The [v3-2 trace](v3-2.argv.tsv) has 12 compiles, the same five probes and a Clang resource query. v3-2 also requires the pinned inputs to run its gates. Build alone does not read those corpora.

- The 12 matching commands have the same ordered arguments apart from the directory in the operand of `-o`. Both use `-march=x86-64-v3 -maes` and `BUSTER_WF_HOST_TIER=v3`. w1 inherits `BUSTER_HOST_ARCH=vector` with `BUSTER_SANITIZER` unset. v3-2 inherits `v3` and `none`. Check the effect of those differences on every eligible configuration. Both runs here used [the same local toolchain](environment.txt).
- All five regular optimizer tests use `-O3`. Their ASan+UBSan partners use `-O1` for encoder and B2, `-O0` for the rest. The sanitizer builds of the main and B1 tests set `BUSTER_WF_CHECK_LABELS=1`. Encoder and corpus omit `-lm`. The two sanitizer drivers also set the label check, use `-O0 -g` and link with `-lm`. `buster-opt-san` adds `BUSTER_WF_OPT_SMALL_TABLES=1`.
- [w1](second.inputs.tsv) and [v3-2](v3-2.inputs.tsv) agree on 3,798 dependency entries across 437 files. There are 94 repository files, 144 from Clang and 199 from `/usr/include`. Compare [their order](by-target.tsv), [file contents](files.tsv), [generated probes](probes.txt), [Clang expansion](effective.txt) and [additional inputs](additional.txt). The latter include the sanitizer ignorelists and implicit libraries. For the expansion only, account for the compiler's random temporary file suffix and output directory. The preprocessed streams and executable hashes match for every pair. Direct byte comparisons passed too.
- The [v3-2 build gate](v3-2.gates.txt) reported success at 5.79 seconds. Compiles were still outstanding. The gates ended only at 457.70 seconds, after `opt` and `san` had consumed their builds. [Build alone](second.gates.txt) waits for every compile. Those times are local diagnostics.

### Why refresh matters

Across Mod 2 the [94 repository paths](../moved.tsv) map one to one using the move's own rules. One stays at `src/buster/base.h`. Of 93 moved, nine have the same bytes and 84 changed. The 343 external files agree. All dependency lists match in order **after mapping**. However, each of the 12 compile commands has a new source path, the optimizer sanitizer driver has a new name, and the ten test commands lose the old tools include directory. [All 12 command, dependency, preprocessing and output hashes](../across.tsv) changed from [the previous checkout](../pre/README.md). Each pair matched inside its own checkout. Never give one revision credit from the other.

### A seed moved out of the search

The [move map](https://github.com/buster14a/buster/blob/afae25a2cfdcaa8aee6354ef988c7c01085ee021/src/buster/tools/ci/restructure.map#L116) places `tests/wavefront/driver/manifest_tool.c` in `src/tests/compiler/`. The [driver fixture still builds it](https://github.com/buster14a/buster/blob/afae25a2cfdcaa8aee6354ef988c7c01085ee021/src/tests/compiler/gates_driver.c#L2474). It used to be input number 62 in the sorted seed list. Now [fw1](https://github.com/buster14a/buster/blob/afae25a2cfdcaa8aee6354ef988c7c01085ee021/.github/workflows/drawn.yml#L364) and [v3-5](https://github.com/buster14a/buster/blob/afae25a2cfdcaa8aee6354ef988c7c01085ee021/.github/workflows/hosts.yml#L133) take C and header files only under `src/samples/compiler`.

| Raw input to each fuzzer | Files | Total bytes | Hosted evidence |
| --- | ---: | ---: | --- |
| Before the move | 812 | 3,120,126 | [fw1](https://github.com/buster14a/buster/actions/runs/52104975886/job/161114810824) and [v3-5](https://github.com/buster14a/buster/actions/runs/52104975886/job/161114810772) |
| Mod 2 | 811 | 3,111,342 | [fw1](https://github.com/buster14a/buster/actions/runs/52129751548/job/161194084886) and [v3-5](https://github.com/buster14a/buster/actions/runs/52129751548/job/161194084794) |

I mapped all 812 source paths. Among the 811 still selected, 790 have identical contents and 21 changed. The [22 differences](../seed-changes.tsv) include the moved helper. The [four logs](../seeds.txt) agree with the counts and totals from the exports. Each campaign used mutation seed 133 and ran 10,000 inputs. Equal run counts therefore cannot establish an identical starting corpus. [Five mutations](../seed-faults.tsv) changed the ordered seed digest. Four kept the count at 811. Keep the exact pinned seed list and hashes with the trial inventory. The move predates this design. This study changes neither the seed search nor the driver fixture.

## What remains on w1

[The source selector](targets.tsv) and the [observed build sets](baseline.tsv) agree. The [proposed ownership table](ownership.tsv) uses one row per compile plus the three separate static links. `v3-1` matched eight compiles and the three binaries. `v3-2` matched 12 compiles. The two sets share `wf_opt_corpus_test`, also used by SQLite, so their union covers **19**. The five outside the union must stay on PRs. Keep them on candidates too. In addition to their own sanitizer drivers, v3-3 and v3-4 duplicate three and seven compiles respectively. There are no uncovered secondary slots on a full candidate.

| Slots in w1's second build | Existing responsibility | CPU seconds on the hosted candidate | In the rehearsal |
| --- | --- | ---: | --- |
| 1, 6, 18 | Three driver objects for `buster-cc`, `buster-opt` and `buster-cxx` | 92.71 | w1 also links and checks all three |
| 0, 17, 19, 20 | `buster-wf`, `wf_objcheck`, `buster-cxx-san`, `wf_cxx_check` | 68.42 | w1 retains these v3-1 overlaps |
| 7–16 | Five optimizer tests with and without sanitizers | 279.35 | v3-2 builds and tests. v3-1 keeps 15 |
| 2, 22 | Both address and undefined behavior sanitizer drivers | 78.36 | v3-2 builds and runs both |
| 21, 23–26 | `wf_equiv`, ordinary and UBSan number tests, `wf_cc_other.o` and `wf_opt_cc_other.o` | 37.56 | w1 keeps all five |

The number tests omit architecture flags. The alternate objects append `-mlong-double-64 -O0` after `-O3`. The static driver links require the right object, `-static`, the frame registration and deregistration wrappers and `wf_cc_start`. Check the [baseline arguments](second.argv.tsv), [arguments on v3-1](v3-1.argv.tsv) and [input checker](../scripts/verify.c). [Command mutations](verify-faults.tsv) include replacing a link's object, losing a probe and changing the entry point.

The [inventory](tests.tsv) covers 73 related IDs with **90** bindings. [The 20 gates](gates.tsv) account for 64 of those, including both `compiler/constant-values` invocations and the 17 fixture suites under `self`. The [24 related workflow steps](related.tsv) account for 70 successes and 197 conditional skips in the allocated candidate jobs. The other two bindings are the vector probe and, newly listed in Mod 2, the detector source under `ci/sanitizer-detectors`. The number of bindings is independent of the 89 compiler table entries on a full candidate.

I also compared the selected source entries at [`99ed8f36b`](https://github.com/buster14a/buster/tree/99ed8f36b2ead94ae8c619dad1781a2414ac735b) after #6443. The global catalog grew from 176 to 178 with `linker/check-linked` and `tools/sandbox`. The 73 entries, including their 90 bindings, were unchanged. The only `9700x.yml` addition was the sandbox fixture. [Separate job and step evidence](../after/README.md) covers that later run. The receipts here belong to `afae25a2c`.

[The layer test](w1.isa.txt) and [v3-1's audit](v3-1.isa.txt) each ran 4,087,520 checks on AVX-512, with 248 operations and 75 files audited. The [objects and executable](layer.txt) agreed. Only the w1 invocation explicitly requires AVX-512. Both invocations stay. The [QEMU control](missing-qemu.txt) confirmed that a missing emulator fails the required startup checks on both tiers.

### Dedicated sanitizer and generated tests

[m1](m1.gates.txt) and [v3-3](v3-3.gates.txt) passed `msan,equiv`. [t1](t1.gates.txt) and [v3-4](v3-4.gates.txt) passed `tsan,csmith,number,gen`, including the alternate ABI. These four used empty temporary directories. Their implicit builds have their own results. The [vector memory](m1.detector.txt), [AVX2 memory](v3-3.detector.txt), [vector thread](t1.detector.txt) and [AVX2 thread](v3-4.detector.txt) controls all detected their planted bug with exit 86 and a symbolized report. Each subsequent audit was clean.

A gate pass retains the gate's documented exclusions. On each tier Csmith generated 160 programs and compared 133. The gate left 26 out for time and one for the slow unoptimized reference. Each number test reported 20,184,301 comparisons with no failures. The alternate drivers produced 3,678 matching objects over 1,839 units. The generated wide cases reported the listed 44 refusals and two exclusions with zero unexpected results. Retain the expected outcomes and the exclusion checks, as well as the inputs.

I built the [separate AVX2 fuzzer](v3-5.argv.tsv) and checked its options. The [eight address, leak and undefined-behavior probes](v3-5.build.txt) each gave a symbolized report and exit 86. The report audit following the build and help check was clean. The actual campaigns, crash tests, replay and retention steps belong to the [hosted candidate](steps.tsv).

### Why w2 cannot cover v3-2

w2 is a separate vector job. Its [encoder](https://github.com/buster14a/buster/blob/afae25a2cfdcaa8aee6354ef988c7c01085ee021/src/tests/compiler/gates.c#L2335-L2338) and [B2](https://github.com/buster14a/buster/blob/afae25a2cfdcaa8aee6354ef988c7c01085ee021/src/tests/compiler/gates.c#L2273-L2275) sanitizer builds use `-O0` where v3-2 uses `-O1`. Keep both versions even though the program names match.

I varied just the optimization level during [preprocessing](optimization.tsv). For both tiers, `-O1` set `__OPTIMIZE__` and glibc's `__USE_EXTERN_INLINES`. The ordered dependency list then included `bits/stdio.h` and `bits/stdlib-bsearch.h`. With `-O0` both macros and both headers disappeared. This accounts for all four extra dependency entries in v3-2 versus w2 (3,798 versus 3,794). All 12 preprocessed byte streams differed between the actual tiers. The sanitized corpus test still had identical executable bytes. An output-only check would miss the difference.

Three other programs, `wf_cxx_check` and the two number tests, agreed across tiers even on the [literal command, expansion and binary](tier-overlap.tsv). Their commands omit the host flags. The tier, parent environment and responsibility for each test still differ. The proposed subset keeps all three.

### Timeouts in the vector control

Six full w2 jobs failed. The [first](w2-timeout.txt) and [second](w2-timeout2.txt) used the default CPU set. The [third](w2-timeout3.txt), [fourth](w2-timeout4.txt), [fifth](w2-timeout5.txt) and [sixth](w2-timeout6.txt) used four CPUs. In each, `opt` passed but `wf_opt_b2_test_san --exec --inputs 40` reached the [120-second limit in san](https://github.com/buster14a/buster/blob/afae25a2cfdcaa8aee6354ef988c7c01085ee021/src/tests/compiler/gates.c#L6268). They had the same 17 compiler invocations after sorting ([first](w2-timeout.argv.tsv), [second](w2-timeout2.argv.tsv), [third](w2-timeout3.argv.tsv), [fourth](w2-timeout4.argv.tsv), [fifth](w2-timeout5.argv.tsv), [sixth](w2-timeout6.argv.tsv)). All [12 outputs](w2-timeouts.sha256) agreed byte for byte. The third and fifth runs reported that 27,572 functions matched the IR on 666,851 inputs. The command still ran out of time. A matching build or a partial report cannot stand in for a test result.

The first two runs used all five visible CPUs on a VM with a four-CPU quota. The next four used `taskset --cpu-list` with `0-3`, `0,2-4`, `1-4` and `0,1,3,4`. The first four ran with a private directory mounted at `/dev/shm`. The fifth and sixth used a fresh tmpfs at that path. The [test](https://github.com/buster14a/buster/blob/afae25a2cfdcaa8aee6354ef988c7c01085ee021/src/tests/compiler/opt/b2_exec.c#L1731-L1756) divides the same functions among workers based on CPU affinity. None of these runs used the AVX2 rehearsal. The [gate matrix](gates.tsv) shows `-1` for w2's failure. The [captured inputs](w2.inputs.tsv) and [gate log](w2.gates.txt) are from the fourth job. The [hosted w2 job](https://github.com/buster14a/buster/actions/runs/52129751548/job/161194084943) passed on this candidate. [Issue #6245](https://github.com/buster14a/buster/issues/6245) describes an older timeout for this command. The new logs identify the timed-out child. This evidence does not establish a cause for the local timeouts.

The command also hit a standalone 120-second limit on [all five CPUs](w2-isolated-default.txt), [0,1,3,4](w2-isolated-four.txt) and [1–4](w2-isolated-alt.txt). In a separate [diagnostic invocation](w2-isolated.txt) outside `wf_gates`, I let the unchanged executable finish on CPUs 0,1,3,4. It completed in 123.172 seconds, using the same options, 40-input argument and sanitizer settings. All 27,572 functions matched on the 666,851 inputs and the command returned zero. That invocation exceeded the gate budget by 3.172 seconds. It earns no gate credit.

Between the fifth and sixth runs, I ran [the complete `san` gate](w2-only-san.txt) on the fourth job’s 12 verified binaries, in a fresh tmpfs on CPUs 0,1,3,4. The unmodified runner used its normal `--only san` path and 120-second limit. It passed in 273.75 seconds. [The later checks](w2-only-san-tail.txt) rejected 3,049 of 3,203 seeded B2 faults, with no change from the others. Both the corpus test (40 pairs) and the encoder test passed. The sixth run started from an empty directory on the same four CPUs as this sanitizer-only run. It still timed out. The separate sanitizer result does not qualify any of the failed full jobs.

### The comparison rehearsal

I ran [all 24](second.gates.txt) and the [retained 12](shadow.gates.txt) independently. Each built the static C, optimizing and C++ drivers. Their [ISA and startup checks](startup.txt) include QEMU's Haswell and Nehalem cases. B1's hot code used 23,603 bytes on AVX2 and 23,556 on the vector build. The limit was 24,576, with no `vzeroupper`. The [five probe files](shadow.side.txt) matched the full build, including the verify, interpreter and structure-of-arrays dependency probes. Ordinarily the isolation check depends on selecting slot 13. The [disposable rehearsal](../scripts/shadow.h) invokes it independently when skipping that compile, as described in [the procedure](../reproduce.md#rehearsal-and-planted-failures).

I also tested the [rehearsal selector](../selector-controls.txt) against the original gate selection on both exports. It made no subtraction on changing any one of the 27 local or 27 owner slots. Without the exact local opt-in, standalone build kept its full selection.

Both [full](full.txt) and [reduced](subset.txt) runs compared the vector drivers against the AVX2 drivers on the same AVX-512 CPU. All [131 distinct cases](cases.tsv) agreed. The [hashes](cases.txt) cover labels, exits, input, stdout, stderr and object sizes and contents as applicable. That includes 56 unoptimized objects, 29 optimized objects, 16 diagnostics, 20 token and seven declaration checks and three named tier refusals.

| Planted fault | Result |
| --- | --- |
| [Empty corpora](faults.txt) | v3-2 reported five missing inputs and exited 1 before its gates started. |
| Compile error in `wf_equiv` | The [full build](unique.txt) and [rehearsal](shadow-unique.txt) each named the failed compile and exited 1. |
| [Forbidden direct B2 verifier include](shadow-checker.txt) | The rehearsal named the forbidden header and failed the isolation check with slot 13 absent. |
| [One byte changed](faults.txt) in an object or error message | Each comparison failed at byte zero. |
| [One missing driver or required fixture](driver-controls.txt) | Removing any one of the six executables or the required optimizer fixture stopped comparison. |
| Omitted or renamed `text-long.cpp` | The existing comparison passed with 130 or 131 cases, respectively. An independent comparison of sorted case names refused both. |

## What the real result readers enforce

- The [qualification and coverage fixtures](readers.txt) reject a missing or failed hosts aggregate. A code PR sees that aggregate. The candidate also checks the individual names. Both [required contexts](required.tsv) stayed bound to GitHub Actions app 15368 in ruleset 25225502.
- The [unmodified page reader](worker.tsv) rejected missing, failed, skipped or cancelled v3-2, a wrong run ID, a duplicate ID and an incomplete page. The fake API returned the same data with a wrong attempt, no attempt or just the owner carried from a previous attempt. All three produced the same accepted facts as the good control. The worker projects `filter=latest` results without the attempt. Harvesting a later coverage record with a run and attempt cannot recover a dropped job field.
- On this map change the [inventory receipt](receipt.tsv) enforced coverage. It saw 139 of 176 entries through steps, three for its own job and 34 outside the queue. Losing the comparison, both vector-layer checks, all four AVX2 gates or failing v3-2's gate caused rejection. Skipping only that gate under a green job left `hosts/v3-gates` shown by other shards. Skipping just one layer check likewise left `hosts/vector-layer` shown. A shared inventory ID cannot attest to a specific step.
- The [stricter export reader](job-faults.tsv) rejected 33 mutations on this same candidate, including the attempt, job, checkout and step cases. The [synthetic decision tests](../attempt.txt) link the selected inventory to the actual owner. They require a full build when proof is unavailable at the decision point. They reject missing required evidence on either path. For every role in each scope they also check failures under green parents and missing or stale attempts. A result cannot be delivered before the job ends. These controls describe an extra condition for any future trial. They do not authenticate real jobs or show that an observed run used stale results.

## What the hosted candidate cost

[Candidate 52129751548](https://github.com/buster14a/buster/actions/runs/52129751548/attempts/1) checked out the pinned commit in [all nine jobs](checkout.tsv). Both [w1](https://github.com/buster14a/buster/actions/runs/52129751548/job/161194085177) and [v3-2](https://github.com/buster14a/buster/actions/runs/52129751548/job/161194084850) used Ubuntu 26.04 image `20261214.36.1`. Their four-CPU runners reported different EPYCs, 9V45 and 9V74 respectively. The replay used separate temporary and build directories with a shared read-only source tree on **one** EPYC 9V74 with Debian 13.6 and the pinned Clang 23.1.4.

| Observation | Value | Evidence |
| --- | ---: | --- |
| Seconds from creation to storage / integration / later | 35 / 699 / 699 | [Run](run.tsv) and [jobs](jobs.tsv) |
| Allocated jobs / skipped jobs / allocated seconds | 64 / 34 / 5,553 | [Demand](demand.txt) |
| Allocated runner minutes | 92.550 | Includes losing draws, auxiliary jobs and coverage |
| w1 comparison step / second build wall seconds | 160 / 158.04 | [Steps](steps.tsv) and [logs](hosted.txt) |
| w1 second build / matching 12 / their ten tests, compile CPU seconds | 556.40 / 357.71 / 279.35 | [Build rows](cpu.tsv) |
| v3-2 compile CPU seconds | 295.21 | Existing work on a different runner |
| All nine Wavefront build tables, compile CPU seconds | 1,731.15 | 89 entries |

CPU totals cover compiler processes and waited children. They exclude separate links, tests, fuzzing and work outside the build tables. The printed rows and table totals are rounded independently. The [earlier candidate](../pre/demand.txt) had different job selection. The two observations do not measure a change in performance.

v3-2 ended at 15:30:35 UTC. w1 began comparing at 15:32:35, 120 seconds later. [Two PR runs on the same tree](../pr/README.md) would both have missed this cutoff. The Wavefront draw finished with w1, 277 seconds behind the last other candidate in its row. The verdict came 123 seconds after the last competing row. At an assumed 65 seconds remaining, the [handoff calculation](../timing.md) gives `min(277, 123, max(0, 160 − 65)) = 95` seconds on this one run before overhead. The residual and the saving are both hypothetical.
