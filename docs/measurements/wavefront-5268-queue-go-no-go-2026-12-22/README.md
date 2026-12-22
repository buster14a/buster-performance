# One queue feeding eight forked workers on the 9700X: no-go (buster#5268)

The go/no-go run for steps 1 to 3 of [buster#5268](https://github.com/buster14a/buster/issues/5268), fixed in
[a comment](https://github.com/buster14a/buster/issues/5268#issuecomment-7935809747) before the first run: musl's 1,336
units in at most **6.5 ms** with one queue, against eight processes with fixed shares. buster `main` at `c03ccb0`, a
measurement-only `--jobs-probe` in `wf_cc.c` ([`scripts/probe.diff`](scripts/probe.diff)); nothing was merged.

## Result

**No-go.** The queue takes 8.57 ms, no better than fixed shares (8.48). All objects are identical in every arm.

Wall ms without counters, median of 123 (three holds of 41 interleaved rounds, fresh copies of the binaries a hold):

| arm | musl | to one process | Lua | to one process |
| --- | ---: | ---: | ---: | ---: |
| 1. `main`, one process | 27.02 | | 8.79 | |
| 2. eight processes, fixed shares, small pages | 8.48 | 3.19 | **4.69** | 1.87 |
| 3. one process forks eight, runs of 32 falling to 4 | **8.57** | 3.15 | 5.01 | 1.75 |
| 4. the same, two units compiled before the fork | **8.81** | 3.07 | 6.10 | 1.44 |
| not in the criterion: runs of 64 falling to 8 | 8.18 | 3.30 | 5.81 | 1.51 |
| not in the criterion: runs of 128 falling to 8 | 8.17 | 3.31 | 5.86 | 1.50 |

The holds agree: arm 3 read 8.56, 8.56 and 8.60 on musl, arm 4 8.89, 8.77 and 8.82. The same executable without the
flag reads 1.008 of `main` on musl and 0.993 on Lua. The 1% gate on the other five corpora was not run: it only
mattered for a go.

## Where the time goes (musl)

M cycles and M instructions a build, medians of the counted rounds; the split of the time is arithmetic on them.

| | one process | fixed shares | arm 3 | arm 4 | runs of 64 |
| --- | ---: | ---: | ---: | ---: | ---: |
| user + kernel cycles | 117.4 + 29.7 | 172.5 + 84.0 | 195.2 + 88.2 | 190.2 + 88.4 | 186.4 + 86.1 |
| user instructions | 316.4 | 379.6 | 427.6 | 421.6 | 416.0 |
| page faults | 703 | 20,603 | 21,112 | 20,331 | 20,930 |
| ms a core: the one process's cycles over eight, at the clock of eight | | 3.64 | 3.64 | 3.69 | 3.68 |
| repeated instructions, at one process's cycles an instruction | | 0.58 | 1.02 | 0.98 | 0.92 |
| the same instructions running slower | | 0.78 | 0.90 | 0.85 | 0.80 |
| more kernel cycles | | 1.34 | 1.45 | 1.47 | 1.41 |
| **CPU time a core** | | 6.35 | 7.02 | 6.99 | 6.82 |
| wall, counted rounds | 27.06 | 8.59 | 8.71 | 8.87 | 8.29 |
| wall less CPU time a core | | 2.24 | 1.69 | 1.88 | 1.47 |

- **The queue does balance.** Workers finish within 0.11 ms of each other (15 runs with `--jobs-report`).
- **Balance is not what the fixed shares were losing.** 1.7 ms of arm 3 is still outside the workers' CPU time: the
  fork is 0.40 ms in, the last worker starts at 0.70, the last finishes at 7.52 and the last is reaped at 7.95; `exec`
  and the parent's own exit come on top. The model that predicted 6.2 to 6.7 ms had counted that as imbalance.
- **Short runs repeat preamble and header captures:** 35% more instructions than one process, 20% with fixed shares.
- **Capturing before the fork hardly helps.** Two units shared save 1% of the instructions. In the pilot, 32 units
  brought them down to fixed shares' count, and took 9.49 ms because the captures are then serial.
- **CPU time alone is over the gate.** With start, fork, reaping and exit free, arm 3 would take 7.0 ms.
- **On Lua** a run of 4 of 33 units is already an eighth of the build: runs of 8 are worse.

## A hazard for any design that forks a used engine

The engine opens an include directory and lists it later, only after a few misses. Descriptors inherited over `fork`
share one read offset, so each worker sees part of the listing, takes headers for missing and goes on to the next
directory. With 1, 2 or 3 units compiled before the fork, 180 of 180 builds failed on an `#error`; with each worker
reopening its directories, 0 of 480 failed over eight prefixes ([`raw/race.log`](raw/race.log)). It failed loudly here,
but a header of the same name further down the path would be taken without a word.

## Checks

- Every arm's 1,336 (33) objects hash the same as `main`'s in all six holds (`check exit 0` in `raw/go6.log`).
- Every run's exit status was checked; the harness stops at the first failure.
- With counters the walls are 0.1 ms longer; the criterion uses the rounds without them.

## Void runs, kept in `raw/void/`

The first two pilots, the diagnosis run and the pilots after them ran a probe with a mistake of mine: the parent was
pinned to CPU 0 when it forked, so its children inherited the pin and waited behind it for about 3 ms (arm 3 read
10.2 ms). Two reruns meant for the fixed probe still copied the old executable; one stopped on the hazard above and is
why it was found. `pilot5` and `confirm` print the hash of the executable they run.

## Setup and limits

- Ryzen 7 9700X, one CPU a core (0 to 7), launcher on CPU 15, CPU 10 offline, objects written over on `/dev/shm`, every
  run in its own hold of the host's lock. clang 23.1.4, the guide's flags ([`host.txt`](host.txt)).
- The fixed shares write to a directory each, the queue to one. A void-era check found no difference between one and
  eight directories for the fixed shares (8.46 and 8.55 ms).
- The emulation reads 8.48 ms here against 8.00 on 2026-12-17, and one process 27.0 ms against 25.4: `main` has moved,
  and this record does not say why.
- One host, and musl's list in its given order.

`python3 scripts/sum.py raw/confirm.musl.wall.*.tsv` prints the table ([`summary.txt`](summary.txt) has all four).

Agent session: [private session](https://claude.ai/code/session_01TiDLnwqmoD1QabXYinbzyF)
