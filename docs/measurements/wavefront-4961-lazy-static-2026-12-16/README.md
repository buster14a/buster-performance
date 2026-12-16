# Wavefront: unity units emit a static function once something names it (buster#4961)

Measured on the 9700X (`benchpress`, Linux 6.18.50-2-lts) on 2026-12-16, every run under the shared lock.
Base: buster `b4465d4d`. Candidate: buster `6be78bd8` (branch `claude/magical-thompson-gpxh78`); the binaries named
`lz19` in `raw/` were built from that commit's sources before a comment in them changed.

Builds: CI's clang, `-O3 -march=znver5 -fno-strict-aliasing`, static `buster-wf-cc`, at three code placements
(`wf_pad.c` with 0, 1040 and 2096 bytes, `scripts/build.sh`). Inputs in the page cache, objects to `/dev/shm`,
CPU 2, its SMT sibling offline.

## Result

Cold `buster-wf-cc`, `perf stat -r 21` a placement, mean of the three placements (`raw/cycles.txt`,
`scripts/tot.sh`). Cycles in millions; total is user plus kernel.

| RAD unit | functions | `.text` bytes | user | kernel | total | user | total |
| --- | --- | --- | --- | --- | --- | --- | --- |
| `radbin_main.c` | 1,686 to 662 | 2,069,385 to 1,372,247 | 52.19 to 46.21 | 8.21 to 9.40 | 60.40 to 55.60 | -11.5% | -7.9% |
| `metagen_main.c` | 944 to 299 | 728,041 to 481,097 | 28.22 to 25.51 | 5.76 to 6.51 | 33.98 to 32.02 | -9.6% | -5.8% |
| `lnk.c` | 2,614 to 1,720 | 2,734,517 to 2,038,330 | 65.23 to 59.77 | 9.11 to 10.46 | 74.34 to 70.23 | -8.4% | -5.5% |
| `raddbg_server_main.c` | 1,039 to 462 | 846,928 to 603,686 | 32.60 to 30.15 | 6.58 to 7.51 | 39.18 to 37.66 | -7.5% | -3.9% |
| `raddbg_main.c` | 3,477 to 2,515 | 6,659,483 to 5,803,140 | 166.27 to 162.07 | 21.81 to 24.82 | 188.08 to 186.89 | -2.5% | -0.6% |

clang at `-O0` emits 542, 1,550 and 2,385 functions for `radbin_main.c`, `lnk.c` and `raddbg_main.c` (cloud
container); why the candidate emits 120 to 170 more was not looked into.

Paired wall time, `wf_bench --pair`, 11 (7 for raddbg) interleaved rounds a placement (`raw/pair_*.txt`):

| Unit | base medians (p0, p1040, p2096) | candidate medians | per-round ratio |
| --- | --- | --- | --- |
| `radbin_main.c` | 11.31, 11.26, 11.32 ms | 10.24, 10.20, 10.24 ms | 0.907, 0.905, 0.904 |
| `lnk.c` | 13.93, 13.90, 13.85 ms | 12.93, 12.87, 12.86 ms | 0.934, 0.928, 0.926 |
| `raddbg_main.c` | 35.11, 35.20, 35.02 ms | 34.90, 35.10, 34.98 ms | 0.986, 0.988, 0.994 |

The kernel side grows by 0.75 to 3.0 million cycles: the store's huge pages (RSS of `radbin_main.c` 24.9 to
31.6 MB). `raddbg_main.c` keeps 1.72 million tokens back and lowers 81% of them, so the round trip takes most of
what its 962 unlowered functions save.

| Unit | kept definitions | kept tokens | lowered definitions | lowered tokens | passes |
| --- | --- | --- | --- | --- | --- |
| `radbin_main.c` | 5,685 | 651,107 | 615 | 385,369 (59%) | 5 |
| `metagen_main.c` | 4,978 | 307,175 | 261 | 133,874 (44%) | 5 |
| `lnk.c` | 6,590 | 798,910 | 1,644 | 532,335 (67%) | 4 |
| `raddbg_server_main.c` | 5,070 | 342,725 | 424 | 171,490 (50%) | 4 |
| `raddbg_main.c` | 7,346 | 1,716,461 | 2,324 | 1,394,772 (81%) | 6 |

(Counted with a build that prints them, in the cloud container; the counts do not depend on the host.)

## Other corpora

Their objects do not change: 1,651 of 1,657 objects compared with the base's are byte-identical
(`scripts/objcmp.sh` with `MUSL_STRIDE=1`: `sqlite3.c` at three tile targets, `shell.c`, RAD's five units and
assets, Lua's 34 units and batch, c-testsuite's 220, musl's 1,336 units and batch, the fixtures). The six that
differ are the five RAD units and the new `unity.c` fixture.

| Corpus | user | kernel | total | instructions:u |
| --- | --- | --- | --- | --- |
| `sqlite3.c` | 43.72 to 43.86 | 3.56 to 3.51 | 47.28 to 47.37 (+0.2%) | 101.490 M to 101.546 M (+0.06%) |
| `shell.c` | 15.55 to 15.56 | 2.51 to 2.50 | 18.06 to 18.06 | 36.188 M to 36.215 M (+0.07%) |
| Lua `lstrlib.c` alone | 4.001 to 3.994 | 1.73 to 1.69 | 5.74 to 5.69 | 8.040 M to 8.054 M (+0.17%) |
| Lua batch, 33 units | 45.99 to 46.28 | 5.15 to 5.13 | 51.14 to 51.40 (+0.5%) | 110,387,833 to 110,620,325 (+0.21%) |
| musl batch, 1,336 units | 130.38 to 131.37 | 26.03 to 26.03 | 156.41 to 157.39 (+0.6%) | 389,597,702 to 390,572,738 (+0.25%) |

The batches' cycle difference is code placement, not work. Per placement the candidate read 46.49, 46.31 and
46.04 on Lua against the base's 45.97, 46.06 and 45.93, and 132.02, 131.80 and 130.27 on musl against 130.40,
129.95 and 130.79: its best placement matches the base. The same sources with the unity scan compiled out (`lzNS`,
Lua +0.06% instructions) read 46.25, 46.00 and 46.55 on Lua and 131.29, 131.08 and 131.94 on musl.

Where the instructions go, from exact counts of one musl batch run (deterministic to 1,500 of 390 million):

| Build | instructions:u | against base |
| --- | --- | --- |
| base | 389,596,265 | |
| engine fields only | 389,597,839 | +0.0 M |
| + attribute names, resets, the keep list | 389,677,777 | +0.08 M |
| + the first design's two tests in `wf_lower_tile` | 391,002,668 | +1.41 M |
| first design, scan before lexing | 391,847,092 | +2.25 M |
| committed design | 390,572,738 | +0.98 M (the scan is 0.42 M of it) |

The two tests the first design added to `wf_lower_tile` cost 1.3 million instructions on musl with the unity flag
never set there: between 65,000 and 131,000 declarators reach that code, and the compiler laid the function out
differently.
The committed design decides in `wf_flush_queued_fns` instead, and leaves `wf_lower_tile` one field store.

## Gates

`wf_gates`, all nine, on the candidate's tree (`scripts/gates.sh`): build, self (with the new fixture),
tile, c-testsuite 220/220, SQLite, Lua 33 units by 3 link orders by 5 scripts, musl 1,336/1,336, RAD 5/5 unity
builds with its 8 official tests byte-equal to clang's, ASan+UBSan with the label check. `single_return check`: 0.
`tests/wavefront/values/check.sh`: 0 of 8 units differ from clang, 0 of 325 tile builds differ from the default;
the base compiler fails the new fixture at the link (`undefined reference to un_never_defined`).

## Designs measured on the way

Total cycles (user plus kernel), mean of three placements, 15 runs each (21 for `lz19`); each row against the
base read in the same lock hold.

| Build | `radbin_main.c` | `lnk.c` | `raddbg_main.c` | What it is |
| --- | --- | --- | --- | --- |
| `lz0` | -7.5% | -3.7% | +1.7% | static functions through the static inline path as it was: packed store in 4 KiB pages, copied into the tile, definitions walked upward, a flush after each function. `sqlite3.c` +9.5% when applied to every unit |
| `lz2` | -7.6% | -3.6% | +0.7% | bodies 64-aligned and lowered in the store, huge pages, a named function lowered in place |
| `lz3` | -6.3% | -3.2% | +1.0% | `lz2` with non-temporal stores into the store: worse, the read back loses its L3 hits |
| `lz4` | -7.9% | -4.0% | +0.3% | `lz2` with the next named body prefetched and one flush at the end |
| `lz5` | -5.9% | -0.4% | +3.1% | `lz4` with `MADV_POPULATE_WRITE` in 64 K-token steps in place of huge pages: worse |
| `lz6` | -8.3% | -5.2% | -0.4% | `lz4` walking definitions from the last down (ten passes to about five) |
| `lz7` | -8.1% | -5.3% | -0.2% | `lz6` starting the store at its first huge page: no change |
| `lz19` | -7.9% | -5.5% | -0.6% | the committed design: decided at the queue's flush, `used` honoured, pack recorded |

Fills on `raddbg_main.c`, `lz2` against base (`ls_dmnd_fills_from_sys`): from DRAM 74 K to 110 K, from L3 264 K to
292 K, from L2 1.914 M to 2.123 M; L1I misses 1.112 M to 1.194 M; instructions 528.7 M to 509.8 M.

## Why batches of other units keep their store

With every unit's store aligned, musl's batch read 0.6% slower in user cycles (132.0 M against 131.3 M with the
packed store, the instructions within 0.05%): a preamble record copies the store's tables, and a 20-token inline
body took 128 tokens of it. Other units therefore keep the packed store and the copy into the tile. Scanning the
unit's text before lexing it, in place of at its first lowered tile, cost the same batch another 0.6% (131.3 M
against 130.5 M).

## Second commit: the header arena mapped ahead of its reads

buster `a09952ea` (`pa1` in `raw/populate.txt`) against `6be78bd8` (`lz19`). A unit that is neither unity nor
large reads its headers into 4 KiB pages, and each faults inside the kernel's copy (137 of `lstrlib.c`'s 473
faults, `scripts/pf.sh`). The arena is now mapped 64 KiB ahead with `MADV_POPULATE_WRITE`. Objects are unchanged;
`wf_gates` 9/9.

Cold, user plus kernel cycles in millions, mean of three placements:

| Input | before | after | |
| --- | --- | --- | --- |
| Lua `lstrlib.c` alone | 5.544 | 5.393 | -2.7% |
| Lua `lapi.c` alone | 5.381 | 5.256 | -2.3% |
| Lua `lvm.c` alone | 10.719 | 10.527 | -1.8% |
| c-testsuite, 220 units, one process each | 263.24 | 259.98 | -1.2% |
| musl, 67 units, one process each | 114.00 | 113.28 | -0.6% |
| Lua batch | 51.36 | 50.78 | -1.1% |
| musl batch | 157.13 | 156.55 | -0.4% |
| `sqlite3.c` (its header arena is a huge page: not affected) | 47.62 | 47.37 | placement |

Kernel cycles in millions and page faults by step, placement p0, 300 runs:

| Unit | 4 KiB faults | 64 KiB steps | 128 KiB | 256 KiB | one huge page |
| --- | --- | --- | --- | --- | --- |
| `#include <stdio.h>` | 0.834, 183 | 0.796, 144 | 0.810 | 0.809 | 0.832 (user +0.012) |
| nine standard headers | 1.390, 345 | 1.269, 234 | 1.286 | 1.295 | 1.242 (user +0.018) |
| Lua `lstrlib.c` | 1.646, 473 | 1.505, 346 | 1.510 | 1.503 | 1.468 (user +0.024) |

The two commits together leave Lua's batch at 50.78 against the base's 51.10 to 51.14 and musl's at 156.55 against
155.9 to 156.4.

## The rest of the session: what did not pay

All with byte-identical objects against the base (538 to 1,652 compared), cold user cycles, mean of three
placements. The patches are in `experiments/`.

| Experiment | `sqlite3.c` | Others | Notes |
| --- | --- | --- | --- |
| Skip scan for inactive `#if` groups in two tiers (`skip-scan.patch`) | 43.768 M to 43.676 M (-0.2%) | `shell.c` +0.1%, raddbg 0.0%, radbin -0.2%; Lua's `lstrlib.c`, `lapi.c` and `lvm.c` alone +0.3%, -0.1%, +0.2% | exact (6 M + 2 M + 1.5 M differential fuzz iterations, 14 of 14 planted faults caught); the slow blocks are directive candidates (5,768 of 56,850 on sqlite), not quotes |
| Statement dispatch as one switch | +0.3% to +0.5% | | 11 K fewer mispredicts, more cycles |
| Statement end known before the expression | +0.8% | worse on `shell.c`, RAD | L1I misses 272 K to 350 K |
| Back-end section skew, 16 offsets | 43.64 M to 43.93 M | | one earlier layout read 45.28 M (L1I 521 K) |
| Expression statements kept back and evaluated late (`deferral-*`) | +10.8% | `shell.c` +6.5%, raddbg +2.5%, Lua batch +3.3% | 11,177 statements, 90 K tokens on sqlite; about 930 instructions and 7 mispredicts a statement of bookkeeping |

## Where small units spend their time

Cold, one process a unit, cycles in millions (`scripts/kern.sh`):

| Unit | user | kernel | page faults |
| --- | --- | --- | --- |
| `int x;` | 0.093 | 0.289 | 117 |
| `#include <stdio.h>` | 0.734 | 0.836 | 181 |
| nine standard headers | 2.473 | 1.403 | 345 |
| Lua `lstrlib.c` | 3.882 | 1.651 | 474 |
| `/bin/true` | 0.188 | 0.216 | 55 |

- Nine standard headers are 3.9 of `lstrlib.c`'s 5.5 million cycles. They read 92 files there, each with an
  `openat`, `fstat`, `read` and `close`. (In the cloud container `lstrlib.c`'s headers are 76 files, 452 KB and
  5,545 directive lines.)
- `scripts/kb.c` reads the same 75 files in a fresh process: 0.415 million kernel cycles into one huge page,
  0.606 million into 4 KiB pages (125 faults), 0.465 million into 4 KiB pages populated by one
  `MADV_POPULATE_WRITE`; dropping `fstat` saves 0.040 million and `close` 0.047 million; `mmap` of each file costs
  0.150 million more.
- `lstrlib.c` profile by symbol (`scripts/profl.sh`): `wf_warp_inactive_if` 9.1%, `wf_handle_directive` 7.3%,
  `wf_pp_compile_tmpl_complex_cold` 6.1%, `wf_lex_tile_core` 5.7%, the `#if` evaluators together about 15%.
- Warm stages of `lvm.c` (`--perf-stages`): PP 3.57 of 7.65 million cycles, LEX 2.11, FUNC_BODY 1.25.
- Macro template compilation is 10% to 13% of Lua's batch on the 9700X. In the cloud container's ticks: 1,615
  compiles in the batch, none kept across units; the complex compiler runs 4.3 passes a call and walks 5.1 times
  the tokens it emits; 5% to 13% of a Lua unit alone, 2% to 3.4% of RAD's units and `sqlite3.c`, and 1.9% of
  musl's batch.

## Files

- `raw/cycles.txt`, `raw/instructions.txt`, `raw/pair_radbin.txt`, `raw/pair_lnk.txt`, `raw/pair_rad.txt`: the
  first commit's final measurements as printed. `raw/populate.txt`: the second commit's.
- `scripts/`: as run, with the session's directory on the host written `4961-session`. The lock wrapper, builds, `perf stat` tables (`tot.sh`, `sweep_run.sh`, `cyc.sh`), exact
  instruction counts (`ins1.sh`), per-symbol instruction and cycle profiles (`insd.sh`, `profl.sh`, `profr.sh`),
  page-fault attribution (`pf.sh`, `flt.sh`), the kernel-cost micro-benchmark (`kb.c`, `kb.sh`, `kern.sh`),
  the gate runner (`gates.sh`), the pair timing (`pair.sh`), the final run (`final.sh`) and the object
  comparison (`objcmp.sh`).
- `experiments/`: the patches that did not pay, against `b4465d4d`.
