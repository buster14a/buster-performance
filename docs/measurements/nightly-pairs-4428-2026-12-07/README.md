# #4428's planner on main's real states (buster#4450, buster#2029)

[buster#4450](https://github.com/buster14a/buster/pull/4450) carries stages 2 to 5 of
[#4428](https://github.com/buster14a/buster/issues/4428), the "snapshot plus bisect on move" policy for #2029's
capacity. This record runs that planner on main's history and the published ledger. It shows what the coordinator would
report now, after tonight's snapshot completes, and after the first snapshot pair.

## The pull request's own dry run

The coordinator workflow's "Dry run against the repository" job ran #4450's head `5da33ce35`
([run 47933798495](https://github.com/buster14a/buster/actions/runs/47933798495), 22:29 UTC). It harvested the runs,
pinned main's head `69ab31371` as a dry run does at any hour, and planned nothing. `results/ci-dry-run-report.md` and
`results/ci-dry-run-plan.tsv` are its artifact `nightly-dry-run-1`.

| Status | States |
| --- | ---: |
| complete | 523 |
| ready (the backlog) | 415 |
| awaiting-pair | 389 |
| blocked-native, blocked-hosted, failed | 638, 80, 50 |
| not-required | 94 |
| covered, moved, bisecting, legacy | 0 |

The 389 states after `ecfef4b6a1a3` (1 December's snapshot, the latest comprehensive run that completed) await the
next pair, so none of them gets a backlog run. Without #4450 every one of them would be backlog. Nothing is legacy yet:
only a snapshot pair sets that boundary.

## Projection: tonight and the first pair

`scripts/project.sh` plans with #4450's tool (at `766af92ee`, which adds the report's legacy arrivals line) on the same
states and ledger, in three steps:

1. **Now.** The real pin of the 8 December cycle (`d33112448`, coordinator run 47916255947) replaces the dry run's.
2. **Tonight.** Step 1, plus that snapshot's run completing. Its worker predates #4432, so its record names no base.
3. **Pair.** Step 2, plus the 9 December cycle pinning `a6babab21` (main's head at 22:08 UTC, standing in for
   tomorrow's pin) and completing paired with `d33112448`, with no moves.

The rows added in steps 2 and 3 are made up (runs 99000000001 and 99000000003). Everything else is real: main's
first-parent states from the epoch (`scripts/states.sh`, as `nightly.sh`'s `load_states` builds them), the
`9700x.yml` runs of the last 14 days (as `load_runs` lists them), and the dry run's ledger. `inputs/` has them
compressed, and `inputs/SHA256SUMS` has the hashes of the uncompressed files.

| | Now (07 Dec, 22:45 UTC) | Tonight (08 Dec, 07:30 UTC) | Pair (09 Dec, 07:30 UTC) |
| --- | ---: | ---: | ---: |
| complete | 523 | 524 | 525 |
| covered | 0 | 0 | 15 |
| ready | 415 | 788 | 0 |
| awaiting-pair | 374 | 0 | 0 |
| blocked or failed | 768 | 768 | 0 |
| legacy | 0 | 0 | 1,556 |
| Outstanding | 1,557 | 1,556 | none |
| Arrivals a day / completions a cycle | 57.3 / 30.1 | 52.9 / 27.0 | 2.4 / 23.4 |
| "Cannot drain" | yes | yes | no |

- **Tonight.** A snapshot whose record names no base covers only itself. The 374 states before it go back to the
  backlog (`ready`), for one day.
- **The first pair.** It covers the 15 states between the two pins. Every unmeasured state at or before its base
  becomes legacy, whatever stopped it: 788 retryable, 638 blocked by native correctness, 80 blocked by hosted
  preparation and 50 failed. No state is outstanding.
- **The arrivals.** They fall to 17 in the week (2.4 a day), because the 263 legacy states committed in that week no
  longer count. This projection at `5da33ce35` printed that figure without saying why, so `766af92ee` adds the
  report's line `The arrivals leave out 263 legacy code states committed in that interval`.
- **The steady state.** One snapshot a night covers the day's states, about 57 of them, when its pair records no
  moves.
- **The remaining alert.** It names the stand-in pin `a6babab21`, whose merge-queue run the facts didn't yet show.

## Transition

Tonight's coordinator ([run 47916255947](https://github.com/buster14a/buster/actions/runs/47916255947)) started at
20:51 UTC with main's code, so it runs as before even if #4450 merges tonight. The first coordinator to run #4450 is
the 9 December cycle's, on the evening of 8 December.

Main's worker after #4432 records every snapshot's and backlog run's base as its first parent (`9700x.yml`'s
`RECORD_PAIRED_BASE`). Suppose #4450 merged only after the 9 December pin. The new planner would then read that
snapshot as a pair covering only itself, and would put the legacy boundary at the pin's parent instead of at the pin.
That leaves the same states legacy, since the pin is complete either way. Old backlog runs are never read as probes:
a probe needs its state's `nightly.c` to declare `BUSTER_NIGHTLY_WORKER_PROBES`, which only #4450 states do.

## 8 December: the snapshot failed

The projection above assumed tonight's snapshot completes. It didn't: the 8 December snapshot of `d33112448`
([run 47959482162](https://github.com/buster14a/buster/actions/runs/47959482162)) completed 9 of its 10 blocks, but
the `programs` block's c073 failed where a `--tape` link of Lua outgrew the lean arenas
([#4473](https://github.com/buster14a/buster/issues/4473)). The compiler block's job also went red after its seal:
the runner couldn't write its own diagnostic log on a full disk. So the latest comprehensively measured state stayed
`ecfef4b6a` (1 December), and the 9 December cycle is the first coordinator to run #4450's planner without a recent
base.

`2026-12-08/` plans that cycle from a local coordinator dry run at 03:40 UTC on 8 December (`nightly.sh coordinate
--phase prepare --mode dry-run` on main's head `4c15876a2`, with `GITHUB_*` set as a pull request's run has them).
`results/dry-run-report.md` and `results/dry-run-plan.tsv` are its own output. `scripts/project.sh` then plans the
window at 02:05 Madrid on 9 December, with main's head as the pin and its hosted preparation done, by main's tool and
by [buster#4475](https://github.com/buster14a/buster/pull/4475)'s:

| | Main's planner (`4c15876a2`) | #4475's (`1db17f38d`) |
| --- | --- | --- |
| The snapshot's base | `ecfef4b6a` (1 December) | none, so the worker pairs it with its first parent `ff2b52faa` |
| States between them | 406 first-parent states | none |
| States in that span whose worker measures no probes | 400 (before #4450's merge `43a3b9b25`) | none |
| Build recipes (`build-benchmarks.sh config-id`) | `b53084c6...` against `15bb13de...` | the same, `15bb13de...` |

Under main's planner, c050 and c078 would refuse that pair: both exit 1 on compilers built by different recipes, so
the snapshot fails again and never becomes the next pair's base. Even with those cases fixed, a move across those
400 states could never be bisected, because none of their workers records a probe
([#4476](https://github.com/buster14a/buster/issues/4476)). #4475 records a pair across recipes as incomparable and
pairs a snapshot only across states a probe can bisect. The newest full state is the base only when every code state
between it and the snapshot is full or has a probe-capable worker; otherwise the dispatch names no base.

The pair under #4475's rule (`results/report-pair-rule.md`; run 99000000003 is the projection's row, completing with
no moves):

| | Window (09 Dec, 01:05 UTC) | Pair (09 Dec, 07:30 UTC) |
| --- | ---: | ---: |
| complete | 536 | 537 |
| ready | 402 | 0 |
| awaiting-pair | 398 | 0 |
| blocked or failed | 768 | 0 |
| legacy | 0 | 1,567 |
| Outstanding | 1,568 | none |

The legacy boundary is `ff2b52faa`, the pin's parent; the 7 December projection put it at 8 December's pin,
`d33112448`, so 1,567 states are legacy against its 1,556. The coordinator plans with main's code when it runs, but the
snapshot's worker runs the pinned state's workflow. #4475 therefore needs to merge before 20:50 UTC on 8 December,
when the 9 December cycle pins main's head, or that snapshot's c050 and c078 still refuse a pair across recipes.

```sh
cd 2026-12-08
xz -dk inputs/*.xz
# nightly-main from buster's tools/ci/nightly.c at 4c15876a2, nightly-rule at 1db17f38d, each built as below
scripts/project.sh ./nightly-main ./nightly-rule inputs results
```

## Reproduce

```sh
xz -dk inputs/*.xz
cc -std=c17 -O2 -fno-strict-aliasing -I tools/ci -o nightly tools/ci/nightly.c   # in buster at 766af92ee
scripts/project.sh ./nightly inputs results
```

The reports name runs 99000000001 and 99000000003, which do not exist: they are the projection's rows.
