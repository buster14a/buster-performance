# The nightly's failed attempts of 19 to 25 December 2026, and a cooldown replayed on them

For [buster#6510](https://github.com/buster14a/buster/issues/6510). `nightly-incident` made both files with buster's
branch `claude/ci-queue-tools-6529-6510-6513` ([guide](https://github.com/buster14a/buster/blob/main/docs/commands/ci.md)).
Nothing was scheduled, deferred or run on the 9700X for them.

- `evidence.tsv`: the 113 admitted nightly attempts created in those seven UTC days that didn't complete: first failing
  step, job times, and their state's workflow, bundle recipe and capability source. From the Actions API and Git.
- `report.md`: the attempts by first failing step, the spans they probed, and the replay of a 24-hour cooldown.

**The incident.** 84 attempts on 28 states failed in `Verify the bundle before executing any of its programs`. All have
bundle recipe `06a22012e5ca` and capability source `a0b96fc9b901`. That recipe compiles that source with no include
directory, and the source includes `<buster/base.h>`. Both blobs, compiled the same way in a cloud container, failed
with the same line; with `-Isrc` the source compiles.

**The replay.** 68 retries followed a failed attempt of the same pair. A cooldown defers 54 of them and keeps 14: 13
whose failure isn't proven, one on another recorded machine identity. For all 54 the planner, given the ledger of that
moment, picks the run that was really dispatched. No snapshot admission changes, and no deferred retry gave a result.

| | Deferred retries |
| --- | ---: |
| Avoided for good, at least and at most | 26, 54 |
| Minutes from dispatch to the last job's end | 288.5 |
| Minutes of 9700X jobs | 37.9 |
| Minutes of hosted jobs | 273.1 |
| Replacements whose pair has the same failure | 54 |

**What it doesn't show.** In place of every deferred retry the planner would have admitted another pair with the same
failure. So the cooldown would have saved failed runs in this incident, and shows no newly covered state. The minutes
overlap and aren't a gain. The replacements' own ends aren't fed back into later plans.

Inputs: `ledger.tsv` of artifact 18028915127 ([run 52160835623](https://github.com/buster14a/buster/actions/runs/52160835623)),
SHA-256 `1722ded0063dc40af31eff1b491f2ffb2f1ddb1e6c7ca353b0dd61fc4a2b74ba`, and `states.tsv` of `main` at the time,
SHA-256 `bc23b6a61faa0a0feb851496796366b39d0cbd788a958f1e2e38c27471d78742`.

```sh
nightly-incident collect --ledger ledger.tsv --since 1797638400 --until 1798243200 --evidence evidence.tsv
nightly-incident report --ledger ledger.tsv --states states.tsv --evidence evidence.tsv --since 1797638400 --until 1798243200 > report.md
```
