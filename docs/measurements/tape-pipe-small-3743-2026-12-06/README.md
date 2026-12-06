# The tape pipe on units too small to gain from it, on the Ryzen 7 9700X (buster#3743)

`--tape-pipe` runs the tape path's front on a thread of its own ([tape-pipe-3743-2026-12-05](../tape-pipe-3743-2026-12-05)).
As merged (#4187, main `f2820d7c`) the thread started with the compile, so a unit that ends in its first window of
16,384 tokens paid for a thread that had nothing to overlap. buster#4269 makes the generator fill the first window
itself, as one thread does, and start the front's thread right after it only where the unit goes on and the compile
may use two CPUs. This record measures main's pipe, the change and the alternatives it was chosen over, against one
thread on the same CPUs. [The summary](https://github.com/buster14a/buster/blob/main/docs/tape-path.md#units-too-small-to-gain-from-it-3743)
is in the compiler's repository.

## Binaries

All built for `znver5` without debug information (`BUSTER_HOST_ARCH=znver5 BUSTER_DEBUG_INFO=0 ./build.sh --config
Release`) in a cloud container, linked there and baked on the 9700X under the lock (`scripts/ship.sh`,
`scripts/bake.sh`):

| Name | Source |
| --- | --- |
| `main` | main `f2820d7c`, the pipe's thread from the compile's start |
| `lazy1` | `fe81027f`, the PR's first commit: the thread after the first window, the pipe's tables still made at its open |
| `lazy2` | `patches/lazy2.diff` on `f2820d7c`: the tables, the generator's late names and the CPU query also left to the thread's start |
| `kenv` | `5c4a60dd`, the PR's second commit (`patches/kenv-base.diff`, against `f2820d7c`), with `patches/alone-env.patch`: `BUSTER_TAPE_PIPE_ALONE` sets the windows the generator fills before it starts the thread (1, its default, is the commit) |
| `thr` | `patches/threshold.patch` on `f2820d7c`: no pipe where the main file is under `BUSTER_TAPE_PIPE_MIN_BYTES`, main's pipe above |

## Method

Each list is one compile a line, run one after another by `runlist` ([compiler-comparison-2026-11-30](../compiler-comparison-2026-11-30)'s `scripts/runlist.c`), each
compile a process of its own, into an empty tmpfs directory; whole builds by `runjobs` (`scripts/runjobs.c`), which
keeps J compiles running. `perf stat` counts around `taskset`'s child. Each step is one lock hold (`exclusive.sh`): a
warm-up round 0, then the rounds, every configuration once a round, their order turned a place each round. A
configuration is a binary, one thread (`-c`) or piped (`-c --tape-pipe`), and the CPUs `taskset` allows: CPU 3 alone,
3 and 11 (one core's two threads), 3 and 4 (two cores), or every CPU the host has online (0 to 9 and 11 to 15; CPU 10
was offline), the kernel's choice. `scripts/summarize.sh` gives each configuration's median over the rounds after the
warm-up; `summary.tsv` in each result directory has every column.

Corpora (`scripts/common.sh`, `scripts/setup.sh`): 500 compiles of an empty file; Lua 5.4.8's 33 units; musl 1.2.5's
1,355 (`lists/musl.units`, as `tape-switch-g1-3820-2026-12-05` read them); `sqlite3.c` ten times; the RAD Debugger's
five units (`scripts/run-rad.sh`, the snapshot `3743-claude-rad` measured, `raddebugger-tape-5b0d5f6`, with its own
options). Before the timed rounds `scripts/census.sh` compiled every list by every binary both ways and compared each
object, each reason for leaving the path (`BUSTER_TEST_TAPE_BAILS`) and each status with main's one-thread compile:
every one was the same (`results/*/census/compare.txt`, `results/rad/census-rad/compare.txt`).

`scripts/tokens.sh` counted each unit's tokens (`results/tokens.*`): 21 of Lua's units are one window, 11 two, one
five; all of musl's but two are one window.

## Results

### First: main's pipe against one thread on CPU 3 (`results/base`, `scripts/run-base.sh`)

As the task asked first: main's one-thread compile on CPU 3 against main piped on one core's two threads (3 and 11)
and on two cores (3 and 4). Medians of 11 rounds (5 for musl), milliseconds for the list:

| | One thread, CPU 3 | Piped, 3 and 11 | Piped, 3 and 4 |
| --- | ---: | ---: | ---: |
| 500 empty units | 90.73 | 126.16 | 101.89 |
| Lua's 33 | 38.74 | 43.42 | 39.25 |
| musl's 1,355 | 1,038.6 | 1,252.0 | 1,099.0 |
| `sqlite3.c` ten times | 133.01 | 114.42 | 96.23 |

### One thread on the same CPUs (`results/k`, `scripts/run-k.sh`; `results/rad`, `scripts/run-rad.sh`)

The comparison above charges the pipe for the second CPU as well as for its thread: one thread allowed CPUs 3 and 11
took 103.3 ms for the 500 empty units where held to CPU 3 it took 90.0, its kernel cycles 425 M for 286 M. So the
rest compares one thread and the pipe on the same CPUs; "any" is every online CPU. Medians of 11 rounds (empty, Lua),
7 (`sqlite3.c`), 9 (RAD) and 5 (musl); main is main's pipe, K=1 the change:

| | CPUs | One thread | Piped, main | Piped, K=1 | K=2 | K=4 | K=8 | Size, 32 KB | Size, 256 KB |
| --- | --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| 500 empty units | 3 | 89.98 | | | | | | | |
| | 3, 11 | 103.29 | 126.90 | 103.17 | 104.57 | 104.12 | 104.25 | | |
| | 3, 4 | 85.20 | 100.40 | 86.43 | 85.96 | 86.69 | 87.04 | 86.63 | 86.92 |
| | any | 86.54 | 100.90 | 88.53 | 87.49 | | | 89.50 | 89.31 |
| Lua's 33 | 3 | 38.97 | | | | | | | |
| | 3, 11 | 43.07 | 44.43 | 42.85 | 42.15 | 42.53 | 42.37 | | |
| | 3, 4 | 41.13 | 40.05 | 41.12 | 41.37 | 41.01 | 41.27 | 40.85 | 41.58 |
| | any | 46.97 | 45.93 | 44.95 | 46.09 | | | 46.98 | 48.76 |
| musl's 1,355 | 3 | 1,037.3 | | | | | | | |
| | 3, 11 | 1,123.9 | 1,256.9 | 1,121.4 | 1,135.6 | 1,131.9 | 1,157.6 | | |
| | 3, 4 | 1,086.6 | 1,121.5 | 1,074.1 | 1,100.5 | 1,087.7 | 1,096.6 | 1,075.5 | 1,080.9 |
| | any | 1,221.0 | 1,265.9 | 1,213.7 | 1,220.6 | | | 1,225.2 | 1,222.4 |
| `sqlite3.c` ten times | 3 | 133.26 | | | | | | | |
| | 3, 11 | 138.79 | 114.97 | 114.61 | 116.11 | 118.67 | 121.76 | | |
| | 3, 4 | 139.15 | 94.43 | 95.02 | 99.68 | 104.17 | 107.54 | 94.60 | 93.85 |
| | any | 141.60 | 98.07 | 100.62 | 104.48 | | | 99.79 | 100.19 |
| RAD's five | 3 | 116.03 | | | | | | | |
| | 3, 11 | 118.80 | 100.85 | 100.63 | | | | 107.36 | |
| | 3, 4 | 117.26 | 80.55 | 79.57 | | | | 92.58 | |
| | any | 118.79 | 81.95 | 82.27 | | | | 93.42 | |

The `kenv` binary's one-thread compile read 0.007% to 0.03% more user instructions than main's (`sqlite3.c` ten
times 1,657.24 M for 1,657.13 M, musl 6,689.83 M for 6,689.35 M, the empty units 151.57 M for 151.53 M). An earlier set of rounds (`results/cmp`,
`scripts/run-cmp.sh`) read `lazy1`, `lazy2` and the size threshold on CPUs 3 and 11 beside main; there main's pipe
took `sqlite3.c` ten times in 92.8 ms on two cores where `lazy1` took 95.1 and `lazy2` 95.4.

### Where the empty unit's cycles go (`results/probe-empty.log`, `scripts/probe-empty.sh`)

`perf stat -r 200` of one empty unit's compile by `kenv` on CPUs 3 and 4:

| | User instructions | User cycles | Page faults |
| --- | ---: | ---: | ---: |
| `-c` | 293,753 | 184,442 | 83 |
| `-c --tape` | 295,911 | 191,844 | 83 |
| `-c --tape-pipe` | 296,418 | 194,052 | 84 |

The driver's parsing of one more option, which `--tape` costs as well, is most of what a piped unit of one window
costs over plain `-c`; the pipe itself, some 500 instructions and a page.

### Whole builds (`results/par`, `scripts/run-par.sh`; `results/par2`, `scripts/run-par2.sh`)

`runjobs` keeping 15 compiles running (every online CPU) or 8, any CPU; medians of 20 rounds (musl) or 15; wall
milliseconds for the build, then CPU time summed over its processes:

| | Jobs | main, one thread | main, piped | `kenv`, one thread | `kenv`, piped |
| --- | ---: | ---: | ---: | ---: | ---: |
| musl's 1,355 | 15 | 197.6 / 2,004 | 200.5 / 2,156 | 198.5 / 2,012 | 198.0 / 2,016 |
| | 8 | 212.3 / 1,637 | 225.8 / 1,739 | 213.5 / 1,640 | 213.9 / 1,644 |
| `sqlite3.c` 30 times | 15 | 55.5 / 726 | 56.5 / 728 | 56.7 / 719 | 55.7 / 723 |
| | 8 | 73.3 / 533 | 59.5 / 640 | 72.4 / 532 | 59.7 / 638 |
| RAD's five 6 times | 15 | 129.3 / 1,217 | 114.5 / 1,326 | 127.8 / 1,225 | 114.4 / 1,325 |
| | 8 | 155.3 / 939 | 127.9 / 1,182 | 155.9 / 941 | 127.2 / 1,174 |

The 30 compiles of `sqlite3.c` and the six of each RAD unit write the same object name in one directory at once;
the object writer writes a whole object and cuts the file to its length, so each compile's write is whole, and every
compile's status was 0. `results/cmp/musl.j*` has musl's build by `lazy1` and `lazy2` too.

## Files

Each result directory holds, per configuration and round, runlist's or runjobs's wall time (`TAG.wall.N`) and
`perf stat`'s counts (`TAG.perf.N`). Each compile's status and wall time (`TAG.status.N`) are packed in the
directory's `statuses.tar.zst` (`scripts/units.sh`, which reads them per unit, wants them unpacked; it wrote
`results/cmp/*/units.*.tsv`). Each run's standard error, mostly musl's same 300 KB of warnings, is kept once a
directory; `stderr.md5` has every file's bytes, lines, md5 and the md5 of its lines sorted. `results/run-*.log` are
the runs' own logs, and each `hold.log` the lock's waits and the host's load before and after.

## Checks

- `logs/test-tape.log`: `./build/compiler test-tape` on the PR's merge with main (`e0c6baf8`): "29603 compiles
  started 23505 threads, and took 16052 windows in place, 55736 behind kept tokens, 911 as copies, 9 of them grown
  past their buffers".
- `logs/tsan-test-tape.log`: the same in a ThreadSanitizer build (`BUSTER_SANITIZER=thread BUSTER_DEBUG_INFO=0
  ./build.sh --config Release`): no report.
- `logs/tsan-big.log` (`scripts/tsan-big.sh`): a generated unit of 221,350 tokens compiled piped by that build eight
  times: no report, every object the one-thread one.
- `logs/tsan-planted-first-after-create.log`: the pipe's first window set after its thread is created, planted: 34
  reports, and test-tape fails.
- Faults planted with `scripts/fault.sh`, each failing test-tape: a unit of one window starting the thread, the first
  window the thread publishes a token short, a thread that can never be had. A ring told it may fill one window fewer
  (only slower) passed.

## Host

The 9700X's `/home` (btrfs) had its metadata nearly full on 2026-12-06: renaming a file over an existing one failed
with ENOSPC, so the scripts write in place and keep binaries, lists of objects and raw logs on `/dev/shm`. Every
step waited for the lock behind CI jobs and other sessions (each `hold.log` names who held it).
