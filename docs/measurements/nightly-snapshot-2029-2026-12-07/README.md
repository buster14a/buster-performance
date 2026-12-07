# Why the 7 December nightly snapshot failed, and what it cost (buster#2029)

The full campaign of the 7 December cycle ([run 47726333830](https://github.com/buster14a/buster/actions/runs/47726333830),
main `8abd0cf944f04d154dda1ec1ad7e4330fe7153db`) ran out of its 1,500 s budget. `backend` failed at c077,
`compiler` (c061) and `frontend` (c049) hit their 300 s limits, `programs` got about 92 s and `vectors` none.
This record has three parts: the time each case spends outside its command (the campaign tool's input checks),
c077's instruction count across the merges since the last passing count, and why the compiler and frontend blocks ran
slow.

## 1. The input checks: 5.6 s a case, now 1.5 s

Every case hashes the campaign's prepared inputs before and after its command, inside the block's budget. A full
campaign's 27 inputs are gcc, ld, perf, tcc, clang-23, ten compiler executables (base and head, each with four
placements), the frozen corpus's `sqlite3.c` and predefines, and small manifests. In the downloaded block records
(`results/cases-dec5-dec7.txt`'s sources), the time outside each case's command had a median of 6.07 to 6.12 s on
5 December and 5.70 to 5.73 s on 7 December: about 450 s of a 78-case campaign.

`scripts/hashbench.sh` runs the main campaign tool (`old`) and buster's `e31cb68b` (`new`, the inputs hashed by
parallel workers, one per CPU the process may run on, at most 16) on 27 inputs shaped like a full campaign's
(1,187,223,230 bytes: the same five tools, ten copies of a 89 MB Release compiler, twelve small files), five cases a
round, rounds `old new old new`, every case running `true`, in one hold of the 9700X lock.

| Tool | Cases | Outside its command (ms) | Mean |
| --- | ---: | --- | ---: |
| old | 10 | 5,562 to 5,654 | 5,593 |
| new | 10 | 1,469 to 1,556 | 1,530 |

About 4.06 s saved per case, about 317 s of a 78-case campaign. Raw: `results/hashbench.txt`.

## 2. c077's count (in progress)

c077 holds the median user instructions of three `-c` compiles of the frozen `sqlite3.c` to
`tools/ci/compile-instructions.txt` (174,222,426, band 0.5%). On 7 December it read 176,404,946 (+1.253%).

The compilers were built in a cloud session (4 vCPUs) with `tools/ci/zen5-bundle.sh`'s settings
(`BUSTER_HOST_ARCH=znver5 BUSTER_DEBUG_INFO=0 BUSTER_LINKER=lld BUSTER_BAKE=0 BUSTER_PGO=0 BUSTER_RELEASE_PARTS=0`,
CI's pinned LLVM 23.1.4; `scripts/buildall.sh`), copied to benchpress (`scripts/shipbins.sh`, SHA-256 checked) and
counted there by c077's own command, all in one hold (`scripts/count.sh`). The first round (`results/counts-round1.txt`,
an earlier `count.sh` whose `tail -6` dropped `3694fe9b`'s count line) shows that these builds reproduce the nightly:
`8abd0cf9` read 176,342,100 (+1.217%), 0.04% from the nightly's 176,404,946.

## 3. Why compiler and frontend ran slow

`results/cases-dec5-dec7.txt` compares each case's command time on 5 December
([run 47542141834](https://github.com/buster14a/buster/actions/runs/47542141834), attempt 3) and 7 December
(`scripts/compare-cases.sh`). The benchmarks that work over large memory slowed 1.2 to 3 times (c061 2.95 before its
timeout, c036 2.67, c035 2.47, c033 1.90, c055 1.90, c040 1.64), while the commands that compile sources held: c057
(sqlite3.c's stage times) 1.02, c058 (one worker and eight) 0.94, c053 1.01.

`results/c061-clock.txt` (`scripts/c061-clock.sh`) divides each c061 row's user cycles by its wall time. On 5 December
the `headers`, `large` and `sqlite3.c` rows read 3.5 to 4.3 cycles a ns; on 7 December 0.77 to 1.66, at about the same
cycles (sqlite3.c 298 M then 336 M). The `small` row, whose memory is tiny, read 1.23 to 1.25 on both days, so the
measured CPU's clock was not capped: the lost time is outside the process's user cycles, in proportion to its memory.

The host as found on 7 December at about 18:35 UTC: transparent huge pages `always`, defrag `madvise`; 62 GB, 46 GB of
it page cache; swap full (8 of 8 GB); five free 2 MB blocks and no 4 MB ones in `/proc/buddyinfo`; `compact_stall`
26.2 M since boot, 25.8 M of them `compact_fail`. buster's compiles take huge pages unadvised on such a host (#1213), but
"a test or a benchmark keeps the advice" (`src/buster/compiler/lane.c`), and an advised fault does direct reclaim and
compaction before it falls back to base pages. The lock was held by no session during the compiler block (each job's
log has its hook's lines); the governor of CPU 2 is `performance` from boot (`bq-h1-cpu2-quiet`).

`scripts/memcheck.sh` reruns c061's sqlite3.c row with `perf stat`'s user and kernel cycles and the kernel's counters
around each run (no change to the host). Its first round (`results/memcheck-round1-no-time.txt`) printed nothing: the
script ran `/usr/bin/time`, which benchpress doesn't have. The second round is pending.

## Sources

- Block artifacts of runs 47542141834 (attempt 3) and 47726333830 (attempt 1): `backend`, `compiler`, `frontend` and
  `programs`; their SHA-256 in `results/artifact-zips.sha256`. c061's two logs are in `results/c061-logs/`.
- Job logs of run 47726333830 for the hooks' lock lines.
