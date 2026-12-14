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

## 2. c077's count: +1.22% over 6 December's merges, then -5.92% (#4354)

c077 holds the median user instructions of three `-c` compiles of the frozen `sqlite3.c` to
`tools/ci/compile-instructions.txt` (174,222,426, band 0.5%). On 7 December it read 176,404,946 (+1.253%).

The compilers were built in a cloud session (4 vCPUs) with `tools/ci/zen5-bundle.sh`'s settings
(`BUSTER_HOST_ARCH=znver5 BUSTER_DEBUG_INFO=0 BUSTER_LINKER=lld BUSTER_BAKE=0 BUSTER_PGO=0 BUSTER_RELEASE_PARTS=0`,
CI's pinned LLVM 23.1.4; `scripts/buildall.sh`), copied to benchpress (`scripts/shipbins.sh`, SHA-256 checked) and
counted there by c077's own command, every binary present in one hold a round (`scripts/count.sh`). `results/counts.txt`
has the four rounds, each after the lock's waiting line and the host's load. The first round's `count.sh` kept only
its last six lines a binary and lost `3694fe9b`'s count; the second and third count every binary.

| Main merge | Merges in the span | Round 1 | Round 2 | Round 3 | Move |
| --- | --- | ---: | ---: | ---: | ---: |
| `3694fe9b` | #4315 | | 174,215,706 | 174,215,716 | |
| `11c69266` | #4241 | | 174,216,306 | 174,216,279 | 0.000% |
| `d050ae36` | #4274, #4318, #4320, #4322 | | 174,216,482 | 174,216,494 | 0.000% |
| `e2084eab` | #4269 | | 174,216,502 | 174,216,527 | 0.000% |
| `9d6a8145` | #4284 | | 174,216,570 | 174,216,588 | 0.000% |
| `b0b2a669` | #4323 (IR inlining), #4286 (`__builtin_constant_p`) | | 174,257,901 | 174,257,936 | +0.024% |
| `61a04307` | #4324 | | 174,257,906 | 174,257,914 | 0.000% |
| `16319d60` | #4319 (six preprocessor, tape and linker fixes) | | 175,544,135 | 175,544,162 | +0.738% |
| `8ad62582` | #4321 (documents), #4326 (`debug_benchmark.c`), #4261 (the cleanup attribute and four builtin families on the tape path) | | 175,733,007 | 175,733,064 | +0.108% |
| `910df520` | #4309 (tape: leave for #4109's warnings) | | | 176,340,872 | +0.346% |
| `8abd0cf9` | #4335, #4341; the nightly's main | 176,342,100 | 176,340,875 | 176,340,873 | 0.000% |
| `9af35bd99` | twenty merges, #4354 (#3743's single-core redesign of the tape path) among them | | | 165,906,367 | -5.917% |

The fourth round places the fall, every build in one hold, against `8abd0cf9` read again in it:

| Main merge | Merges in the span | Round 4 | Move |
| --- | --- | ---: | ---: |
| `8abd0cf9` | | 176,340,848 | |
| `84beb216b` | #4327 (tape: the homes' census reads a window scan) | 176,003,219 | -0.191% |
| `d9bdfa03d` | #4328 | 176,003,304 | 0.000% |
| `cebc05cae` | #4263 (tape: initializer overrides resolved at the walk's end) | 176,053,041 | +0.028% |
| `86ddcaf3b` | #4348, #4355, #4357, #4358, #4360, #4362, #4364, #4367 | 176,053,129 | 0.000% |
| `8fa2e0839` | #4354 (tape: Zen 5 AVX-512 single-core redesign, #3743) | 165,906,383 | -5.763% |
| `595e66384` | #4390 | 165,906,524 | 0.000% |
| `9af35bd99` | #4391, #4394, #4396, #4395, #4397, #4399, #4402 | 165,906,381 | 0.000% |
| `29b3e077d` | #4404 (a volatile local initializer's zeros) | 165,911,517 | +0.003% |
| `4f365a0cf` | #4405 (tier 1 instruments) | 165,911,043 | 0.000% |

A fifth round, at 21:21 UTC on 7 December, counted the 8 December cycle's pin, main `d33112448` (#4412, #4415, #4424,
#4425 and #4411 after `4f365a0cf`), built the same way, against `4f365a0cf` in the same hold: 165,910,877 and 165,911,016,
0.000% from the 165,911,043 that buster#4412 states. Its raw lines end `results/counts.txt`.

Rounds agree within 0.001%, and these builds read 0.04% under the nightly's own 176,404,946 at `8abd0cf9`. #4321
changes only documents and #4326 only the debug benchmark, so `8ad62582`'s move is #4261's; #4323 changes IR inlining,
which no `-c` compile of c077's runs, but it was not built apart from #4286. The moves are correctness fixes and coverage
on the tape path; none of their pull requests' runs reaches the 9700X, so none stated a count. `scripts/` has no step
that wrote the new count: buster#4412's second commit states main `4f365a0cf`'s 165,911,043 with these moves attributed, as
c3a219632 did on 6 December.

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

`scripts/memcheck.sh` reruns c061's sqlite3.c row (`8abd0cf9`'s compiler, `--only direct`, nine passes) five times
on CPU 2 with `perf stat`'s user and kernel cycles and the kernel's compaction counters and `/proc/buddyinfo` around each
run (no change to the host). Its first round (the top of `results/memcheck.txt`) printed nothing: the script ran
`/usr/bin/time`, which benchpress doesn't have. The second round:

| Run | Free 2 MB / 4 MB blocks before | `compact_stall` during | Task clock (ms) | Kernel cycles | Row's median (ms) |
| ---: | --- | ---: | ---: | ---: | ---: |
| 1 | 1 / 0 | 1,024 | 3,016 | 4.58 G | 68.08 |
| 2 | 97 / 7 | 602 | 3,046 | 4.57 G | 68.87 |
| 3 | 205 / 17 | 2 | 2,583 | 2.10 G | 68.58 |
| 4 | 214 / 17 | 1 | 2,589 | 2.09 G | 68.58 |
| 5 | 217 / 16 | 1 | 2,582 | 2.10 G | 68.55 |

Every run did the same user work (12.1 to 12.3 G user cycles, 26.85 to 27.32 G user instructions). The two runs that
found fragmented memory stalled in compaction 1,624 times between them and spent 2.5 G more kernel cycles each, 17% more
task clock; the compaction they forced left the next runs enough free 2 MB blocks. Their stalls fell outside the row's
timed passes, so the row read about 68.5 ms in all five, against 340 ms that night: this reproduces the mechanism, not
the night's size, which depends on how memory stood at 02:00. That the night's lost time is the kernel's rather than the
code's is what `results/c061-clock.txt` shows.

## Sources

- Block artifacts of runs 47542141834 (attempt 3) and 47726333830 (attempt 1): `backend`, `compiler`, `frontend` and
  `programs`; their SHA-256 in `results/artifact-zips.sha256`. c061's two logs are in `results/c061-logs/`.
- Job logs of run 47726333830 for the hooks' lock lines.
