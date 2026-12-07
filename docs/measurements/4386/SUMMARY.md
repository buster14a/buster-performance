# #4386: -MD dependency records by device and inode (measurements)

Host: benchpress (Ryzen 7 9700X), Release builds via `./build.sh --config Release`, each run under `exclusive.sh`. Base = `ed4b2de1c` (origin/main at the time); fix = `912c6547d` (branch `claude/tape-md-dependencies-4386-01893c`). Units: `unit<N>.c` includes N guarded headers `inc/h<i>.h` (issue recipe, `-c -w`). Metric: `perf stat -e cycles:u`, pinned `taskset -c 2`.

| units | mode | base cycles (u), 2 runs | fix cycles (u), 2 runs | median base | median fix |
| ---: | --- | --- | --- | ---: | ---: |
| 1000 | -MD | 3,247,844 / 3,386,719 | 3,305,497 / 2,685,690 | 3.32 M | 3.00 M |
| 16000 | -MD | 181,919,765 / 197,235,000 | 66,563,723 / 48,495,011 | 189.6 M | 57.5 M |
| 16000 | no -MD | 35,298,514 / 35,582,234 | 35,498,387 / 35,103,670 | 35.4 M | 35.3 M |

The 16000-header -MD unit drops from about 190 M to about 57 M user cycles (3.3x). The no -MD path is unchanged within noise.

Dependency files: `base-unit<N>.d` and `fix-unit<N>.d` are byte-identical after normalizing the target name (the object name differed per run), for N=1000 and N=16000.

Tests: `./build/compiler test-tape` on the fix build exits 0 (see test-tape-fix.log).

Not measured here: the issue's original host (Zen 4 laptop), the 64,000-header unit, strace counts after the change.

---
Agent session: unavailable to this session (no session identifier or share URL is exposed)
Model: Anthropic / claude-haiku-5-5
