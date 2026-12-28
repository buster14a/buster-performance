# buster-ld: mapping its code before the lanes need it (buster#6610)

December 28, 2026, on the Ryzen 7 9700X, each hold under the host's lock. A trial, not the 1% gate: one hold of 45 to 90 s for each link.

**The question:** the lanes of a link sleep on each other's first faults of the same pages of `buster-ld`'s code. Does mapping the code once, with
`MADV_POPULATE_READ`, remove these waits, and does that save time?

**The arms,** each at four places of its code, in a random order in every round:

| Arm | What it is |
| --- | --- |
| `main` | `703deb72c` |
| `head` | `main` with #6413, #6446 and #6545 (local commit `0ce2c1e0e`) |
| `main-pop`, `head-pop` | Either one, where lane 0 maps the code before it starts the lanes ([pop.diff](pop.diff)) |
| `main-map`, `head-map` | Either one, where lane 1 maps it while lane 0 opens the inputs ([map.diff](map.diff)) |

## Result

**It pays for links on eight lanes and costs on three and four.** Time over `main` with its 95% interval, and context switches in a link:

| Link | Lanes | `main` | `head` | `main-map` | `head-map` |
| --- | ---: | ---: | ---: | ---: | ---: |
| 128 C++ objects `-O2` | 8 | 10.69 ms, 92 | 1.001 ± 0.010, 98 | 0.987 ± 0.011, 74 | 0.991 ± 0.010, 74 |
| `buster`'s 45 objects `-g` | 8 | 26.32 ms, 75 | 1.005 ± 0.009, 81 | 1.006 ± 0.008, 69 | 0.996 ± 0.008, 69 |
| RAD Debugger `-O0 -g` | 4 | 2.32 ms, 57 | 0.999 ± 0.003, 58 | 1.004 ± 0.003, 57 | 1.003 ± 0.003, 56 |
| SQLite `-O2 -g` | 3 | 1.57 ms, 52 | 1.000 ± 0.002, 52 | 1.010 ± 0.002, 52 | 1.008 ± 0.002, 52 |

- **The waits go away on eight lanes,** and `main` and `head` then have equally many, at all four places. Without the mapping `head` has 6 more than `main`.
- **On three and four lanes there are none to remove,** and the mapping costs about 10 to 16 µs. So it has to be left to links on eight lanes, which this trial
  doesn't have as an arm.
- **The time saved on eight lanes isn't proven:** about 1% on the C++ objects, and nothing clear on `buster`'s own.

With `pop`, one hold each: 128 C++ objects had 73 waits instead of 92 (`main`) and 98 (`head`), 512 C objects `-g` 65 instead of 80 and 88. The times were 0.994 to
1.002 of `main`'s, with ±0.8% to ±1.1%.

**The first trial was wrong:** its range went from the executable's start to the end of its code and has a gap, so the call stopped there and mapped no code. It is
the reason why each arm's waits are listed: they hadn't changed.

## Files

- [sums.txt](sums.txt): every arm of every trial, and each place alone.
- `arms.c`, `arms.sh` and `run.sh` time them, `arms.py` and `places.py` make the sums. `executables.sha256` has the executables' hashes.
- `samples.tar.xz`: each run's wall time, context switches and page faults. `ARCHIVED.tsv` says how to get it.
