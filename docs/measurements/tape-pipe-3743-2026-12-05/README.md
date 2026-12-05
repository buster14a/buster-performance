# The tape path's front on a thread of its own, on the Ryzen 7 9700X (buster#3743)

`--tape-pipe` runs the tape path's front on a thread of its own, a few windows of tokens ahead of the generator, and writes the object `--tape` writes. A compile of the frozen `sqlite3.c` took 11.06 ms on one core's two hardware threads and 9.02 ms on two cores, against 12.90 ms on one thread. The RAD Debugger's five unity units took 95.8 ms and 75.7 ms against 108.9 ms. [The design and what bounds it](https://github.com/buster14a/buster/blob/main/docs/tape-path.md#the-front-on-a-thread-of-its-own-3743) are in the compiler's repository.

## Results

Buster `3807becb` (base) and the change on top of it (head, commit `7d8e9a71` of the pull request's branch), both built for `znver5` without debug information. Each reading is `perf stat -r 30` of whole compiler processes under the host's lock, after three warm compiles; the readings of a unit were taken in turn, three times for SQLite and twice for RAD. One thread is CPU 3, one core is CPUs 3 and 11 (its two hardware threads), two cores are CPUs 3 and 4. Wall milliseconds, the middle or the two readings:

| Unit | Bytes | Base, one thread | Head, one thread | Head piped, one core | Head piped, two cores |
| --- | ---: | ---: | ---: | ---: | ---: |
| `sqlite3.c` | 9,507,037 | 12.958 | 12.902 | 11.060 | 9.022 |
| RAD metagen | 8,368,654 | 8.619, 8.882 | 8.848, 8.842 | 8.078, 8.071 | 6.783, 6.628 |
| RAD server | 8,906,448 | 10.062, 10.075 | 10.018, 10.016 | 9.235, 9.203 | 7.634, 7.612 |
| RAD radbin | 10,258,136 | 15.906, 15.868 | 15.829, 15.892 | 13.791, 13.846 | 10.935, 11.076 |
| RAD radlink | 11,155,298 | 19.503, 19.842 | 19.045, 19.378 | 16.545, 16.511 | 13.091, 13.009 |
| RAD GUI | 35,509,826 | 55.091, 54.909 | 55.026, 55.038 | 47.984, 48.226 | 37.296, 37.273 |

`sqlite3.c` on one core is 0.86 GB/s for one thread's 0.74, and 1.05 GB/s on two cores. Piped and held to CPU 3 alone it read 12.95 ms: such a compile opens no pipe. With CPUs 3 to 7 and their siblings allowed and the choice left to the kernel it read 9.23 to 9.59 ms.

| `sqlite3.c` | User cycles | Kernel cycles | User instructions | CPU time | Page faults |
| --- | ---: | ---: | ---: | ---: | ---: |
| Base, one thread | 65.06 M | 5.00 M | 158.887 M | 12.74 ms | 961 |
| Head, one thread | 64.81 M | 4.91 M | 159.055 M | 12.68 ms | 961 |
| Head piped, one core | 83.91 M | 8.59 M | 159.218 M | 16.97 ms | 1,008 |
| Head piped, two cores | 65.28 M | 6.90 M | 159.218 M | 13.16 ms | 1,008 |

Every object carried the `buster tape` producer and each unit's objects were the same bytes in all four columns, radlink's within a second (it embeds `__TIME__`). `logs/final1-e.log` has every reading.

## After the merge with main

The pull request's branch merged with main `4ac7e36c` (commit `b85dfba8`), where a plain `-c` is the tape path and the path reads more of what a unit can hold (#3820), built for `znver5` without debug information. `perf stat -r 20` of whole compiler processes under the host's lock, after three warm compiles; milliseconds, both readings where a unit was read twice (`logs/merge1.log`, `scripts/merge1.sh`):

| Unit | One thread | Piped, one core | Piped, two cores |
| --- | ---: | ---: | ---: |
| `sqlite3.c` | 12.906, 13.324 | 11.372, 11.377 | 9.305, 9.509 |
| RAD metagen | 9.371 | 8.470 | 6.821 |
| RAD server | 10.634 | 9.653 | 7.962 |
| RAD radbin | 16.866 | 14.467 | 11.453 |
| RAD radlink | 20.122 | 17.212 | 13.835 |
| RAD GUI | 58.120 | 51.011 | 39.428 |

The pipe's share is what it was: `sqlite3.c` 1.13 to 1.17 times one thread on one core and 1.39 to 1.40 on two; RAD's five units 115.1 ms, 100.8 (1.14) and 79.5 (1.45). The path itself reads more instructions at this main than at `3807becb` (`sqlite3.c` 165.64 M for 159.06 M on one thread), which is main's and on both sides of each ratio. Each unit's objects were the same bytes in the three columns but radlink's on two cores, compiled in a later second (it embeds `__TIME__`).

## What bounds one core

- Two compiles of `sqlite3.c` at once on core 3's two threads took 18.74 ms each for 12.77 ms alone (`logs/smt1.log`): the core gives two busy threads 1.36 times what it gives one.
- The stages are busy together for part of the compile only (`logs/trace-c-smt.log`, an instrumented build). The first window is published 1.07 ms in, and the generator waits 0.9 ms for it. The next seven windows take the front 150 to 530 us each. From the ninth on the front fills a window in 105 to 135 us and waits on a generator that takes about 200 us.
- `logs/prof3-c.log` is the piped compile's profile by thread, the front's before and after 3.37 ms. Its sampling period was too short for the kernel's limit, so each run's first samples are over-represented; read it for what each thread runs, not for shares.

## What was tried

- Ring sizes 2, 4, 8 and 16 and windows of 1,024 to 16,384 tokens (`logs/ring1-c.log`): four windows of 16,384 were as good as any. Window 1,024 read 11.7 to 12.2 ms.
- The waits (`logs/wait1-d.log`): a millisecond of `mwaitx` before the futex read 11.34 to 11.48 ms on one core, 100 us 11.34 to 11.37, 20 us 11.19 to 11.26 and the futex alone 11.18 to 11.21, with 20.4, 19.7, 17.7 and 17.1 ms of CPU time. The futex alone is what was kept.
- `logs/pipe1-a.log` is the first build's reading, with the `mwaitx` wait: 11.40 to 11.55 ms on one core and 9.0 to 9.1 on two.

## Checks

- `logs/corpus-pipe.log`: 6,747 units (the compiler's `tests/`, musl 1.2.5's sources and SQLite's two files) compiled with `--tape` and with `--tape-pipe` on a cloud host gave the same status, messages, reason for leaving and object; the tape path wrote 1,941 of them. `scripts/corpus_pipe.py` is the comparison.
- `logs/tsan-test-tape.log`: `test-tape` in a ThreadSanitizer build, with no report. `logs/tsan-planted-race-head.log` is the first of 165 reports after a window's descriptor was written after its publication.
- `scripts/fault.sh` plants a fault in `c_tape_pipe.c`, rebuilds and runs `test-tape`; nine faults each failed it.

## Repeating it

The 9700X's `/home` was full, so the binaries and the RAD bundle lived in `/dev/shm/3743-claude-fable`. `scripts/ship.sh` sends a `znver5` link built elsewhere and bakes it under the lock. The RAD inputs are [the frozen bundle](../tape-rad-9700x-2026-12-01), extracted there.

```bash
BUSTER_HOST_ARCH=znver5 BUSTER_DEBUG_INFO=0 ./build.sh --config Release
```

```bash
./final1.sh /dev/shm/3743-claude-fable/bin/main-3807becb /dev/shm/3743-claude-fable/bin/pipe-e 30
```

`final1.sh` takes the host's lock for each configuration's runs. `scripts/knobs-and-trace.patch` is the instrumented pipe behind the ring, window and trace readings (`ring1.sh`, `trace1.sh`, `prof3.sh`); it applies to the pipe as it was before its waits were reduced to the futex.
