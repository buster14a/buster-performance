# Tape path: `__int128` (#4246, PR #4569), 2026-12-08

G2 of #4243's step 2 for buster14a/buster#4569: the plain `-c` of the frozen corpus's `sqlite3.c`
(sha256 `0a409f16…`, the 9700X job's options), user instructions, `measure-compile --runs 3` pinned to CPU 2, each
run under the 9700X's lock, Release builds with the job's toolchain. Two rounds, base and head alternating
(`scripts/g2.sh`, the logs in `results/`, with `/proc/loadavg` and the busiest processes before and after each).

| build | commit | round 1 median | round 2 median |
| --- | --- | ---: | ---: |
| base (main) | `24439e29` | 174,194,939 | 174,194,964 |
| head | `391b2b3e` | 174,152,415 | 174,152,458 |

**Head − base: −42.5 K user instructions (−0.024%)**, the same in both rounds. The `FAILED` line in each log is
`tools/ci/compile-instructions.txt`'s band (165,911,043 ± 0.5%), which base fails by the same +4.99%: main's
baseline, not this change. The head's wait4 peak read 22,352 KiB against base's 33,904 in every run; not
investigated.
