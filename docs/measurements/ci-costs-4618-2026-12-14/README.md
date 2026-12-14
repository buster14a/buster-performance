# Shard costs, the build's regression shards and the self-host smoke (buster#4618, 14 December 2026)

The evidence behind [buster#4618](https://github.com/buster14a/buster/issues/4618)'s pull request: the hosted rows'
cost tables recollected from today's merge-queue runs, and the timings that sized `build.yml`'s three regression
shards and the self-host step's parallel smoke.

## Shard costs

The tables in `tools/ci/costs/` were last collected on 30 November. `costs collect` over all 140 suite logs of the
seven passing merge candidates of 14 December, through buster#5090, writes every row with seven samples a heading:

- [49279099569](https://github.com/buster14a/buster/actions/runs/49279099569)
- [49297474084](https://github.com/buster14a/buster/actions/runs/49297474084)
- [49302444910](https://github.com/buster14a/buster/actions/runs/49302444910)
- [49307575735](https://github.com/buster14a/buster/actions/runs/49307575735)
- [49318224161](https://github.com/buster14a/buster/actions/runs/49318224161)
- [49318244534](https://github.com/buster14a/buster/actions/runs/49318244534)
- [49324264206](https://github.com/buster14a/buster/actions/runs/49324264206)

The command (buster main at 72c4848f, `costs.sh`'s fetch with `filter=latest`, then its collect):

```sh
build/costs collect --tests tools/ci/correctness.tests --output tools/ci/costs LOGS/*.log
build/costs check --tests tools/ci/correctness.tests --costs tools/ci/costs
```

The stale cost the issue named: `test-checker-asm` under ASan cost 863.5 s in the 30 November table, and took 16.9 to
20.9 s in each of the seven runs. The deal gave it ASan's shard 2 alone. That shard ran the one command while shard 3
ran 852 to 1,034 s. The new table costs it 31.9 s.

`plans/` times the 30 November tables' deal (`ROW-old-deal.txt`, `costs plan --deal`) and the new tables' deal
(`ROW-new-deal.txt`), both by the new costs, in seconds of the slowest CPU drawn, a Xeon 8370C (an EPYC 9V45 takes
0.65 of its time, a 9V74 0.78):

| Row | Old deal | New deal |
| --- | ---: | ---: |
| vector plain | 669.0 | 429.1 |
| vector ASan | 1,422.2 | 865.2 |
| vector TSan | 1,795.2 | 1,233.4 |
| vector MSan | 1,346.0 | 907.7 |
| native plain | 847.4 | 646.4 |

The old deal's longest shards as the runs measured them (`costs report`): ASan 848.6 to 1,071.2 s, TSan 924.0 to
1,076.1 s, MSan 683.1 to 798.0 s, vector plain 301.2 to 465.0 s, native plain 472.2 to 687.6 s; imbalance 1.09 to 1.81.

`ROW-counts.txt` plans 2 to 8 shards. The counts stay 4:

- `items-queue.txt` has each item's job, suite start and end, and long steps, in seconds from the run's first item,
  for every queue run above. A configuration's shards 2 to 4 start their suites within 10 to 30 s of each other: the
  checker object that ASan's and MSan's shard 2 build, the SQLite base that the plain row's shard 2 builds and the
  compile count that its shard 4 runs all end before the configuration's product is ready. `#: first-shard` covers
  shard 1's steps after its build (TSan's 60 to 70 s `main.c` compile among them). So no per-shard offset is needed.
- Every item of every run took its candidate in draw 1 (`costs.sh`'s jobs: 63 to 69 draw-1 candidates a run, no
  draw 2), so the items' order can't start a builder earlier.
- Shards 2 to 4 wait for item 1's product: 136 to 475 s, besides their setup. An item more costs 4 to 8
  runner-minutes. With the new deal the sanitizer rows should end within about 100 s of each other, MSan's product
  (its suites start 413 to 564 s in) deciding the end.
- `items-pr.txt` has eight pull requests' plain items. Item 1 ran 302 to 346 s against 203 to 291 s for the others,
  all four starting together. A fifth item would take 55 to 65 s off a pull request (the plan's 429.1 s to 345.0 s)
  for about 5 runner-minutes, an eighth of a pull request's 45.

Files: `jobs-RUN.txt`, the jobs read; `logs.tar.xz` (`tar -cf - *.log | xz -9`) and `logs.sha256`, the 140 logs;
`plans/`; `items-queue.txt`, `items-pr.txt`.

## The build's regressions

`regressions-49324264206.txt` is the regression job's `ok:` lines with their times in queue run 49324264206, where the
job took 1,685 s and its check step 1,624 s, past the tests' verdict at 1,536 s. Its parts, by the lines' times:

| Part | Seconds |
| --- | ---: |
| Fixtures that build no compiler, ignored flags, `clean --all` | 93 |
| Fresh Release build and incremental checks | 379 |
| Configurations (Debug, bake, linker) | 100 |
| Develop (its build in parts 217 s, same objects 234 s) | 451 |
| Self-built | 47 |
| Failures | 59 |
| Presets | 81 |
| Experiments (shifts, lexer variant) | 77 |
| Compiler in parts, its own tree | 337 |

The shards: item 1 the fresh tree's, incremental, configuration, failure, preset and experiment checks (765 s);
item 2 a Release build of its own (about 370 s) and the Develop and self-built checks (498 s); item 3 the fixtures and
the compiler in parts (361 s).

## The self-host smoke

`selfhost-smoke.txt` is the self-host step's commands in two queue runs: on a Xeon 8573C (49324264206, the step
922 s: stage 1 281 s with build.sh's 2 jobs, stage 2's units 25 s, smoke 603 s one at a time, `test-lexer` 277 s) and
on an EPYC 9V45 (49297474084: smoke 80 s, `test-lexer` 32 s). The `harness` job ended in 27 to 29 s and
`prepare-hosted-tools` in 57 to 63 s in both runs and a pull request's, so `harness` never delays the bootstrap.

## The Clang Static Analyzer

The job took 96 to 147 s in five runs: checkout 3 to 5 s, input restore 7 to 9 s, staging 13 to 18 s, analysis 65
to 113 s. `analyzer-units.tsv` times each of the 45 units' `clang --analyze` (the job's flags, `BUSTER_HOST_ARCH=vector`,
the pinned Clang 23.1.4) one at a time in a 4-CPU container, at nice 19 beside other builds, so its seconds are
relative: 369.5 s in all, the longest unit 27.2 s. Dealt to 4 CPUs as `xargs -P 4` deals them, the list's order ends
at 96.1 s, the longest first at 92.7 s, and an ideal deal at 92.4 s: the step is bound by the analysis's total, not
by a unit or its order. Staging leaves at most 18 s to save, and skipping documentation-only pull requests would
need the qualification's evidence rule (`qualification.c`: the analyzer must pass on every pull request) to change
for about 2 runner-minutes on those alone. The job stays as it is.
