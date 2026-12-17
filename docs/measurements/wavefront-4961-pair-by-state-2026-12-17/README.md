# `wf_bench --pair` by state (buster#5266, part of #4961), 2026-12-17

`wf_bench --pair` used to run one process per arm a round, rotating the start slot, and report the median of the
per-round ratios. A fresh compiler process is faster after a run of its own binary than after another arm's, so with
two arms its rounds alternated between the two states and the median landed on round 0
([the recount](../wavefront-4961-ceiling-review-2026-12-17/README.md), section 7). The new `--pair`
(buster commit `6f258cbb`, branch `claude/nifty-brahmagupta-r21fir`, `tools/wavefront/wf_bench.c` SHA-256
`35d6c45d7e03e07a5fe90cefc1c45596b7fa830019d03d369acedab37af2092e`) runs each arm twice in a row in every round,
in the order given: an arm's first run follows the other arm, its second follows itself. Each sample carries its
predecessor; round 0 is warm-up and not counted; the summary gives each arm's median in each state and the ratios
of those medians. Gates use the after-itself ratio.

This record checks #5266's gates on the Ryzen 7 9700X (`benchpress`), CPU 2 (its SMT sibling offline), each
`wf_bench` run in its own hold of the 9700X lock (`scripts/lock.sh`, `scripts/pair.sh`), objects on `/dev/shm`,
with the arguments of #5212's `ab_7.sh` (`scripts/args.sh`).

- **Binaries.** "Rebuilt": base `a0d290fd` and candidate `75b66165` (#5212's merged head; its record's commit
  `5c9d1387` is no longer on GitHub), built with #5212's flags and CI's clang 23.1.4 (`scripts/build.sh`,
  `build_*.log` with SHA-256 and `nm`). "#5212's own binaries": the files its record measured, still on the host,
  SHA-256 equal to its `provenance_and_nm.txt` (`orig/sha256.txt`).
- **Old `wf_bench`** is main's at `c4a534a1` (`wf_bench_main` in `build_bench.log`), run with 7 rounds as #5212's
  record was; its samples are recounted by predecessor with `scripts/analyze.py`, which reproduces the recount's
  table from #5212's receipts exactly (`recount/orig_recount.txt`).
- New `wf_bench` cells use 11 counted rounds (11 samples per arm and state); the A/A gate was also run at 31.

### After itself, the state a gate uses (`p0`, `p1040`, `p2096`)

| corpus | recount of #5212's receipts (n=3) | new `wf_bench`, #5212's own binaries (n=11) | new `wf_bench`, rebuilt (n=11) | old `wf_bench`'s samples, rebuilt (n=3) |
| --- | --- | --- | --- | --- |
| `sqlite3.c` | 0.9924, 0.9830, 0.9864 | 0.9891, 0.9871, 0.9870 | 0.9935, 0.9888, 0.9848 | 0.9938, 0.9917, 0.9856 |
| `shell.c` | 0.9497, 0.9460, 0.9415 | 0.9480, 0.9493, 0.9447 | 0.9560, 0.9505, 0.9416 | 0.9518, 0.9519, 0.9397 |
| `raddbg_main.c` | 0.9891, 0.9819, 0.9838 | 0.9891, 0.9784, 0.9844 | 0.9899, 0.9885, 0.9866 | 0.9893, 0.9870, 0.9875 |
| `radbin_main.c` | 0.9448, 0.9424, 0.9411 | 0.9427, 0.9345, 0.9415 | 0.9472, 0.9377, 0.9378 | 0.9460, 0.9376, 0.9358 |
| `lnk.c` | 0.9539, 0.9476, 0.9498 | 0.9473, 0.9388, 0.9516 | 0.9475, 0.9461, 0.9493 | 0.9491, 0.9468, 0.9495 |
| Lua batch | 0.8923, 0.8840, 0.8839 | 0.8794, 0.8881, 0.8843 | 0.8956, 0.8815, 0.8838 | 0.8947, 0.8793, 0.8833 |
| musl batch | 0.9207, 0.9169, 0.9116 | 0.9084, 0.9151, 0.9154 | 0.9152, 0.9053, 0.9047 | 0.9178, 0.9040, 0.9072 |

Within 0.5 points of the recount: 16 of 21 cells on #5212's own binaries, 14 of 21 rebuilt.

### After the other arm

| corpus | recount (n=3) | #5212's own binaries (n=11) | rebuilt (n=11) |
| --- | --- | --- | --- |
| `sqlite3.c` | 0.9865, 0.9847, 0.9829 | 0.9854, 0.9813, 0.9841 | 0.9911, 0.9844, 0.9835 |
| `shell.c` | 0.9511, 0.9501, 0.9439 | 0.9507, 0.9522, 0.9462 | 0.9551, 0.9512, 0.9450 |
| `raddbg_main.c` | 0.9819, 0.9734, 0.9755 | 0.9807, 0.9715, 0.9789 | 0.9826, 0.9789, 0.9772 |
| `radbin_main.c` | 0.9244, 0.9161, 0.9170 | 0.9197, 0.9143, 0.9188 | 0.9297, 0.9183, 0.9212 |
| `lnk.c` | 0.9352, 0.9232, 0.9270 | 0.9273, 0.9198, 0.9339 | 0.9295, 0.9301, 0.9358 |
| Lua batch | 0.8971, 0.8888, 0.8884 | 0.8856, 0.8928, 0.8878 | 0.9002, 0.8846, 0.8870 |
| musl batch | 0.8955, 0.8936, 0.8879 | 0.8833, 0.8891, 0.8898 | 0.8939, 0.8797, 0.8801 |

### What the old `--pair` reports: the per-round median

| corpus | #5212's record | old `wf_bench`, rebuilt, this record |
| --- | --- | --- |
| `sqlite3.c` | 0.9797, 0.9770, 0.9709 | 0.9844, 0.9832, 0.9760 |
| `shell.c` | 0.9386, 0.9405, 0.9295 | 0.9357, 0.9333, 0.9248 |
| `raddbg_main.c` | 0.9807, 0.9715, 0.9780 | 0.9858, 0.9807, 0.9784 |
| `radbin_main.c` | 0.9231, 0.9108, 0.9118 | 0.9200, 0.9112, 0.9120 |
| `lnk.c` | 0.9247, 0.9145, 0.9233 | 0.9291, 0.9240, 0.9282 |
| Lua batch | 0.8997, 0.8871, 0.8895 | 0.9039, 0.8889, 0.8924 |
| musl batch | 0.8974, 0.8925, 0.8886 | 0.8943, 0.8833, 0.8851 |

### The five cells of #5212's own binaries more than 0.5 points from the recount, run again

| cell | recount (n=3) | new, first (n=11) | new, second (n=11) | old `wf_bench`'s after-itself samples (n=3) | new, third (n=11) | old per-round median |
| --- | --- | --- | --- | --- | --- | --- |
| `lnk.c` `p0` | 0.9539 | 0.9473 | 0.9470 | 0.9476 | 0.9458 | 0.9199 |
| `lnk.c` `p1040` | 0.9476 | 0.9388 | 0.9378 | 0.9386 | 0.9364 | 0.9181 |
| `radbin_main.c` `p1040` | 0.9424 | 0.9345 | 0.9314 | 0.9338 | 0.9352 | 0.9086 |
| Lua batch `p0` | 0.8923 | 0.8794 | 0.8819 | 0.8833 | 0.8794 | 0.8836 |
| musl batch `p0` | 0.9207 | 0.9084 | 0.9058 | 0.9079 | 0.9080 | 0.8826 |

### A/A: one binary (`cand/buster-wf-cc-p0`) under two names, second arm over first, three runs in a row

| arms | rounds | `sqlite3.c` after itself | `sqlite3.c` after other | `radbin_main.c` after itself | `radbin_main.c` after other |
| --- | --- | --- | --- | --- | --- |
| copies x, y (`aa/`) | 11 | 0.9978, 0.9991, 0.9975 | 1.0011, 0.9982, 1.0008 | 1.0001, 0.9985, 0.9974 | 1.0031, 1.0014, 1.0012 |
| y, x (`aa_swap/`) | 11 | 1.0002, 0.9978, 1.0002 | 0.9990, 0.9993, 0.9992 | 1.0009, 1.0004, 0.9992 | 0.9985, 0.9984, 1.0000 |
| one file x, two labels (`aa_same/`) | 11 | 0.9981, 1.0009, 0.9985 | 0.9987, 0.9987, 0.9971 | 0.9981, 0.9980, 0.9980 | 0.9999, 1.0028, 1.0005 |
| fresh copies p, q, `--reflink=never` (`aa2/`) | 11 | 0.9980, 0.9982, 0.9986 | 0.9996, 0.9978, 0.9988 | 1.0022, 1.0024, 1.0000 | 1.0028, 1.0031, 1.0016 |
| copies x, y (`aa31/xy_*`) | 31 | 0.9990, 0.9989, 0.9988 | 1.0003, 1.0010, 0.9985 | 0.9985, 0.9989, 0.9992 | 1.0021, 1.0026, 1.0032 |
| copies p, q (`aa31/pq_*`) | 31 | 0.9986, 0.9998, 0.9995 | 0.9985, 0.9970, 0.9985 | 0.9999, 0.9993, 0.9988 | 1.0012, 1.0025, 1.0032 |
| y, x (`aa31/yx_*`) | 31 | - | - | 0.9995, 0.9983, 0.9983 | 0.9998, 0.9990, 0.9994 |
| one file x, two labels (`aa31/xx_*`) | 31 | - | - | 0.9996, 0.9984, 0.9998 | 1.0009, 1.0011, 1.0004 |

## Reading

- **Gate 1, A/A within 0.3% in both states, three times in a row.** After itself, the state a gate uses, every run
  is within 0.26% at 11 rounds and within 0.17% at 31. After the other arm, `sqlite3.c` stays within 0.30%, and
  `radbin_main.c` reads 1.0031 once in each 11-round trio of two copies and 1.0032 once in each 31-round trio. With
  the order swapped the same copies read 0.9984 to 1.0000, and one file under both labels 0.9999 to 1.0028 at 11
  rounds and 1.0004 to 1.0011 at 31. So the one state's 0.3% is two copies of one executable reading 0.1% to 0.2%
  apart, plus about 0.1% against the second arm, not a split by round type: the old design's two groups were 7.4
  points apart on `radbin_main.c` (0.897 and 0.971).
- **Gate 2, #5212's cells within 0.5 points of the recount's after-itself column.** 16 of 21 cells on #5212's own
  binaries and 14 of 21 rebuilt. The five cells off on its own binaries were run twice more and once with the old
  `wf_bench` in between: the new tool's three readings agree within 0.4 points, and the old tool's own after-itself
  samples fall within 0.4 points of them, all 0.6 to 1.5 points from the recount. Rebuilt, the old tool's
  after-itself samples agree with the new tool's within 0.42 points in all 21 cells. The two tools read the same
  state alike on the same day; the recount's column is three samples per arm from 2026-12-16, and a cell moved by
  up to 1.6 points between #5212's binaries and the rebuilt ones (Lua at `p0`: 0.8794 and 0.8956).
- **The old per-round median** on the rebuilt binaries again reads up to 2.7 points off the after-itself ratio
  (`radbin_main.c` at `p0`: 0.9200 against 0.9472, and the old tool's own samples' 0.9460), and 0.7 to 0.9 points
  the other way on Lua.

## Files

- `scripts/`: `run_all.sh` (builds, then `gates.sh`: `aa/` and `cells/`), `extra.sh` (`old/`, `aa_swap/`,
  `aa_same/`), `aa2.sh`, `orig.sh`, `aa31.sh`, `aa31b.sh`, `recheck.sh`; `analyze.py` (recount by predecessor) and
  `tables.py` (this README's tables, run from this directory with #5212's record as its argument).
- `cells/` (rebuilt), `orig/` (#5212's own binaries), `old/` (old `wf_bench`, rebuilt), `aa*/`, `recheck/`: each
  cell's summary (`.txt`, ending in the run's exit status, all 0) and every sample in run order (`.txt.raw`).
  `cells/p0_radbin` waited for the lock behind another session's run; its timing is inside its own hold.
- `recount/`: `analyze.py` over #5212's receipts (`orig_recount.txt`), the old tool's rebuilt cells
  (`old_recount.txt`), the new tool's rebuilt cells (`new_recount.txt`) and its cells on #5212's own binaries
  (`orig_new_recount.txt`).
- `provenance.txt`: commits and trees, the new `wf_bench.c`'s SHA-256, host, THP settings.
