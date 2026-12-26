# Reproducing the Wavefront sweep evidence

The compiler and timing driver come from [Buster](https://github.com/buster14a/buster). The reviewed sampling head is `407136e983300d13fc1b02a505dfb5d93d8b29d2`, the queue head is `69902d89283e7598004e9a8b8eca17a8329eb42d` and the queue baseline is `bb0ec75d2`. These PRs change benchmark tooling. Neither changes the timed compiler.

## Offline verification

Run in this directory with Clang 23.1.4 and glibc on Linux. Set `BUSTER` to an absolute path to the sampling head. Use a fresh temporary directory for generated files.

```sh
set -eu
out=$(mktemp -d)
record=$PWD
clang -O2 cores/analyze-load.c -lm -o "$out/analyze"
clang -O2 -I"$BUSTER/tools/wavefront" cores/verify-ratios.c -lm -o "$out/verify"
cp cores/times-*.tsv cores/groups.tsv "$out/"
(cd "$out" && ./analyze && ./verify)
cmp cores/core-calibration.csv "$out/core-calibration.csv"

clang -O2 queue/simulate-queue.c -lm -o "$out/simulate"
"$out/simulate" >"$out/model.out"
cmp queue/simulate-queue.out "$out/model.out"
clang -O2 queue/queue-model.c -lm -o "$out/from-cells"
(cd sampling && "$out/from-cells") >"$out/from-cells.out"
cmp queue/simulate-queue.out "$out/from-cells.out"
clang -O2 queue/mixed-check.c -o "$out/mixed-check"
for version in old mixed new; do "$out/mixed-check" "queue/$version.tsv"; done
```

The model from cell times warns about two long retry holds. Both policies use the same holds. The reader check feeds the 16 measured slots of each round through `wfs_read`. It fills in placeholders for unused receipt fields. It checks all 68 printed ratios within CSV rounding.

## Locked control experiment

One run on benchpress, Ryzen 7 9700X, performance governor and boost enabled, used one pinned worker per participating physical core, no SMT pair as two workers, separate output objects in tmpfs and separate executable copies. It ran under the shared lock with a 112 s timeout. The wrapper logged 97.48638 s from start through the final group. The compiler used the p0 placement and the pinned `buster-wf-cc` release flags. The files named in `cores/measured-inputs.sha256` were external runtime inputs or locally compiled binaries. SQLite sources came from the pinned Wavefront inputs. No binaries or third-party sources are included.

To rebuild the timed compiler from the sampling head, use its pinned toolchain and the following Bash commands in the same shell as above.

```sh
read -ra host < "$record/cores/core.host"
read -ra cflags <<<"$(sed -n 's/^buster-wf-cc compile //p' "$record/cores/driver.flags")"
read -ra ldflags <<<"$(sed -n 's/^buster-wf-cc link //p' "$record/cores/driver.flags")"
(
  cd "$BUSTER"
  clang "${host[@]}" "${cflags[@]}" -Isrc -DBUSTER_WF_HOT_PAD_BYTES=0 -c tools/wavefront/wf_cc.c -o "$out/cc.o"
  clang -DWF_PAD_BYTES=0 -c tools/wavefront/wf_pad.c -o "$out/pad.o"
  clang "$out/pad.o" "$out/cc.o" -o "$out/buster-wf-cc" "${ldflags[@]}"
)
sha256sum "$out/buster-wf-cc"
clang -O2 -I"$BUSTER/tools/wavefront" cores/core-load.c -lm -o "$out/core-load"
```

The timed compiler rebuild matched SHA-256 `180605e0077dd42fc67d244d3350c6f6df8988bc18b248dab116aad36407da6d`. The control harness includes `wf_bench.c` for its process-launch, affinity, copy and sibling helpers. It was built during development against an intermediate version of the unused CLI. Its original binary hash is recorded for identification. A comparison build from `45b142844` with the original pause expression and loop guard reproduced the entire binary outside the uncalled `wf_bench_cli_main` function. The final CLI differs. Reanalyzing the raw data needs no new hardware run.

The hardware command in a fresh directory with these six files was `~/buster-fast-bench/exclusive.sh timeout -k 3 112 ./core-load`, with the required `EXCLUSIVE_OWNER`, `EXCLUSIVE_TITLE` and `EXCLUSIVE_LINK` for [#6512](https://github.com/buster14a/buster/pull/6512). The controller used a single top-level lock for the entire control comparison. Follow the current benchpress rules for any new experiment.

Each `times-*.tsv` line gives phase, worker count, CPU, source, round, sibling busy percent and 16 process wall times in ns. Phase 0 ran one core at a time in order 2, 5, 0, 7, 3, 6, 1, 4. Phase 1 used eight workers together, then even and odd groups of four, then pairs four CPUs apart. Phase 2 repeated cores 2 and 5 alone. A group line records phase, width, starting CPU, group seconds and cumulative elapsed seconds. Throughput divides the sum of solo group times by the corresponding sum at each width, excluding the two final repeats.

Each worker used eight fresh files with identical compiler contents, kept across widths. Each source first ran every copy once and one warm-up round, then 25 counted rounds. Every round has two launches per copy, in main/head/head/main order twice. The second launch is the after-itself time. Divide the sum of the 25-round medians at zero-based slots 3, 5, 11, 13 by the sum at 1, 7, 9, 15. The reported difference is 100 × (ratio − 1). The reported per-core time averages all eight medians. Sibling activity of −1 on CPU 2 denotes its offline sibling.

## Cell replay and queue experiment

`sampling/replay.tsv` preserves the simulation inputs in order. A cell line contains its manifest ID, name, original seconds, replay seconds, counted rounds, original ratio and replay ratio. Sweep summary lines give the driver and counts. These 13 full-length records were collected from completed benchpress runs. The first 16 hex digits of the manifest SHA-256 identify each sweep. `sampling/perf-sources.tsv` maps matching archived manifests at `586e73f63c`, including duplicate locations for one sweep. Only one copy of each sweep was simulated. Full raw files for the other sweeps were available on the host. Where those files are available, build the replay from the sampling head and pass each sweep directory in the same order as the summary lines.

```sh
mkdir -p "$BUSTER/build"
clang -O2 -I"$BUSTER/build" sampling/replay.c -lm -o "$out/replay"
# "$out/replay" DIR1 DIR2 ... DIR13
```

The queue model builds holds using the original 100 s longest-cell budget, 0.17 s checking and 0.56 s settling per hold, plus 0.11 s per cell. It uses 20,000 shuffled orders per spacing, seed 6512, earliest request first, and one passive CI request at a uniformly selected time per run (seed 51413). It includes no other work or policy migration. Its wait times are estimates. In the output, cap 13 and 2 are global. Cap 1 applies to each of four queues. The shortened-sample variant in the summary uses the same burst model with the sampling PR’s `wfs_budget_ns` and recorded short prefixes.

`queue/mixed-lock.c` stands in for the shared lock in a local stress test. The three TSV files record job, turn, request time, acquisition time and release time in monotonic microseconds. The old and new binaries ran the real `--sweep run` loop with `BUSTER_SWEEP_PAUSE=0`. The new binary is byte-identical to the reviewed code. Each of four classes had six jobs, alternating old and new by batch of four in the mixed run. Each hold restored one pre-recorded cell and then waited 20 ms. A separate CI client waited 30 ms between its 3 ms holds. The check excludes CI requests after all 288 sweep turns ended. The separate cancellation test used `queue/test-lock.c` to hold seven controllers at known points while one queued and one admitted controller were stopped.
