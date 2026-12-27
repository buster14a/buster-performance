# Which AVX2 builds does w1 repeat?

[Issue #6507](https://github.com/buster14a/buster/issues/6507) follows the [December 27 throughput handoff](https://github.com/buster14a/buster/issues/6269#issuecomment-8116738331). The question is whether an already required job makes the same program for the same tested tree and attempt.

**On the frozen pre-move checkout, v3-2 repeats 12 of w1's 24 secondary compiles.** The compiler arguments agree after accounting for the output directory. All 12 also agree on the ordered dependencies and their contents, preprocessor output and final executable bytes in the local replay. [See the exact commands and host differences](pre/README.md). Hosted jobs reported timing and results. They did not supply the input fingerprints to prove this on separate machines.

## How to read the record

| Question | Evidence |
| --- | --- |
| What did the source request? | [Names, slots, selectors and gate users](pre/targets.tsv), [inventory bindings](pre/tests.tsv), [gate coverage](pre/gates.tsv), [other steps](pre/related.tsv), [pin and tree](pre/base.txt) |
| What did the two builds actually issue? | [w1 secondary argv](pre/second.argv.tsv), [v3-2 argv](pre/v3-2.argv.tsv), [Clang expansion](pre/effective.txt) |
| Which inputs were equal? | [Secondary fingerprints](pre/second.inputs.tsv), [v3-2 fingerprints](pre/v3-2.inputs.tsv), [file hashes](pre/files.tsv), [dependency order](pre/by-target.tsv) |
| Which work stays? | [All original slots and links](pre/baseline.tsv), [rehearsed ownership](pre/ownership.tsv), [cross-tier differences](pre/tier-overlap.tsv) |
| Did the comparison remain intact? | [131 cases](pre/cases.tsv), [negative controls](pre/driver-controls.txt), [digest pair](pre/cases.txt), [startup](pre/startup.txt), [layer check](pre/layer.txt), [B2 isolation](pre/probes.txt) |
| What actually failed closed? | [Existing readers](pre/readers.txt), [page replay](pre/worker.tsv), [step receipt](pre/receipt.tsv), [job and step mutations](pre/job-faults.tsv), [manifest mutations](pre/manifest-faults.tsv), [command mutations](pre/verify-faults.tsv), [attempt model](attempt.txt) |
| Which commit was checked out? | [Nine candidate jobs](pre/checkout.tsv) and [a PR that has a different API head and tested SHA](pr/README.md) |
| What could it cost? | [One real candidate](pre/demand.txt), [its nine build tables](pre/cpu.tsv), [timing distributions and sensitivity](timing.md) |
| How can I check it? | [Reproduction and limitations](reproduce.md), [offline programs](scripts) |

The two PR shards cover 19 distinct AVX2 slots, with the optimizer corpus test in both. The five others are the equivalence program, the two number tests and two alternate-long-double objects. Candidate-only shards also build these five. Only the 12 owned by v3-2 are considered for omission. The three static drivers stay local to w1, as do the other four v3-1 overlaps and the five that have no other PR owner. The [slot table](pre/ownership.tsv) uses zero-based indices. A link is listed separately from the compile that produced its object.

| Scope | Vector entries | v3 host entries | w1 AVX2 entries, full / rehearsal | All build tables, full / rehearsal | Distinct tier and slot pairs |
| --- | ---: | ---: | ---: | ---: | ---: |
| Code PR | 21 | 20 | 24 / 12 | 65 / 53 | 44 |
| Full candidate | 33 | 32 | 24 / 12 | 89 / 77 | 53 |

The two counts of distinct pairs are unchanged. They exclude every compile outside the gate's build table, including the runner, vector-layer test, comparison program and separate fuzz campaigns. The executable counts alone do not measure coverage. Keep the tests, whole-program checks, startup checks, B1 size and instruction rule, three B2 isolation probes and all detector, result and replay checks on their original hosts.

The rehearsal is a disposable local edit only. Standalone build, workflows and required checks remain as shipped. The offline programs check facts and exercise failure cases. They cannot authenticate hosted artifacts. A late or uncertain match requires a full build. A missing, failed, untrusted or stale required result prevents qualification even after a full build. In particular, a collector that cannot see the attempt must not authorize an omission.

## Boundaries

The hosted sample contains successful runs only. The estimates cannot decide whether to adopt the change. The matched trial still needs at least 20 code PRs and 20 candidates per arm after Mod 2, identical test coverage, at least 30 seconds off each median time to both required checks, and no regression in p95, CPU, runner minutes or failure rate. The [timing analysis](timing.md) shows why even a modest proof delay could put that goal out of reach.

This is CI build evidence. It estimates no compiler throughput or native performance change. No job was queued or dispatched for this study. No 9700X run was used. The existing Mod 1–11 sequence and the proof, review and coverage obligations of each change remain in force.
