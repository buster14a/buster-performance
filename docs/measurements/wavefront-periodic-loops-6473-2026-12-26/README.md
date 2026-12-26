# Skipping proven periods of counted loops (buster#6473)

`buster-wf-opt -O2 -fperiodic-loops`, off by default
([design](https://github.com/buster14a/buster/blob/main/docs/wavefront-periodic-loops.md),
[pull request](https://github.com/buster14a/buster/pull/6473)). Ryzen 7 9700X, under the shared lock.
These are speedups of **generated programs** with the option on. They say nothing about compiler throughput.

The kernels, whole programs and the first sweep were run by the session that wrote the pass (OpenAI Codex,
6b2ec7bb-7b14-83eb-964f-caf7f088a052) on commit `74c1f69e`'s code. The session that took the pull request over collected its
files from the 9700X and wrote the summary. That session's timing harness was not left there: only its binaries' hashes
(`binaries.sha256`), samples and logs were, so these rows can be recomputed but not rerun from here.

## Generated code: `kernels/`, `kernels.tsv`

`python3 summary.py kernels` prints `kernels.tsv`: 24 inputs, seven placements (0 to 3168; 3696 was built and never run),
25 rounds each, all five arms of a round on the same fresh input. `control` is a second copy of the base's code. The arms'
answers agree in every round, and no counter was multiplexed.

- **Long recurrences** take between 0.000007 and 0.0003 of the base's cycles, at 8 to 17 million turns.
- **A miss** (`walk_no_return`, `candy_miss`, `tiled_miss`) costs at most 0.53%.
- **Short calls** pay: up to +11% at 8 turns and +17% at none, where a call takes 7 cycles. At 127 to 1,024 turns, within 1.1%.
- **`wave`** moves by up to a factor of two between equal builds with its placement, so its short rows say nothing.

## Whole programs: `programs/`

AtCoder ABC179 E's third sample unchanged, and ABC241 E with a smaller count so that the plain loop finishes. Fork through
wait. Every run printed the expected answer.

| Input | Runs | Base -O2 | With the option | Clang -O3 | Cycle search by hand, Clang -O3 |
| --- | ---: | ---: | ---: | ---: | ---: |
| ABC179 E sample 3 | 4 | 25.1 s | 235.5 µs | 25.5 s | 408.2 µs |
| ABC241 E bounded | 32 | 1.966 s | 129.5 µs | 1.977 s | 132.9 µs |

## On current main

Buster `8cd93cbe` is the pass merged with main `ba27ff74` (#6357's encoder, #6465's inliner). Drivers of `74c1f69e` and
`8cd93cbe` write the same bytes for `tests/wavefront/opt_exec/periodic.c` with the option on, in its old and its new version.
`lift.py` computes the fixture's results for 2^60 turns by binary lifting and checks itself against plain runs.

## Compile time with the option off

`sweep/`: the whole pull request over main `ba27ff74`. Main's own layout puts `wf_warp_inactive_if` and
`wf_handle_directive` at one page offset for pads 0 and 3696, which `--sweep build` refuses. So both arms carry
`sweep/pad.patch`, which puts 64 bytes that never run before the warm section at pad 3696 and changes no other pad. Base `c0037a7d` is
main plus that patch, and head `e68b32e0` is that plus the diff of `8cd93cbe`. Neither commit was pushed.

`buster-wf-opt -O2`, head `e68b32e00` over its base `c0037a7d6` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `223bb2611cddab0a`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 0.9991 | 0.9984 | 0.9948 | 1.0037 | 1.0025 | 1.0036 | 0.9989 | 1.0000 | **1.0001** | 1.0037 | 1.0000 | 0.80% |
| shell | 1.0033 | 1.0007 | 0.9929 | 1.0001 | 1.0010 | 1.0055 | 0.9989 | 1.0035 | **1.0007** | 1.0055 | 1.0005 | 1.02% |

Within the 1% gate: the slowest placement reads 1.0055.

`sweep-old-base/` has the earlier session's sweep on `586e9254`: means 0.9997 and 0.9990, slowest placement 1.0049.
