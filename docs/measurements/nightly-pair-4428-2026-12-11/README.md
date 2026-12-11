# The first completed nightly snapshot pair, 11 December 2026 (buster#4428, buster#2029)

This record is the evidence for closing buster#4428 (snapshot pairs, and bisection only where a measure moved) and for
buster#2029's acceptance record.

## The pair

[Run 48686960799](https://github.com/buster14a/buster/actions/runs/48686960799), attempt 1, measured the cycle's pin,
`0a49a1bff23c249afaa5a34613f79bbb43eb50ab`, from 01:03 to 02:11 UTC. The cycle's hosted preparation was
[run 48646853116](https://github.com/buster14a/buster/actions/runs/48646853116).

- **Pairing:** `paired_base` is `68090622c449f2278c46df402773adb0de1a65ba`, the pin's first parent, by buster#4475's
  rule.
- **Coverage record (`results/coverage-record.tsv`):** `outcome complete`, `coverage full`, `hardware admit`,
  `native passed`, `moves -`.
- **Campaign (`results/campaign-report.json`):** all 10 blocks complete on their first attempt. 73 cases ran and 5
  were skipped by their conditions (c010 and c051 run on pull requests only; c025, c028 and c032 run only where
  `changes` rules out their full forms). 1,017.8 s of the 1,500 s budget was charged.
- **c077 (`results/c077.log`):** 177,070,684 user instructions against the base's 176,863,090, +0.117%, inside the
  0.5% band.
- **Paired checker (`results/paired-verdict.json`):** pass. Wall −0.02%, interval −0.42% to +0.39%; A/A pass; 4 of 4
  units.
- **Program quality (`results/program-quality-verdict.json`):** `invalid_incomplete`. Lua is `unsupported` (Tier 1
  fallback); vector, calls and helpers pass; scalar, branches and sqlite are inconclusive.
- **Bisection:** none. No measure moved, so no probe was dispatched.
- **The 9700X lock (`results/lock-hold-wait.tsv`, `scripts/lock.sh`):** 15 jobs waited 3 to 77 s each (206 s in
  all) and held it 1,654 s in all.
- **/tmp (`results/tmp-sweep.tsv`):** every 9700X job logged the sweep step's usage before and after. The prepare job
  removed 288 entries.

## The coordinator and the observer

- **`results/nightly-report-2026-12-11.md`:** the coordinator's report after the window (09:31 Madrid,
  buster-performance `nightly-ledger` `73eef899865826834aeb07ec060672c66aa525a1`).
  - Snapshot complete.
  - 1,672 legacy states at or before `68090622c`.
  - Outstanding code coverage: none. Carried over: nothing retryable.
- **`results/nightly-reports-before.txt`:** the same report's lines from 9 November to 10 December, read from that
  ledger commit.
- **`results/observer-report.md` and `results/observer-observations.tsv`:** `nightly observe`, run read-only at buster
  main `4c970941e` on 11 December at about 09:45 UTC with
  `GITHUB_REPOSITORY=buster14a/buster bash tools/ci/nightly-observe.sh DIR`.
  - 2026-12-11 is `complete-at-pin`.
  - Of 35 closed cycles since 2026-11-07, 10 are complete and 25 incomplete.

## CI latencies

- **`results/ci-accounting-48683063480.md`:** the CI accounting of
  [run 48683063480](https://github.com/buster14a/buster/actions/runs/48683063480), 11 December at 00:36 UTC.
- **`results/runs-merge-group.tsv` and `results/runs-pull-request.tsv`:** the last 100 completed `9700x.yml` runs of
  each event, read with `scripts/latency.sh` at about 09:45 UTC.
  - Merge queue, 39 successful first attempts: p50 1,552 s, p95 1,910 s.
  - Pull requests, 64 successful first attempts: p50 717 s, p95 822 s.

## Pre-check before the pin

`results/precheck-c073-c074-10c7d0acd.log` holds c073 and c074, run on the 9700X at main `10c7d0acd` on 10 December
with `scripts/c073main.sh` and `scripts/c074main.sh`, one lock hold each. Both passed.

The compiler was built in a cloud session with `tools/ci/zen5-bundle.sh`'s settings (`BUSTER_HOST_ARCH=znver5
BUSTER_DEBUG_INFO=0 BUSTER_LINKER=lld BUSTER_BAKE=0 BUSTER_PGO=0 ./build.sh --config Release`). Its SHA-256 is
`c368d942899e7e3c597625d1e79a05155543b33756ab4113d628abca4f828e65`.
