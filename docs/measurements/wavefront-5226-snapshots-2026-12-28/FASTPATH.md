# How much overhead can the ordinary driver afford?

**A fixed cost of 25 µs would have exceeded 1% on at least one of the recorded unoptimized cells.** Worker startup, preparation, validation logs and fragment queues should be absent from a direct one-thread invocation. Dispatch at the driver boundary. Keep `WfEngine *` as a direct argument in hot paths. Verify generated code and remeasure the complete binary even when the change is cold. Code placement alone can move results by an amount comparable to the gate.

## What was measured

I reconstructed the two [December 27 sweeps for the final review of #6564](https://github.com/buster14a/buster-performance/tree/a4962dd3ba6c0fbb0a9389ede396a764739ed007/docs/measurements/wavefront-6506-phase2-final-2026-12-27) from their raw records. These were **one-core** runs on the Ryzen 7 9700X, pinned to CPU 2, using Clang 23.1.4 and `znver5`. The numbers cover the stock ready-set change at [14edcc504](https://github.com/buster14a/buster/commit/14edcc5040bface4366eeccf7bf7cb86426c408d) against [5160460ab](https://github.com/buster14a/buster/commit/5160460ab17416493582f3a9b00ae73c2e239dc5). The measured head tree was `bb9d0d4d8`. The later merge used in the [independent lowering study](ISOLATION.md) has tree `ab6e2c5cb`. Neither sweep ran a worker pool, the research observer or a snapshot candidate. The historical qualification cannot establish a one-thread pass for a future implementation.

The table reports the head time averaged over eight placements. Each placement uses four distinct copies of the build. The budget columns multiply the head time by 1% and 15%. They indicate the scale of a future comparison against a similar baseline. The 15% applies to **whole cold elapsed time**. The project still requires a separate ≥2× deferred result for the [parallel experiment](https://github.com/buster14a/buster/issues/5226).

| Driver and unit | Mean head ms | 1% µs | 15% ms | Mean head / base | Slowest ratio | Largest possible 25-round ratio |
|---|---:|---:|---:|---:|---:|---:|
| `cc` RAD Debugger | 34.764 | 347.6 | 5.215 | 0.9970 | 0.9990 | 1.0032 |
| `cc` radbin | 9.774 | 97.7 | 1.466 | 0.9960 | 1.0036 | 1.0056 |
| `cc` lnk | 12.592 | 125.9 | 1.889 | 1.0005 | 1.0036 | 1.0066 |
| `opt -O2` RAD Debugger | 105.171 | 1,051.7 | 15.776 | 0.9997 | 1.0044 | 1.0070 |
| `opt -O2` radbin | 28.253 | 282.5 | 4.238 | 0.9974 | 1.0021 | 1.0053 |
| `opt -O2` lnk | 48.212 | 482.1 | 7.232 | 0.9996 | 1.0052 | 1.0072 |

The optimizing driver includes other work. Never transplant the historical deferred fractions to these rows. The full summary includes SQLite, shell, Lua, musl and c-testsuite as well. In `cc` the smallest placement-specific 1% allowance was **24.39 µs** on c-testsuite. Its worst measured ratio was 1.009185. The slowest ratio of any `opt` corpus was 1.007030 on musl. All 128 cells passed on the first attempt for this earlier change.

## How strong is this evidence?

* The [independent reader](placement.c) checks 35,904 sample slots in order. It excludes the first executions and warm-up. It verifies round, slot, arm, preceding arm, file, preceding file, self/other state, positive wall time and completion receipt. It takes the median of each file's 13 to 25 after-itself observations. The ratio is the mean of four head medians divided by the mean of four base medians. A fresh process runs for each sample. Each after-itself observation immediately follows a separate process invoking the same file.
* For every odd checkpoint from round 13 through 23, a file's final median of 25 can be no lower than the 13th largest recorded value and no higher than the 13th smallest. Divide upper head sums by lower base sums and vice versa. A short run can finish only when the worst ratio is strictly below 1.0075 and either extreme is within 0.005 of the current ratio. The reader verifies both endpoints and that no earlier checkpoint qualified. **125 cells** stopped early and **three** ran all 25 rounds. All 16 published corpus rows match byte for byte, including controls and spreads.
* These are deterministic bounds on the **existing files**. They cannot bound the next build. The spread between copies of the same base `cc` reached 1.14% on RAD Debugger, 0.69% on radbin and 0.86% on lnk. Across all corpora the largest base spread was 2.04% on `cc` and 2.59% on `opt`. A single placement or a grand mean is inadequate.
* Per-placement results include faults and peak RSS from the individual processes, each summarized independently with the same median and averaging rule. The unoptimized head averaged about 1.9, 1.8 and 1.8 additional faults per RAD run, respectively. With optimization the differences reversed sign. These observations cannot isolate the cost of the new ready bitmaps, a snapshot or a worker. For a future worker experiment capture whole-process user and kernel cycles, per-worker memory, page policy and lifetime, and the number of handoffs separately.

Use the [current qualification protocol](https://github.com/buster14a/buster/blob/560d650c9f636f49f7e87ac10687f62c8c5779d1/docs/commands/wavefront-timing.md) for a new comparison after approval. Rebuild both sides at all eight placements and include every corpus. Any first result over 1.01 requires 25 rounds with twice the copies at that placement. Keep an unmodified parent as the comparator. A local observer's helper timings and the old sweep's differences are unsuitable substitutes.

## Reproduce the historical calculation

Use the pinned performance checkout. The target checks the digest of the published hash list, its 141 entries, both output tables and the original published rows. It accepts only the pinned first-pass files. Normal and sanitizer checks used GCC 14.2.

```sh
rev=a4962dd3ba6c0fbb0a9389ede396a764739ed007
dir=docs/measurements/wavefront-6506-phase2-final-2026-12-27
mkdir -p evidence
git -C /path/to/buster-performance archive "$rev" "$dir" | tar -C evidence -xf -
make placements Q="$PWD/evidence/$dir" OUT=build-placements
make placements Q="$PWD/evidence/$dir" OUT=build-placements-san \
  CFLAGS='-std=c17 -O1 -g -no-pie -Wall -Wextra -Werror -fno-omit-frame-pointer -fsanitize=address,undefined -fno-sanitize-recover=all'
```
