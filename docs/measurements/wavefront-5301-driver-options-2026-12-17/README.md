# Wavefront #5301 driver options, include order and depfiles: main vs head on the 9700X

PR: https://github.com/buster14a/buster/pull/5336. Base: `main` at `972214c8` (the PR's merge base). Arms:
- `head` is `dca7c221`;
- `head2` is `499d1978`, the PR's head after the driver-overhead fix;
- `headMD`/`headMMD` are head (or head2) run with `-MD`/`-MMD`, which pay for the depfile.

Build, in a cloud container with clang 23.1.8, identical for every arm (`SHA256SUMS`):

```sh
clang -O3 -march=znver5 -fno-strict-aliasing -Wall -Wextra -Werror -Isrc -c tools/wavefront/wf_cc.c -o wf_cc.o
clang -O2 -c -DWF_PAD_BYTES=$PAD tools/wavefront/wf_pad.c -o pad.o        # PAD = 0, 1040, 2112
clang -static -Wl,--wrap=__register_frame_info -Wl,--wrap=__deregister_frame_info -Wl,-e,wf_cc_start pad.o wf_cc.o -o buster-wf-cc-p$PAD
clang -O3 -march=znver5 -fno-strict-aliasing -Wall -Wextra -Werror -Isrc tools/wavefront/wf_driver.c -o buster-wf -lm
```

Runs on benchpress, one `exclusive.sh` grant per run, CPU 2, `wf_bench --pair` (after-itself ratio):
- `bench.sh`: base vs head (`logs/hello.txt`, `sqlite3.txt`, `musl1336.txt`, `musl1336_dep.txt`, `stages_*`);
- `bench2.sh`: base vs head2 (`logs/*2.txt`);
- `pstat.sh` and `pstat2.sh`: `perf stat -r 200` of whole processes on the hello unit.

## Result (after-itself medians, ms; three placements each)

| Unit | base p0 / p1040 / p2112 | head2 p0 / p1040 / p2112 | head2 vs base (means) |
|---|---|---|---|
| hello (`#include <stdio.h>`) | 0.302 / 0.305 / 0.300 | 0.299 / 0.300 / 0.305 | −0.3% (base spread 1.8%) |
| sqlite3.c | 8.535 / 8.508 / 8.514 | 8.513 / 8.529 / 8.514 | −0.0% |
| musl 1,336-unit batch | 25.224 / 25.127 / 25.204 | 25.155 / 25.124 / 25.137 | −0.2% |

Depfile cost (only when `-MD`/`-MMD` is passed):
- **hello:** `-MD` 0.316 / 0.316 ms against head2's 0.299 / 0.300, about +5% (15 µs: one more file written and renamed).
- **musl batch:** `-MD` takes 61.6–61.8 ms against 25.1–25.4 ms, 2.43×; `-MMD` is the same (`musl1336_dep.txt`). With a depfile the batch turns header replay off: replay variants drop nested headers' entries. The preamble pool stays on.

`head` (before the fix) took 1.2–2.0% longer than base on hello. `perf stat` (`pstat2_*`) showed:
- head ran 11.3 K more user instructions and took 6 more page faults than base;
- head2 runs 141 more user instructions and takes 3 more page faults;
- head2's user cycles (606–608 K) lie within base's two placements (604–617 K).

`--perf-stages` gives identical per-stage instruction counts for base and head on hello (1.514 M) and sqlite3.c (99.377 M): the engine's paths are unchanged.

## After merging main (base `e1a78d29`, the new merge base)

Arms, built the same way, three placements each:
- `main` is `e1a78d29`;
- `pr` is `ac4317cf`, the merge with main;
- `pr2` is pr with the new engine fields at the end of `WfEngine`, an experiment that wasn't kept;
- `noreplay` is pr without the `dep_track` test in `wf_hdr_replay_on`, and `nostart` is pr without the `-iquote` search start (isolation builds);
- `pr3` is `e8cb2a94`, the PR's head: the replay switch moved to the cold `wf_hdr_rec_start_cold`.

Scripts: `bench3.sh`, `bench4.sh`, `bench6.sh` (pair timings), and `pstat3.sh`..`pstat6.sh` (whole-process `perf stat -r 20` on the musl batch).

**Musl batch, user cycles** (`pstat5`, p0):

| arm | user cycles |
|---|---|
| main | 113.30 M |
| pr | 114.03 M |
| noreplay | 113.40 M |
| nostart | 113.19 M |

Every non-main arm runs about 250 K more user instructions than main (+0.08%). Removing either change brings pr's cycles back to main's level, and moving the fields to the struct's end (pr2) doesn't. So the 0.7% was code placement in the batch's hot code, not work. pr3 keeps the hot code as in `noreplay`.

| Unit (no depfile) | main p0 / p1040 / p2112 | pr3 p0 / p1040 / p2112 | pr3 vs main (means) |
|---|---|---|---|
| hello | 0.305 / 0.304 / 0.302 | 0.300 / 0.298 / 0.304 | −1.0% |
| sqlite3.c | 8.565 / 8.579 / 8.558 | 8.554 / 8.543 / 8.541 | −0.2% |
| musl batch | 25.249 / 25.298 / 25.388 | 25.378 / 25.411 / 25.348 | +0.27% (main's spread 0.55%) |

The musl batch's counters (`pstat6`):
- user cycles: main 113.26 M / 112.74 M, pr3 113.44 M / 113.52 M, +0.4% against main's 0.46% spread;
- user instructions: +0.08%;
- branch misses: +1.5%.

**Depfile cost** (`hello6`, `musl1336_dep6`):
- hello `-MD`: 0.317 / 0.314 ms, about +4%.
- musl batch `-MD` and `-MMD`: 62.5–62.8 ms against 25.2–25.4 ms, 2.46×. A unit that writes a depfile replays nothing.

## Final: base `78f62761` (merge base after the second merge of main) vs head `9923bb68`

Arms `m7` and `p7`. Scripts: `bench7.sh`, `pstat7.sh`.

| Unit (no depfile) | main p0 / p1040 / p2112 | head p0 / p1040 / p2112 | head vs main (means) |
|---|---|---|---|
| hello | 0.305 / 0.297 / 0.302 | 0.300 / 0.298 / 0.304 | −0.3% |
| sqlite3.c | 8.532 / 8.584 / 8.544 | 8.500 / 8.509 / 8.525 | −0.4% |
| musl batch | 25.210 / 25.154 / 25.213 | 25.418 / 25.188 / 25.191 | +0.29% (p0 +0.83%, p1040 +0.14%, p2112 −0.09%) |

The musl difference is under head's own placement spread (0.9%). Two of its three placements equal main's.

Whole-process counters on the musl batch (`pstat7`):
- user instructions: +0.08% (≈190 a unit);
- user cycles: +1.5% at p0 and +0.5% at p1040, so they follow placement.

Depfile cost:
- hello `-MD`: 0.316 / 0.314 ms (+4%).
- musl batch `-MD`: 62.5–62.6 ms against 25.3–25.7 ms (2.44×).

## wf_gates on #5336's merge commit (`39ba8a84`), 9700X

`gates/gates.sh` ran `wf_gates`, one gate per `exclusive.sh` grant, with the 9700X's staged clang as the oracle and the `4961-fable52` corpora (`gates/gates-logs/`).

| gate | result |
|---|---|
| build, tile, ctest, sqlite, lua, musl, rad, san | PASS |
| self | FAIL |

`self` had 24 failures, all of them `-MD` depfile sets. The staged oracle clang lists its builtin headers under its own resource directory; the engine takes them from `/usr/lib/clang/23/include`. With the fixture comparing `lib/clang/N/include/` files by name (`gates/check.sh-fixed`, buster PR "Part of #5301" after #5336), `self` passes too (`gates-logs/self-fixed.txt`).
