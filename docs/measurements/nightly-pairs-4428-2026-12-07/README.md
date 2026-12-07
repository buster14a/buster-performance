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

## Reproduce

```sh
xz -dk inputs/*.xz
cc -std=c17 -O2 -fno-strict-aliasing -I tools/ci -o nightly tools/ci/nightly.c   # in buster at 766af92ee
scripts/project.sh ./nightly inputs results
```

The reports name runs 99000000001 and 99000000003, which do not exist: they are the projection's rows.
