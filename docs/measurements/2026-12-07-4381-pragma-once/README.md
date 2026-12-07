# #4381: `#pragma once` lookup in the tape front (device and inode table)

Issue: buster14a/buster#4381. Build: `./build.sh --config Release` on the 9700X (`benchpress`), base = `origin/main`
(`ed4b2de1c`), fix = this change's branch. Measure: `perf stat -x, -e cycles:u` on `build/compiler -c -w unit.c -o unit.o`
(`--no-tape` for the last row), median of 3 runs, user cycles. Units: `gen.py` (the generator), `measure.sh` (the run). The base was the worktree commit `ed4b2de1c` (main at the time);
headers: `po/p<i>.h` with `#pragma once` + one `extern`, or guarded with `#ifndef`; 1,000 / 4,000 /
16,000 headers each included once; the "few" unit has 4 `#pragma once` headers, 2,000 guarded headers, and the 4 again.

Object files of base and fix are byte-identical for every unit (`measure-run.log`, "same object" lines).

Raw: `base-*.perf`, `fix-*.perf` (three repeats each), `measure-run.log`, `measure.sh`.

| unit | base (origin/main) | fix (this PR) |
| --- | ---: | ---: |
| #pragma once, 1,000 headers | 4.1 M | 2.4 M |
| guarded, 1,000 | 2.2 M | 2.2 M |
| #pragma once, 4,000 | 35.6 M | 8.3 M |
| guarded, 4,000 | 8.5 M | 8.5 M |
| #pragma once, 16,000 | 470.0 M | 35.4 M |
| guarded, 16,000 | 34.7 M | 35.3 M |
| 4 `#pragma once` + 2,000 guarded, one unit | 4.5 M | 4.6 M |
| `--no-tape`, #pragma once, 16,000 | 99.6 M | 88.3 M |

The issue's own numbers (Zen 4, not the 9700X) were 759 M at 16,000 with `#pragma once` against 68 M guarded; the same
unit's base here is 470 M, the fix 35 M, the guarded 35 M.
