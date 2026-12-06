# Fixes for the failed `/bench full` of buster#1432 (2026-12-06)

The `/bench full` acceptance run of buster#1432 ([run 47635530106](https://github.com/buster14a/buster/actions/runs/47635530106),
record [`bench-full-acceptance-1432-2026-12-06`](../bench-full-acceptance-1432-2026-12-06/)) failed in two blocks. This record
holds the checks behind their fixes, all on Benchpress (Ryzen 7 9700X) under `exclusive.sh`, each build and each
measurement holding the lock for itself alone.

## Block-1: the collector's counters (buster#4285)

[buster#4285](https://github.com/buster14a/buster/pull/4285) adds `time-runs --uncounted`, which opens no counters.
`tools/ci/bench-run.sh` passes it to the collector that wraps each requested group. [c074-ab.sh](c074-uncounted/c074-ab.sh)
built the pull request's head `68485a3af872fa5dcaf58179a6f44708dc5af95d` natively (`./build.sh --config Release`) and
ran c074's `measure-tier1-rows` (with `--runs 3`) nested as a requested group nests it:

`time-runs` → `sh -c` → `measure-tier1-rows` → each lexer program, which counts itself.

The run took one warm-up and one measured run on CPU 2, once with the collector counting, as main's does now, and once
with `--uncounted`.

| Collector | Lexer rows rejected | `measure-tier1-rows` status | Collector's own counts |
| --- | ---: | ---: | --- |
| counting (main's) | all 3 in each run, `FAILED (status 0, counted 0)` in the warm-up | 1 | 0 (multiplexed) |
| `--uncounted` | 0 | 0 | none opened |

- **Counting.** In each run, all three lexer rows were rejected in the warm-up, including clang -O2's, which escaped in block-1
  ([rows](c074-uncounted/c074-counted-rows.txt), [timing](c074-uncounted/c074-counted-timing.txt)).
- **`--uncounted`.** Every row was counted, with user instructions the same across runs: Tier 0 920.03 M,
  `--tier1` 240.54 M, clang -O2 145.24 M ([rows](c074-uncounted/c074-uncounted-rows.txt),
  [timing](c074-uncounted/c074-uncounted-timing.txt)).
- **The lexers' own counters** read the same in both: 45.4, 2.2 and 0.76 cycles/B. So the programs ran the same way;
  only the nested counters changed.
- [ab.log](c074-uncounted/ab.log) is the script's summary, and [build-pr-tail.txt](c074-uncounted/build-pr-tail.txt) the
  build's last lines.
