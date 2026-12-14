# The first merge-queue run on the recollected tables (buster#5112, 14 December 2026)

[49379534560](https://github.com/buster14a/buster/actions/runs/49379534560), buster#5112's own candidate, passed in
21.9 minutes (20:00:52 to 20:22:47 UTC). The seven runs the tables came from took 24.0 to 29.2 minutes. This run also
called `build.yml` and `selfhost.yml`, as two of those seven did.

`report.md` is `costs report` over its 20 suite logs (`logs.tar.xz`, `logs.sha256`, `jobs.txt`). The longest shard
and imbalance against the seven earlier runs' ranges (the parent README):

| Row | Longest shard | Imbalance | Earlier longest | Earlier imbalance |
| --- | ---: | ---: | ---: | ---: |
| vector ASan | 617.9 s | 1.12 | 848.6-1,071.2 s | 1.51-1.81 |
| vector TSan | 874.8 s | 1.16 | 924.0-1,076.1 s | 1.30-1.43 |
| vector MSan | 558.1 s | 1.07 | 683.1-798.0 s | 1.30-1.44 |
| vector plain | 350.9 s | 1.18 | 301.2-465.0 s | 1.09-1.46 |
| native plain | 492.7 s | 1.16 | 472.2-687.6 s | 1.27-1.53 |

The rows drew other CPUs than the earlier runs: the plain vector row three 8573Cs and an 8370C, ASan three 6973P-Cs.
The suites' runner-minutes, 295.2, are the earlier runs' (285.7 to 307.5).

The auxiliary jobs, in seconds from the run's first job:

| Job | CPU | Start | End | Length |
| --- | --- | ---: | ---: | ---: |
| regressions r1 | EPYC 9V45 | 20 | 792 | 773 |
| regressions r2 | EPYC 9V45 | 20 | 936 | 916 |
| regressions r3 | EPYC 9V74 | 20 | 450 | 430 |
| self-host bootstrap | Xeon 8573C | 79 | 659 | 580 |

The regression job took 1,685 s alone in 49324264206 and ended the run there (1,706 s, after the tests' verdict at
1,536 s). Here its longest item ended at 936 s, against the tests' verdict at 1,280 s. The bootstrap drew an 8573C,
as in 49324264206, where its job took 987 s: stage 1 207.5 s with 4 jobs (281.1 s with 2), and the smoke 284 s at
once, `test-lexer` 284.4 s of it (603 s one at a time).
