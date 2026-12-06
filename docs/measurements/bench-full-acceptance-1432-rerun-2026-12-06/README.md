# `/bench full` acceptance rerun for buster#1432 (2026-12-06)

This is the `/bench full` rerun of buster#1432, made once the two failures of the morning's run were fixed. That run is
[`bench-full-acceptance-1432-2026-12-06`](../bench-full-acceptance-1432-2026-12-06/), and its fixes are in
[`bench-full-fixes-1432-2026-12-06`](../bench-full-fixes-1432-2026-12-06/). The rerun ran on the comment-only acceptance
PR buster#4136 and **passed**: all eight blocks completed, with every planned group complete.

## What changed since the failed run

- **Block-1 (c074).** [buster#4285](https://github.com/buster14a/buster/pull/4285) adds `time-runs --uncounted`, and
  `tools/ci/bench-run.sh` now times each requested group with it. The collector opens no counters, so the lexer
  programs' own counters and `measure-tier1-rows`' counters no longer multiplex on the 9700X's six core counters.
- **Block-2 (c077).** [buster#4313](https://github.com/buster14a/buster/pull/4313) restates
  `tools/ci/compile-instructions.txt` at main's own count, 174,222,426, and attributes each move.
  [#4132](https://github.com/buster14a/buster/pull/4132) (+6.09 M) is reported as a regression on
  [#3820](https://github.com/buster14a/buster/issues/3820).

## Request and identities

- Head `69a5c935462a0c30674bb77a03dfe4528610301c` (tree `ae6843c35a3361354168884d6f0a2fe708b94b80`). This is the same
  comment-only change to `src/buster/compiler/inflate.c`, moved with its sign-off onto main `3694fe9bc`.
- Base `3694fe9bc759d6b1e58e645d9c8130fe97c182ec` (tree `5966389bfa9aaaaf11087acd5ea3e4da43ef4e27`).
- Controller `61a04307e6f0ce62edbb18f1bb001ff30912706e`, which matches the base in `profile.c` and `profile_order.h`.
- Recipe digest `c0a39493…`, recomputed here from the controller's tree. Corpus `391e729a…`, selection `94e14d9e…`,
  request key `00b61928…`. The request artifact's files are in [request/](request/).
- Exact shared-runner review: [review 6212508892](https://github.com/buster14a/buster/pull/4136#pullrequestreview-6212508892)
  (COMMENTED, `Reviewed for shared runner: 69a5c935…` on that head, at 18:55:15 UTC).
- Command: [comment 7462909614](https://github.com/buster14a/buster/pull/4136#issuecomment-7462909614) at 18:55:30 UTC,
  after the 6-hour full-request cooldown from the 09:52:40 UTC request.
- Request run: [47688219241](https://github.com/buster14a/buster/actions/runs/47688219241). Worker:
  [run 47688308475](https://github.com/buster14a/buster/actions/runs/47688308475). Report:
  [comment 7462921179](https://github.com/buster14a/buster/pull/4136#issuecomment-7462921179).
- Head and base executables are the same, `950584ae6f27…`, with the same configuration in every block.
- All eight blocks ran on one installed runtime, `a68b2733ae52179e3ede6ec05e3c5d484226a475ee467265ace3bcbf921e6355`, on
  `buster-zen5-9700x` from 19:17:00 to 20:08:28 UTC ([worker-jobs.tsv](worker-jobs.tsv)).

## Verification

[verify.sh](verify.sh) is the script used for the failed run, unchanged. It downloads every artifact and checks:

- each zip against GitHub's digest;
- `sha256sum -c SHA256SUMS`, and that the sums cover every member;
- the record's identities against the request, and its groups against the plan that the controller's
  `bench-run plan` makes;
- each group's `timing.txt` hash and size;
- that the controller's reader replays each group (`bench-run report --mode full --rounds 1`) to the record's metric;
- the receipts (identities, collector, `exit_helper=0`), binaries, configuration and runtime.

[verify-summary.txt](verify-summary.txt) has its output:

| Block | Members | Status | Planned groups | Complete metrics |
| --- | ---: | --- | --- | ---: |
| block-0 | 59 | complete, exit 0 | 7 of 7 | 7 |
| block-1 | 205 | complete, exit 0 | 7 of 7 | 7 |
| block-2 | 1411 | complete, exit 0 | 7 of 7 | 7 |
| block-3 | 51 | complete, exit 0 | 7 of 7 | 7 |
| block-4 | 51 | complete, exit 0 | 7 of 7 | 7 |
| block-5 | 58 | complete, exit 0 | 8 of 8 | 8 |
| block-6 | 56 | complete, exit 0 | 8 of 8 | 8 |
| block-7 | 51 | complete, exit 0 | 7 of 7 | 7 |

- All 1,942 members match their sums, and all 58 replays match their records.
- Each block's `record.json`, `SHA256SUMS` and `receipts.tsv` are under [receipts](receipts/). The artifact IDs, sizes
  and digests are in [artifacts.tsv](artifacts.tsv).
- The published report agrees: "8 complete blocks, 0 incomplete/invalid, 0 unavailable".
- The head's 45 hosted checks passed: 22 passed and 23 were skipped, among them its Benchpress jobs
  ([run 47654717323](https://github.com/buster14a/buster/actions/runs/47654717323)).

### The merge queue stayed off Benchpress

The 7 `merge_group` runs created from 18:49 to 19:57 UTC hold 700 jobs ([runs](merge-queue-runs.tsv),
[jobs](merge-queue-jobs.tsv), listed at 20:13 UTC):
- 557 were given hosted `ubuntu-26.04` runners, 9 of them still running;
- 143 were skipped with no runner, among them every run's `prepare-zen5`, so no later job of theirs can reach the
  9700X;
- none ran on `buster-zen5-9700x`.

## Block-1: c074's lexer rows

In both of the group's invocations (warm-up and measured), `measure-tier1-rows` counted every lexer row. No row was
rejected ([excerpt](excerpts/block-1-tier1-rows-lexer.txt)):

| Lexer built by | User instructions (11 runs, median) | Median wall |
| --- | ---: | ---: |
| Tier 0 | 920,060,037 and 920,059,649 | 65.28 and 65.14 ms |
| `--tier1` | 240,567,070 and 240,567,130 | 12.00 and 11.96 ms |
| clang -O2 | 143,459,821 and 143,459,772 | 7.66 and 7.65 ms |

The collector's own line reads `0 user cycles, 0 instructions`, as `--uncounted` prints it
([timing.txt](excerpts/block-1-tier1_programs-timing.txt)). None of the 58 groups' `timing.txt` files carries the
"weren't counted" note.

## Block-2: c077's count

`full-extra` held sqlite3.c's default compile at medians of **174,277,017** and **174,276,998** user instructions. That
is +0.031% of the restated 174,222,426, within the ±0.5% band
([excerpt](excerpts/block-2-c077-compile-instructions.txt)). `tier1-certificate`, which the failed run never reached,
completed.

A znver5 build of the base on Benchpress read 174,222,998 and 174,223,025 earlier in the day, under `exclusive.sh`.
The bundle's build, made on a hosted runner, reads about 54 K more (0.03%).
