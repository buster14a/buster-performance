# Tape tag scope check (#4378), before and after

Raw measurements for buster14a/buster#4378. The fix is buster14a/buster commit `950d8162e` (PR linked from the issue); the base is `ed4b2de1c` (origin/main at the time).

- Host: benchpress, Ryzen 7 9700X, Release builds (`./build.sh --config Release`), both trees built on the same host: `before/` at the base, `after/` with the fix applied.
- Command: `./build/compiler -c -w tags-N.c -o tags-VARIANT-N.o` under `perf stat -x, -e cycles:u`, one lock hold per run (`exclusive.sh`).
- Input: N file-scope `struct Si { int a; };`, then one function that redefines each `struct Si { long b; }; r += sizeof(struct Si);` (the generator is in measure.sh).
- Files: `timing.log` (all 18 runs, including the first pass and the rerun of the repetitions after the first pass stopped), `perf-*.txt` (the raw perf output), `measure.sh` and `measure-rest.sh`, `build-*.log`, `shadow_body.c` (the shadowing check run after the fix, which printed 641814).

Summary (cycles:u):

| N | before | after |
| ---: | ---: | ---: |
| 5,000 | 23.8–25.4 M | 7.3–7.7 M |
| 20,000 | 288–302 M | 28.8–30.7 M |
| 80,000 | 4.49–4.54 G | 123–126 M |
