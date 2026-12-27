# A code PR has two relevant revisions

The [December 27 code PR run](https://github.com/buster14a/buster/actions/runs/52119047643/attempts/1) of [#6543](https://github.com/buster14a/buster/pull/6543) is a baseline observation. It predates the move landing on main. The [run](run.tsv) and all 50 [job records](jobs.tsv) name the API head `44daf5c9d3049c3d97487600d0e74bf1af6fd4bb`. The [four relevant jobs](checkout.tsv) actually checked out a different commit, `24aed362f250b5635b31309bfa293bb591792599`. I fetched `refs/pull/6543/merge` and verified its [tree and parents](base.txt). It merged that head over `26024aa7f`. A candidate has its own identity and needs fresh evidence even if it tests the same tree.

Use [w1's log](https://github.com/buster14a/buster/actions/runs/52119047643/job/161159769756) and [v3-2's log](https://github.com/buster14a/buster/actions/runs/52119047643/job/161159769553) with the [extracts](hosted.txt) and [steps](steps.tsv). w1 reported an AMD EPYC 9V45 and v3-2 an EPYC 7763. The job reports show 125 s for the comparison step, including 123.04 s in the second build. v3-2 completed at 14:04:18 UTC and the comparison began at 14:03:50. **The owner was 28 seconds late.** A design requiring an already complete result must use all 24 compiles in this case and claim zero savings. The step passed all 131 cases by the reported group counts.

| Scope | Observation |
| --- | ---: |
| Seconds from creation to storage / integration / later | 29 / 543 / 543 |
| Allocated jobs / skipped jobs / allocated seconds | 25 / 25 / 2,187 |
| Allocated runner minutes | 36.450 |
| w1 second build / 12 overlapping names / their ten tests, compile CPU seconds | 431.64 / 279.18 / 217.95 |
| v3-2 compile CPU seconds | 386.43 |
| Five build tables combined, compile CPU seconds | 1,265.04 |

[Demand](demand.txt) covers the single `9700x.yml` run. Other workflows on this PR are outside its scope. [The selector](targets.tsv) was printed from the tested tree. The [65 compile entries](cpu.tsv) agree by name and order. The dedicated memory and thread items and v3-3 to v3-5 are absent on this PR. w2 and v3-2 still run `san`. No hosted input equality is inferred from names, a common tree, processor model or CPU times.

The offline export reader rejected [28 mutations](job-faults.tsv), including a missing v3-2, a changed attempt, a skipped step under a green job and four checkouts all claiming the API head in place of the tested merge. This is a check on captured data. Checkouts and assignments still need independent authentication for an actual experiment. [Reproduction](../reproduce.md) includes the command.
