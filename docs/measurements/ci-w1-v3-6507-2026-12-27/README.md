# Which AVX2 builds does w1 repeat?

[Issue #6507](https://github.com/buster14a/buster/issues/6507) follows the [December 27 throughput handoff](https://github.com/buster14a/buster/issues/6269#issuecomment-8116738331). The question is whether an already required job makes the same program for the same tested tree and attempt.

**v3-2 matched 12 of w1's 24 secondary compiles locally at three revisions of main.** Ordered arguments apart from the output directory, dependency order and contents, preprocessed output and executable bytes agreed within each checkout. The hosted logs do not establish this equality across runners. Keep the current build.

| Main checkout | Workflow | w1 AVX2 wall / compile CPU (s) | Compile CPU in the matching 12 (s) | Seconds to both checks | Allocated runner minutes |
| --- | --- | ---: | ---: | ---: | ---: |
| [Before the move](pre/README.md) | [52104975886](https://github.com/buster14a/buster/actions/runs/52104975886/attempts/1) | 119.29 / 423.95 | 269.16 | 560 | 76.017 |
| [Mod 2](post/README.md) | [52129751548](https://github.com/buster14a/buster/actions/runs/52129751548/attempts/1) | 158.04 / 556.40 | 357.71 | 699 | 92.550 |
| [Lowering change](changed/README.md) | [52142589755](https://github.com/buster14a/buster/actions/runs/52142589755/attempts/1) | 148.23 / 523.80 | 337.60 | 680 | 79.867 |

All three hosted candidates ran the full comparison. I replayed both build inventories and the driver comparison locally at the first two pins. The third replay covers only the two builds in question. Job selection and runners differ. These figures do not measure a gain or loss. The [path correspondence](moved.tsv) explains why both builds needed fresh evidence. All 12 outputs have [different hashes after Mod 2](across.tsv). The [fuzzer seed inventory](post/README.md#a-seed-moved-out-of-the-search) changed too, even though both campaigns still ran 10,000 inputs.

[Two runs of the same PR](pr/README.md) used the same tree as the second candidate. In both, v3-2 finished too late to permit an omission. On the candidate v3-2 finished 120 seconds before the comparison. A [later main candidate](after/README.md) kept the same build and test selections and had 65 seconds of lead. On the [next change to a matched compiler input](changed/README.md) all 24 commands stayed the same but 13 compile outputs changed, six of them in the matching set. The [timing study](timing.md) uses 136 earlier runs with the comparison. Its availability estimates are sensitive even to a ten-second delay.

## How to read the record

The links below open the Mod 2 files. The [earlier snapshot](pre) has the same layout.

| Question | Evidence |
| --- | --- |
| What did the source request? | [Names, slots, selectors and gate users](post/targets.tsv), [inventory bindings](post/tests.tsv), [gate coverage](post/gates.tsv), [other steps](post/related.tsv), [pin and tree](post/base.txt) |
| What did the two builds actually issue? | [Direct line numbers by slot](post/matches.tsv), [w1 secondary argv](post/second.argv.tsv), [v3-2 argv](post/v3-2.argv.tsv), [Clang expansion](post/effective.txt) |
| Which inputs were equal? | [Secondary fingerprints](post/second.inputs.tsv), [v3-2 fingerprints](post/v3-2.inputs.tsv), [file hashes](post/files.tsv), [dependency order](post/by-target.tsv) |
| Which work stays? | [All original slots and links](post/baseline.tsv), [rehearsed ownership](post/ownership.tsv), [cross-tier differences](post/tier-overlap.tsv) |
| Did the comparison remain intact? | [131 cases](post/cases.tsv), [negative controls](post/driver-controls.txt), [digest pair](post/cases.txt), [startup](post/startup.txt), [layer check](post/layer.txt), [B2 isolation](post/probes.txt) |
| What actually failed closed? | [Existing readers](post/readers.txt), [page replay](post/worker.tsv), [step receipt](post/receipt.tsv), [job and step mutations](post/job-faults.tsv), [manifest mutations](post/manifest-faults.tsv), [command mutations](post/verify-faults.tsv), [attempt model](attempt.txt) |
| Which commit was checked out? | [Nine candidate jobs](post/checkout.tsv) and [a PR that has a different API head and tested SHA](pr/README.md) |
| What could it cost? | [One real candidate](post/demand.txt), [its nine build tables](post/cpu.tsv), [timing distributions and sensitivity](timing.md) |
| How can I check it? | [Reproduction and limitations](reproduce.md), [offline programs](scripts) |

The two PR shards cover 19 distinct AVX2 slots, with the optimizer corpus test in both. The five others are the equivalence program, the two number tests and two alternate-long-double objects. Candidate-only shards also build these five. Only the 12 owned by v3-2 are considered for omission. The three static drivers stay local to w1, as do the other four v3-1 overlaps and the five that have no other PR owner. The [slot table](post/ownership.tsv) uses zero-based indices. A link is listed separately from the compile that produced its object.

| Scope | Vector entries | v3 host entries | w1 AVX2 entries, full / rehearsal | All build tables, full / rehearsal | Distinct tier and slot pairs |
| --- | ---: | ---: | ---: | ---: | ---: |
| Code PR | 21 | 20 | 24 / 12 | 65 / 53 | 44 |
| Full candidate | 33 | 32 | 24 / 12 | 89 / 77 | 53 |

The two counts of distinct pairs are unchanged. The 73 related inventory IDs have 90 bindings at Mod 2, one more than before the move because the detector probe gained an explicit binding. The compile counts above exclude work outside the gate's build table, including the runner, vector-layer test, comparison program and separate fuzz campaigns. The executable counts alone do not measure coverage. Keep the tests, whole-program checks, startup checks, B1 size and instruction rule, three B2 isolation probes and all detector, result and replay checks on their original hosts.

The [Mod 2 vector control](post/README.md#timeouts-in-the-vector-control) hit the 120-second limit in w2's sanitized B2 test on six full local runs. The 12 binaries matched byte for byte. Running [the sanitizer gate alone](post/w2-only-san.txt) on them passed with the original limit. The six timeouts remain failures. The [hosted job](https://github.com/buster14a/buster/actions/runs/52129751548/job/161194084943) passed. This separate vector job remains mandatory.

The rehearsal is a disposable local edit only. Standalone build, workflows and required checks remain as shipped. The offline programs check facts and exercise failure cases. They cannot authenticate hosted artifacts. A late or uncertain match requires a full build. A missing, failed, untrusted or stale required result prevents qualification even after a full build. In particular, a collector that cannot see the attempt must not authorize an omission.

[The documentation PR](docs-pr/README.md) passed both required checks with Wavefront and Other hosts skipped. The code-PR reader correctly refused it. A separate local run of the full w2 command on that newer test tree passed under the original timeout. Neither result counts toward the trial.

## Independent source checks

Four read-only DeepSeek Flash workers mapped the [pre-move export](pre/base.txt). Their separate assignments covered required checks, compiler arguments and generated inputs, test inventories and qualification. A fifth checked the [Mod 2 export](post/base.txt) for drift. Each had one pinned export, the issue and the applicable contract. I ran them one at a time. None supplied a patch, ran a build or measured performance.

I checked the maps against the pinned source, actual selector, commands and results. The [observed table](post/baseline.tsv) settles the shard counts. Slot 6 belongs on v3-1 and slot 15 is shared. The [input controls](post/faults.txt) distinguish building alone from running `opt` and `san`. The [reader controls](post/worker.tsv) distinguish existing checks on missing or failed jobs from the additional proof needed for attempts. The design, experiments and analysis are my own.

## Boundaries

The hosted sample contains successful runs only. The estimates cannot decide whether to adopt the change. The matched trial still needs at least 20 code PRs and 20 candidates per arm after Mod 2, identical test coverage, at least 30 seconds off each median time to both required checks, and no regression in p95, CPU, runner minutes or failure rate. Treat missing proof, changed verdicts, unmeasured overhead and inconclusive tails as reasons to keep the full build.

This is CI build evidence. It estimates no compiler throughput or native performance change. No change entered the merge queue and no workflow was dispatched to gather this evidence. No 9700X run was used. The existing Mod 1–11 sequence and the proof, review and coverage obligations of each change remain in force.
