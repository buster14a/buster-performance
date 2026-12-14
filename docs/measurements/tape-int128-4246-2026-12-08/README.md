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

## `__float128` (#4246, PR #4579, stacked on #4569), 2026-12-09

The same measurement (`scripts/g2b.sh`, `scripts/g2c.sh`; rounds 3 to 6 in `results/`), with the `__float128` branch's
heads beside #4569's head (`head`) and main (`base`):

| build | commit | round 3 | round 4 | round 5 | round 6 |
| --- | --- | ---: | ---: | ---: | ---: |
| base (main) | `24439e29` | 174,194,802 | 174,193,822 | | |
| head (#4569) | `391b2b3e` | 174,152,683 | 174,152,675 | 174,151,926 | 174,151,515 |
| `__float128`, first | `84d5d6d5` | 174,217,193 | 174,216,058 | | |
| `__float128`, `3f14188f` | `3f14188f` | | | 174,185,465 | 174,185,481 |

The first head read **+64 K** over #4569's: every static scalar initializer ran the new class's terms of the pair masks,
and every conditional's join one more compare. `3f14188f` moved the initializer's case to a cold function reached
where the masks find no pair and folded the join's test under the 128-bit integers' mask: **+33.5 K (+0.019%)** over
#4569's head in both rounds, and the two PRs together **−9 K (−0.005%)** against main. (`f128.commit` names the last
build measured; the first's commit is in `run2.log`'s build.)
