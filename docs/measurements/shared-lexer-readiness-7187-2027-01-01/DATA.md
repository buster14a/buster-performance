# Raw observations

The table links to the trees that contain the measurements, including files moved off the current branch for size. Each archived stream is available at an immutable commit. [ARCHIVED.tsv](ARCHIVED.tsv) gives its path, exact byte count, object ID and commit. [RAW.sha256](RAW.sha256) and [SHA256SUMS](SHA256SUMS) cover the archived and retained files respectively.

[Replay instructions](REPLAY.md) · [Planned comparisons](comparisons.tsv) · [All startup pairings](pairs.tsv) · [Results](RESULTS.md)

## Corpus sweeps

Open `results/raw/` inside a linked directory. The first file for a cell is `pPAD-CORPUS.raw`. A mandatory retest adds `-again`. The current branch keeps the manifests, clocks, hashes and controller reports.

| Record | Files | Source |
|---|---:|---|
| embed0 | 64 | [ea73f7cc96](https://github.com/buster14a/buster-performance/tree/ea73f7cc96/docs/measurements/shared-lexer-readiness-7187-2027-01-01/sweeps/embed0) |
| embed2 | 64 | [879a52c665](https://github.com/buster14a/buster-performance/tree/879a52c665/docs/measurements/shared-lexer-readiness-7187-2027-01-01/sweeps/embed2) |
| fresh0 | 64 | [f63f1e2912](https://github.com/buster14a/buster-performance/tree/f63f1e2912/docs/measurements/shared-lexer-readiness-7187-2027-01-01/sweeps/fresh0) |
| original0 | 64 | [95fa6df79d](https://github.com/buster14a/buster-performance/tree/95fa6df79d/docs/measurements/shared-lexer-readiness-7187-2027-01-01/sweeps/original0) |
| original2 | 64 | [971edf97dd](https://github.com/buster14a/buster-performance/tree/971edf97dd/docs/measurements/shared-lexer-readiness-7187-2027-01-01/sweeps/original2) |
| packed0 | 64 | [2c529e3680](https://github.com/buster14a/buster-performance/tree/2c529e3680/docs/measurements/shared-lexer-readiness-7187-2027-01-01/sweeps/packed0) |
| packed2 | 64 | [f63f1e2912](https://github.com/buster14a/buster-performance/tree/f63f1e2912/docs/measurements/shared-lexer-readiness-7187-2027-01-01/sweeps/packed2) |
| paired0 | 64 | [119e1adf30](https://github.com/buster14a/buster-performance/tree/119e1adf30/docs/measurements/shared-lexer-readiness-7187-2027-01-01/sweeps/paired0) |
| paired2 | 64 | [95c72fe43a](https://github.com/buster14a/buster-performance/tree/95c72fe43a/docs/measurements/shared-lexer-readiness-7187-2027-01-01/sweeps/paired2) |
| tuned0 | 64 | [ac3fffd36e](https://github.com/buster14a/buster-performance/tree/ac3fffd36e/docs/measurements/shared-lexer-readiness-7187-2027-01-01/sweeps/tuned0) |
| tuned2 | 64 | [55e261f02e](https://github.com/buster14a/buster-performance/tree/55e261f02e/docs/measurements/shared-lexer-readiness-7187-2027-01-01/sweeps/tuned2) |

## Unbatched startup

Under the workload and placement, each attempt has a `raw.txt`. The first run uses two sets. The deciding retest uses four when required. This includes the negative baseline and discarded experiments.

| Record | Files | Source |
|---|---:|---|
| embed0 | 16 | [832c217f56](https://github.com/buster14a/buster-performance/tree/832c217f56/docs/measurements/shared-lexer-readiness-7187-2027-01-01/small/runs/embed0) |
| embed2 | 16 | [832c217f56](https://github.com/buster14a/buster-performance/tree/832c217f56/docs/measurements/shared-lexer-readiness-7187-2027-01-01/small/runs/embed2) |
| fresh0 | 16 | [60c6e4db99](https://github.com/buster14a/buster-performance/tree/60c6e4db99/docs/measurements/shared-lexer-readiness-7187-2027-01-01/small/runs/fresh0) |
| historical | 16 | [ea73f7cc96](https://github.com/buster14a/buster-performance/tree/ea73f7cc96/docs/measurements/shared-lexer-readiness-7187-2027-01-01/small/runs/historical) |
| kmatch0 | 16 | [a13a301028](https://github.com/buster14a/buster-performance/tree/a13a301028/docs/measurements/shared-lexer-readiness-7187-2027-01-01/small/runs/kmatch0) |
| kmatch2 | 16 | [a13a301028](https://github.com/buster14a/buster-performance/tree/a13a301028/docs/measurements/shared-lexer-readiness-7187-2027-01-01/small/runs/kmatch2) |
| match0 | 16 | [1876eff39a](https://github.com/buster14a/buster-performance/tree/1876eff39a/docs/measurements/shared-lexer-readiness-7187-2027-01-01/small/runs/match0) |
| match2 | 16 | [1876eff39a](https://github.com/buster14a/buster-performance/tree/1876eff39a/docs/measurements/shared-lexer-readiness-7187-2027-01-01/small/runs/match2) |
| original0 | 16 | [58a287ec21](https://github.com/buster14a/buster-performance/tree/58a287ec21/docs/measurements/shared-lexer-readiness-7187-2027-01-01/small/runs/original0) |
| original2 | 16 | [58a287ec21](https://github.com/buster14a/buster-performance/tree/58a287ec21/docs/measurements/shared-lexer-readiness-7187-2027-01-01/small/runs/original2) |
| packed0 | 16 | [60c6e4db99](https://github.com/buster14a/buster-performance/tree/60c6e4db99/docs/measurements/shared-lexer-readiness-7187-2027-01-01/small/runs/packed0) |
| packed2 | 16 | [60c6e4db99](https://github.com/buster14a/buster-performance/tree/60c6e4db99/docs/measurements/shared-lexer-readiness-7187-2027-01-01/small/runs/packed2) |
| paired0 | 16 | [0fcd567a77](https://github.com/buster14a/buster-performance/tree/0fcd567a77/docs/measurements/shared-lexer-readiness-7187-2027-01-01/small/runs/paired0) |
| paired2 | 16 | [0fcd567a77](https://github.com/buster14a/buster-performance/tree/0fcd567a77/docs/measurements/shared-lexer-readiness-7187-2027-01-01/small/runs/paired2) |
| replay0 | 16 | [a13a301028](https://github.com/buster14a/buster-performance/tree/a13a301028/docs/measurements/shared-lexer-readiness-7187-2027-01-01/small/runs/replay0) |
| replay2 | 25 | [a13a301028](https://github.com/buster14a/buster-performance/tree/a13a301028/docs/measurements/shared-lexer-readiness-7187-2027-01-01/small/runs/replay2) |
| s8a0 | 16 | [f63f1e2912](https://github.com/buster14a/buster-performance/tree/f63f1e2912/docs/measurements/shared-lexer-readiness-7187-2027-01-01/small/runs/s8a0) |
| s8a2 | 16 | [5d07eb512b](https://github.com/buster14a/buster-performance/tree/5d07eb512b/docs/measurements/shared-lexer-readiness-7187-2027-01-01/small/runs/s8a2) |
| t1match0 | 16 | [a13a301028](https://github.com/buster14a/buster-performance/tree/a13a301028/docs/measurements/shared-lexer-readiness-7187-2027-01-01/small/runs/t1match0) |
| t1match2 | 16 | [a13a301028](https://github.com/buster14a/buster-performance/tree/a13a301028/docs/measurements/shared-lexer-readiness-7187-2027-01-01/small/runs/t1match2) |
| tuned0 | 16 | [1876eff39a](https://github.com/buster14a/buster-performance/tree/1876eff39a/docs/measurements/shared-lexer-readiness-7187-2027-01-01/small/runs/tuned0) |
| tuned2 | 16 | [1876eff39a](https://github.com/buster14a/buster-performance/tree/1876eff39a/docs/measurements/shared-lexer-readiness-7187-2027-01-01/small/runs/tuned2) |
| wmatch0 | 16 | [1876eff39a](https://github.com/buster14a/buster-performance/tree/1876eff39a/docs/measurements/shared-lexer-readiness-7187-2027-01-01/small/runs/wmatch0) |
| wmatch2 | 16 | [1876eff39a](https://github.com/buster14a/buster-performance/tree/1876eff39a/docs/measurements/shared-lexer-readiness-7187-2027-01-01/small/runs/wmatch2) |

## Additional copies

These checks never replace a primary observation. The [supplemental table](tables/supplement.tsv) names the selected workload and pad.

| Record | Files | Source |
|---|---:|---|
| fresh0-wide | 2 | [971edf97dd](https://github.com/buster14a/buster-performance/tree/971edf97dd/docs/measurements/shared-lexer-readiness-7187-2027-01-01/small/runs/fresh0-wide) |
| original0-wide | 1 | [971edf97dd](https://github.com/buster14a/buster-performance/tree/971edf97dd/docs/measurements/shared-lexer-readiness-7187-2027-01-01/small/runs/original0-wide) |
| packed0-wide | 2 | [971edf97dd](https://github.com/buster14a/buster-performance/tree/971edf97dd/docs/measurements/shared-lexer-readiness-7187-2027-01-01/small/runs/packed0-wide) |
| paired0-wide | 8 | [971edf97dd](https://github.com/buster14a/buster-performance/tree/971edf97dd/docs/measurements/shared-lexer-readiness-7187-2027-01-01/small/runs/paired0-wide) |
| tuned0-copies | 2 | [55ec31c202](https://github.com/buster14a/buster-performance/tree/55ec31c202/docs/measurements/shared-lexer-readiness-7187-2027-01-01/small/runs/tuned0-copies) |
| tuned0-wide | 4 | [55ec31c202](https://github.com/buster14a/buster-performance/tree/55ec31c202/docs/measurements/shared-lexer-readiness-7187-2027-01-01/small/runs/tuned0-wide) |
| tuned2-copies | 2 | [55ec31c202](https://github.com/buster14a/buster-performance/tree/55ec31c202/docs/measurements/shared-lexer-readiness-7187-2027-01-01/small/runs/tuned2-copies) |
| tuned2-wide | 1 | [55ec31c202](https://github.com/buster14a/buster-performance/tree/55ec31c202/docs/measurements/shared-lexer-readiness-7187-2027-01-01/small/runs/tuned2-wide) |

## Counters, correctness and exploration

The event data include slot tables and perf output. Later screens use numbered text parts with individual stream checksums. The remaining small receipts are next to their tables.

| Record | Files | Source |
|---|---:|---|
| Diagnostic matrix | 12 | [ac3fffd36e](https://github.com/buster14a/buster-performance/tree/ac3fffd36e/docs/measurements/shared-lexer-readiness-7187-2027-01-01/checks/matrix) |
| Directive screens | 4 | [60c6e4db99](https://github.com/buster14a/buster-performance/tree/60c6e4db99/docs/measurements/shared-lexer-readiness-7187-2027-01-01/outliers/raw) |
| Events final0 | 18 | [ac3fffd36e](https://github.com/buster14a/buster-performance/tree/ac3fffd36e/docs/measurements/shared-lexer-readiness-7187-2027-01-01/counters/final0) |
| Events final2 | 18 | [ac3fffd36e](https://github.com/buster14a/buster-performance/tree/ac3fffd36e/docs/measurements/shared-lexer-readiness-7187-2027-01-01/counters/final2) |
| Later screen 1 | 6 | [119e1adf30](https://github.com/buster14a/buster-performance/tree/119e1adf30/docs/measurements/shared-lexer-readiness-7187-2027-01-01/successor/raw) |
| Later screen 2 | 6 | [119e1adf30](https://github.com/buster14a/buster-performance/tree/119e1adf30/docs/measurements/shared-lexer-readiness-7187-2027-01-01/successor/raw) |
| Later screen 3 | 6 | [119e1adf30](https://github.com/buster14a/buster-performance/tree/119e1adf30/docs/measurements/shared-lexer-readiness-7187-2027-01-01/successor/raw) |
| Later screen 4 | 10 | [95c72fe43a](https://github.com/buster14a/buster-performance/tree/95c72fe43a/docs/measurements/shared-lexer-readiness-7187-2027-01-01/successor/raw) |
| Per-child counts | 16 | [55ec31c202](https://github.com/buster14a/buster-performance/tree/55ec31c202/docs/measurements/shared-lexer-readiness-7187-2027-01-01/units) |
| Pilot trial1 | 4 | [58a287ec21](https://github.com/buster14a/buster-performance/tree/58a287ec21/docs/measurements/shared-lexer-readiness-7187-2027-01-01/pilots/trial1) |
| Pilot trial2 | 4 | [58a287ec21](https://github.com/buster14a/buster-performance/tree/58a287ec21/docs/measurements/shared-lexer-readiness-7187-2027-01-01/pilots/trial2) |
| Pilot trial3 | 37 | [58a287ec21](https://github.com/buster14a/buster-performance/tree/58a287ec21/docs/measurements/shared-lexer-readiness-7187-2027-01-01/pilots/trial3) |

The [automatic restore](tools/restore) fetches missing records and verifies their IDs and digests before recomputing the tables. It uses a temporary work directory. For a single file, from the measurement directory set `file` to an archived path and use a destination outside the checkout.

```sh
file=small/runs/tuned2/tiny/p0/attempt-1-n2/raw.txt
commit=$(awk -F '\t' -v p="$file" '$1==p{print $4}' ARCHIVED.tsv)
test -n "$commit"
git fetch --no-tags --no-write-fetch-head --depth=1 --filter=blob:none origin "$commit"
output=$(mktemp)
git show "$commit:$(git rev-parse --show-prefix)$file" >"$output"
awk -v path="$file" -v out="$output" '$2==path{print $1 "  " out}' RAW.sha256 | sha256sum -c -
printf '%s\n' "$output"
```
