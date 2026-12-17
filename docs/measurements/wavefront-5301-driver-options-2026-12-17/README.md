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
