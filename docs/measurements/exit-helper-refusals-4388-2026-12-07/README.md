# The exit helper's refused collapses: reproduction, mechanism and the hold (2026-12-07)

Evidence for [buster#4388](https://github.com/buster14a/buster/issues/4388): the exit helper's huge-page look
([buster#2873](https://github.com/buster14a/buster/issues/2873),
[`executable-pages-2873-2026-11-16`](../executable-pages-2873-2026-11-16/README.md)) perturbed the short pinned
compiles of [buster#2042](https://github.com/buster14a/buster/issues/2042)'s integration canary pilot on the 9700X. The
change is buster's pull request for #4388 (branch `claude/upbeat-meitner-y6o7hm`): a refusal of `MADV_COLLAPSE` for
want of memory (`ENOMEM`) is noted in `/dev/shm/buster-huge-pages-refused.UID`, and a look within 60 seconds of that
file's last change asks for nothing.

- **Host:** the 9700X (`benchpress`), Linux 6.18.50-2-lts, transparent huge pages `[always]`, defrag `[madvise]`,
  `shmem_enabled` `[never]`, `CONFIG_READ_ONLY_THP_FOR_FS=y`, 62 GB with about 8 to 12 GB free and memory in pieces
  (each run's `state.txt` has `/proc/buddyinfo`). Every run is one hold of the lock
  (`~/buster-fast-bench/exclusive.sh`), the compiles on CPU 2.
- **Source:** buster `416ec6ff183833f5f9071e668ed7f974cbc7e3b7`, the pilot's base. `base` is it; `fix` is it with
  `scripts/fix.patch` (the pull request's `lane.c` change, byte for byte the same hunks, and its first `lane_test.c`).
  Each side's eight checker placements (0, 16, 32, 48, 2048, 2064, 2080 and 2096 bytes) were built on the host in one
  hold each by `scripts/buildside.sh` (`BUSTER_HOST_ARCH=znver5 BUSTER_DEBUG_INFO=0 ./build.sh shifts
  --checker-placements --config Release`); SHA-256 in `raw/placements-*.tsv`, and `raw/symbols-*.txt` shows the new
  look only in `fix`. The reproduction (`repro1`, `repro2`) ran the pilot's own base placements.
- **Workloads, as the pilot:** `time-runs` captures of eight placements × three roles (`main`, `head`, `main-again`),
  one copy each written into a new directory in `/dev/shm` (so every capture's 24 copies are new to the page cache),
  `taskset -c 2`, one warm-up: Lua 5.4.8's `lstring.c` with `--tier1 --lanes 1 -c` (15 rounds, 360 runs) and the frozen
  corpus's `sqlite3.c` with `--lanes 1 -c` (9 rounds, 216 runs). The walls are `time-runs`' per run, which end when the
  caller is reaped, not its helper. `scripts/walls.c` summarizes them. Inputs: Lua 5.4.8's release tree, the pilot's
  (`lstring.c` SHA-256 `b6162f3a65735a90…`), and the 9700X's frozen corpus `preprocessor-391e729af658` (`sqlite3.c`
  `0a409f1633283fa3…`, its headers and pinned predefines), with the pilot's flags (`scripts/measure.sh`).

## In short

Eight rounds, each one hold of the lock, the four conditions in an order rotated by round; every capture the pilot's
(24 new copies in `/dev/shm`, CPU 2). Pooled over the rounds (`raw/ab-tally.txt`; Lua 2,880 runs a condition, SQLite
1,728):

| capture | median | p90 / median | p99 | max / median | runs > 2 × median | compaction stalls | collapses failed / made |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| Lua, base | 4.901 ms | 1.437 | 26.55 ms | 11.16 | 202 | 2,581 | 1,201 / 1,875 |
| Lua, **fix** | **4.555 ms** | **1.090** | **5.46 ms** | **1.48** | **0** | 41 | 12 / 1,802 |
| Lua, base, `BUSTER_EXIT_HELPER=0` | 4.859 ms | 1.035 | 5.82 ms | 1.38 | 0 | 0 | 0 / 1 |
| Lua, fix, `BUSTER_EXIT_HELPER=0` | 4.830 ms | 1.039 | 5.32 ms | 1.38 | 0 | 0 | 0 / 7 |
| SQLite, base | 14.280 ms | 1.038 | 32.53 ms | 4.22 | 20 | 398 | 180 / 1,796 |
| SQLite, **fix** | **14.061 ms** | **1.027** | **16.47 ms** | **1.45** | **0** | 21 | 5 / 1,711 |
| SQLite, base, `BUSTER_EXIT_HELPER=0` | 14.131 ms | 1.009 | 15.30 ms | 1.24 | 0 | 0 | 0 / 0 |
| SQLite, fix, `BUSTER_EXIT_HELPER=0` | 14.101 ms | 1.007 | 14.39 ms | 1.19 | 0 | 0 | 0 / 3 |

- **The noise is gone:** no fix capture had a run over twice its median, in any round (base: 11 to 43 a Lua capture,
  and 9 and 11 in two of eight SQLite captures). Its compaction stalls fell from 2,581 to 41 (Lua) and from 398 to 21
  (SQLite): about one refusal a capture, the one that starts its hold.
- **The huge pages stay:** the fix made 1,802 huge pages to base's 1,875 (Lua) and 1,711 to 1,796 (SQLite), all before
  each capture's first refusal, so its medians are lower than with the helper off: Lua 4.555 against 4.859 ms
  (−6.3%), SQLite 14.061 against 14.131 ms (−0.5%), and against base's 4.901 and 14.280 ms −7.1% and −1.5%.
- **What it still pays** is the look that makes those pages, on the caller's CPU: the fix's p90 and p99 stay a little
  above the helper-off rows' (SQLite p99 16.47 against 15.30 ms), as #2873's design accepts for a new executable.
- **With the helper off,** base and fix read the same (Lua 4.859 and 4.830 ms, SQLite 14.131 and 14.101 ms): the change
  touches nothing else.

## The reproduction (`raw/repro1`, one hold, `scripts/repro.sh`)

The pilot's base placements, default against `BUSTER_EXIT_HELPER=0`, then default again:

| capture | runs | median | p90 / median | max / median | runs > 2 × median |
| --- | ---: | ---: | ---: | ---: | ---: |
| Lua, default | 360 | 5.071 ms | 1.753 | 6.37 | 32 |
| Lua, `BUSTER_EXIT_HELPER=0` | 360 | 4.915 ms | 1.025 | 1.05 | 0 |
| Lua, default again | 360 | 4.729 ms | 1.712 | 7.73 | 30 |
| SQLite, default | 216 | 14.042 ms | 1.014 | 1.36 | 0 |
| SQLite, `BUSTER_EXIT_HELPER=0` | 216 | 14.168 ms | 1.018 | 1.35 | 0 |
| SQLite, default again | 216 | 14.036 ms | 1.010 | 1.22 | 0 |

SQLite was calm in this hold; the pilot's SQLite noise (max/median 7.8) came back in two of the A/B's eight base
captures below (max/median 4.2 and 3.7, 9 and 11 runs over twice the median).
Lua's slow runs come in rounds: in round 10 of the default capture, 21 of 24 runs took 13 to 32 ms of wall for about
5 ms of CPU, the caller waiting for CPU 2 behind helpers. The default captures raised `compact_stall` by 426 and 231
and `thp_collapse_alloc_failed` by 157 and 112 (`*.vm`); `BUSTER_EXIT_HELPER=0` by 0. The captures are
`CAPTURE.txt.xz`.

`scripts/reap.c`, a child subreaper, timed the helper itself (`helper-wait-*.txt`): it runs on CPU 2, the caller's
(`Cpus_allowed_list` 2, last CPU 2), and on a fresh copy whose collapses succeed its first run's helper took 3.6 ms of
system time (14 huge pages made), each later run's about 0.14 ms (its teardown alone).

## The mechanism (`raw/repro2`, one hold, `scripts/repro2.sh`)

A default Lua capture traced whole (`strace -f -T -e trace=madvise`, `traced-lua.strace.xz`; strace's times are
inflated, its results exact), tallied by `scripts/collapses.awk`:

| `MADV_COLLAPSE` result | calls | median | longest | total |
| --- | ---: | ---: | ---: | ---: |
| `ENOMEM` | 159 | 0.38 ms | 347 ms | 1,803 ms |
| 0 (made) | 131 | | 189 ms | 260 ms |
| `EAGAIN` | 1 | | | 0.01 ms |

Over the capture's 384 runs, `compact_stall` rose by 340 and `thp_collapse_alloc_failed` by 160 (`traced-lua.vm`):
the kernel compacted for nearly every refused call and made nothing. `MADV_COLLAPSE` allocates as a fault in a region
that asked for huge pages does (`GFP_TRANSHUGE`: direct reclaim and compaction, whatever `defrag` says), and a
refused allocation ends the call with `ENOMEM`. The copy stays in 4 KB pages, so its probe finds no huge page at its
next run and its helper asks again: every run of each such copy paid a fruitless compaction on CPU 2, beside the next
run. The three single traces (`single-*.strace`) show a look that succeeds on a fresh copy: the placed code first,
then each range by `PAGEMAP_SCAN`, six calls, 4 ms in all.

## The A/B (`raw/ab`, `scripts/rounds.sh`, `scripts/measure.sh`)

`scripts/rounds.sh 1 8` ran `scripts/measure.sh ROUND` once a hold, 20 seconds apart, from 09:49 to 10:18 UTC; other
sessions' holds came between them (`raw/ab/rounds.log`, each round's `lock-owner.txt`). Each round's `order.txt` has
its conditions' order (base, fix, base-helper0, fix-helper0 rotated by the round's number), `state.txt` the host's
memory, buddy lists and busiest processes at its start and end, and each capture's `.vm` the `/proc/vmstat` counters
before and after it and the refusals file's last change. The captures are `CAPTURE.txt.xz`; `scripts/tally.sh raw/ab`
(with `walls`, built from `scripts/walls.c`, beside it) makes `raw/ab-tally.txt`.

Before each `fix` capture the script removes `/dev/shm/buster-huge-pages-refused.1000`, so every one starts outside a
hold and pays its first refusal itself: the worst case. Back-to-back captures, as the pilot's, would find a hold
already in place. Base never touches the file, and `BUSTER_EXIT_HELPER=0` starts no helper.

Each round's median, p90 / median, max / median and runs over twice the median:

```
per round: median/p90 over median/max over median/runs over twice the median
base-lua              5.248/ 1.57/  9.9/ 30  5.230/ 1.65/  7.5/ 30  4.863/ 1.27/  7.5/ 19  4.685/ 1.12/ 11.7/ 11  4.718/ 1.69/  6.6/ 24  4.693/ 1.15/  7.2/ 20  5.366/ 1.21/  4.6/ 17  5.206/ 2.25/  6.3/ 43
fix-lua               4.553/ 1.06/  1.2/  0  4.593/ 1.08/  1.2/  0  4.454/ 1.08/  1.1/  0  4.484/ 1.08/  1.1/  0  4.887/ 1.07/  1.2/  0  4.533/ 1.07/  1.3/  0  4.567/ 1.14/  1.5/  0  4.525/ 1.10/  1.2/  0
base-helper0-lua      4.838/ 1.02/  1.1/  0  4.887/ 1.15/  1.4/  0  4.845/ 1.03/  1.1/  0  4.826/ 1.03/  1.1/  0  4.822/ 1.03/  1.1/  0  4.787/ 1.03/  1.1/  0  4.971/ 1.02/  1.0/  0  4.951/ 1.02/  1.1/  0
fix-helper0-lua       4.822/ 1.03/  1.1/  0  4.772/ 1.03/  1.1/  0  4.769/ 1.02/  1.1/  0  4.832/ 1.04/  1.4/  0  4.821/ 1.03/  1.1/  0  4.779/ 1.03/  1.1/  0  5.006/ 1.02/  1.1/  0  4.937/ 1.02/  1.0/  0
base-sqlite          14.370/ 1.04/  1.2/  0 14.415/ 1.04/  4.2/  9 14.020/ 1.00/  1.3/  0 14.002/ 1.00/  1.3/  0 14.035/ 1.01/  1.3/  0 14.019/ 1.02/  1.3/  0 14.425/ 1.05/  1.3/  0 14.414/ 1.05/  3.7/ 11
fix-sqlite           14.052/ 1.02/  1.1/  0 14.084/ 1.01/  1.1/  0 14.004/ 1.01/  1.5/  0 14.017/ 1.01/  1.4/  0 14.269/ 1.12/  1.2/  0 14.010/ 1.01/  1.3/  0 14.031/ 1.01/  1.1/  0 14.399/ 1.01/  1.1/  0
base-helper0-sqlite  14.130/ 1.01/  1.1/  0 14.172/ 1.05/  1.2/  0 14.111/ 1.01/  1.0/  0 14.093/ 1.01/  1.0/  0 14.095/ 1.01/  1.0/  0 14.100/ 1.01/  1.0/  0 14.168/ 1.01/  1.0/  0 14.183/ 1.01/  1.1/  0
fix-helper0-sqlite   14.082/ 1.01/  1.0/  0 14.105/ 1.01/  1.1/  0 14.101/ 1.01/  1.0/  0 14.113/ 1.01/  1.1/  0 14.073/ 1.00/  1.0/  0 14.052/ 1.01/  1.0/  0 14.145/ 1.00/  1.2/  0 14.136/ 1.01/  1.0/  0
```
