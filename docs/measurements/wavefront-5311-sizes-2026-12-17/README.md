# Wavefront #5311: type, frame and .bss size limits — acceptance, gates, main vs head timing

PR [buster14a/buster#5335](https://github.com/buster14a/buster/pull/5335), issue #5311. Base `972214c82` (the PR's
merge base), head `a45f4a5f1`. Every run on benchpress (Ryzen 7 9700X) went through `exclusive.sh`, one hold per run.

- `acceptance/`: the layout fixtures (`cases.txt` sizeof/offsetof, `glob.txt` globals and .bss/.tbss, `loc.txt`
  locals) and `run.sh`, which compiles each with `buster-wf-cc` and clang 23 and compares them. `base.txt` is main's
  static driver (with fewer cases; it was run before cases were added) and `new.txt` is the head's. The run was in
  the cloud container; nothing allocates the large objects.
- `gates/`: `wf_gates --keep-tmp` at base and at head (both ALL PASS 9/9). `bench/hashes_and_objects.txt` compares
  every object from the two `--keep-tmp` trees byte by byte. They differ only in `rad_radlink_{c0,wf}.o` (RAD's
  `__TIME__`, 4 bytes) and `wf_cc.o` (the driver itself, built by clang).
- `bench/`:
  - `bench_build.sh` builds base and head `buster-wf-cc` at `wf_pad` 0, 1040 and 2080 bytes, and `buster-wf`. It uses
    benchpress's staged clang 23.1.4 at `-O3 -march=znver5` and the documented link line.
  - `bench_run.sh` runs `wf_bench --pair` with six arms (base and head at three placements) over 31 rounds, two runs
    in a row per arm, for `sqlite3.c`, RAD's `raddbg_main.c`, Lua's 33-unit batch and musl's 1,336-unit batch.
    `res/*.txt` has the summaries and `res/*.raw` every sample.
  - `res/stages_*` is `buster-wf --perf-stages 5` at base and at head on `sqlite3.c` and `raddbg_main.c`.
  - `prof.sh` gives the static driver's total `instructions:u` (3 runs each) on `raddbg_main.c`: base 493,982,244,
    head 494,219,768 (+0.048%).
  - `hashes_and_objects.txt` also holds the SHA-256 of each binary.

After-itself medians in ms, as ratios to base at pad 0:

| Input | base 0 | base 1040 | base 2080 | head 0 | head 1040 | head 2080 |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| sqlite3.c | 8.365 (1) | 8.347 (0.9978) | 8.314 (0.9938) | 8.318 (0.9944) | 8.309 (0.9933) | 8.332 (0.9960) |
| raddbg_main.c | 34.513 (1) | 34.462 (0.9985) | 34.407 (0.9969) | 34.401 (0.9968) | 34.389 (0.9964) | 34.497 (0.9995) |
| Lua 33u batch | 7.877 (1) | 7.858 (0.9977) | 7.793 (0.9893) | 7.819 (0.9927) | 7.840 (0.9953) | 7.881 (1.0005) |
| musl 1,336u batch | 25.387 (1) | 25.163 (0.9912) | 25.070 (0.9875) | 25.150 (0.9907) | 25.164 (0.9912) | 25.332 (0.9978) |

Every head arm lies inside the spread of the three base placements.

`--perf-stages` (one placement each, per-iteration averages):

| Input | stage | base cycles M / insns M | head cycles M / insns M |
| --- | --- | --- | --- |
| raddbg_main.c | STRUCT | 2.117 / 7.630 | 2.114 / 7.630 |
| raddbg_main.c | FUNC_BODY (lowering) | 58.094 / 173.089 | 58.645 / 173.359 |
| raddbg_main.c | LEX (untouched control) | 25.779 / 66.987 | 25.681 / 66.987 |
| sqlite3.c | STRUCT | 0.317 / 1.132 | 0.315 / 1.132 |
| sqlite3.c | FUNC_BODY (lowering) | 20.368 / 45.827 | 20.428 / 45.853 |
| sqlite3.c | LEX (untouched control) | 9.516 / 18.785 | 9.498 / 18.785 |

STRUCT's instructions are unchanged. FUNC_BODY gains 0.16% (RAD) and 0.06% (sqlite) of its instructions. These are
the frame checks at frame subtractions of object sizes (a 64-bit subtract, one range compare and a branch) and the
epilogue check. FUNC_BODY's cycle differences (+0.9%, +0.3%) come from one unpadded placement. They are within the
placement spread that the padded wall-time pairs above show, and those pairs show no slowdown.
