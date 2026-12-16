# Wavefront: a compile ends before glibc starts (buster#4961)

Measured on the 9700X (`benchpress`, Linux 6.18.50-2-lts) on 2026-12-16, every run under the shared lock.
Base: buster `a09952ea` (`pa1` in `raw/`). Candidate: the next commit on branch `claude/magical-thompson-gpxh78`,
"wavefront: a compile ends before glibc starts" (`st6` in `raw/`, built from its sources before its message and
guide text were written).

Builds: CI's clang, `-O3 -march=znver5 -fno-strict-aliasing`, static `buster-wf-cc`, at three code placements
(`wf_pad.c` with 0, 1040 and 2096 bytes, `scripts/build.sh`; the candidate links with `-Wl,-e,wf_cc_start`).
Inputs in the page cache, objects to `/dev/shm`, CPU 2, its SMT sibling offline.

## Where a small unit's process went

`scripts/start.sh`, 500 runs, cycles in millions (`raw/start_pa1.txt`):

| Program | user | kernel | page faults |
| --- | --- | --- | --- |
| static, no libc, `exit_group` only | 0.001 | 0.028 | 1 |
| static glibc, `int main(void){return 0;}` | 0.060 | 0.112 | 26 |
| `buster-wf-cc` on `int x;`, base | 0.093 | 0.287 | 117 |
| `buster-wf-cc` on `#include <stdio.h>`, base | 0.723 | 0.793 | 144 |

- glibc's own start-up is 0.14 M cycles and 25 faults a process: 12% of an average c-testsuite unit (1.18 M).
- A first-touch page fault costs about 2,100 cycles: `scripts/pv.c` touches 60 scattered pages for 0.126 M more than
  it costs to touch none (`raw/pv.txt`, mode 0 against mode 3). About 40% of the base's "user" cycle samples on
  `int x;` land on kernel entry addresses: the counter charges the fault's entry to user mode.
- The base's 117 faults on `int x;` by place (`raw/pfmap_pa1_empty.txt`, `raw/pfimg_pa1_empty.txt`): 61 in the slabs,
  22 in `.bss` (18 of them in the engine's own `WfEngine`, 230 KB with its scalars spread between large arrays),
  16 windows of text, 9 in read-only and relocated data, 5 stack, 2 heap.

## Result

Cold, user plus kernel cycles in millions, mean of the three placements, 15 runs each (`raw/cycles.txt`,
`scripts/tot.sh`):

| Input | base | candidate | |
| --- | --- | --- | --- |
| c-testsuite, 220 units, one process each | 260.28 | 215.95 | -17.0% |
| musl, 67 units, one process each | 113.10 | 101.27 | -10.5% |
| Lua `lstrlib.c` alone | 5.586 | 5.308 | -5.0% |
| Lua `lapi.c` alone | 5.449 | 5.146 | -5.6% |
| Lua `lvm.c` alone | 10.704 | 10.397 | -2.9% |
| `sqlite3.c` | 46.870 | 46.777 | -0.2% |
| `shell.c` | 18.113 | 18.069 | -0.2% |
| RAD `radbin_main.c` | 55.622 | 55.440 | -0.3% |
| RAD `raddbg_main.c` | 186.599 | 186.313 | -0.2% |
| RAD `lnk.c` | 69.669 | 69.580 | -0.1% |
| Lua, 33 units, one process | 51.151 | 50.798 | -0.7% |
| musl, 1,336 units, one process | 156.693 | 156.097 | -0.4% |

Placement p0, 500 runs (`raw/kern_pa1.txt`, `raw/kern_st6.txt`, `scripts/kern.sh`), user + kernel and page faults:

| Unit | base | candidate | |
| --- | --- | --- | --- |
| `int x;` | 0.093 + 0.292, 117 | 0.040 + 0.173, 65 | -44.7% |
| `#include <stdio.h>` | 0.728 + 0.793, 144 | 0.639 + 0.685, 108 | -13.0% |
| nine standard headers | 2.465 + 1.266, 234 | 2.370 + 1.157, 198 | -5.5% |
| Lua `lstrlib.c` | 3.862 + 1.504, 346 | 3.767 + 1.382, 286 | -4.0% |

System calls of `int x;`: 29 to 15 (no `brk`, `arch_prctl`, `set_tid_address`, `set_robust_list`, `rseq`,
`prlimit64`, `readlinkat`, `getrandom`, `mprotect`).

## Steps

Each step against the one before, from separate runs of `scripts/tot.sh` and `scripts/kern.sh` during the session
(the binaries `st1`, `st4`, `st5` are not kept in `raw/`):

| Step | c-testsuite singles | musl 67 singles | `int x;` (p0) |
| --- | --- | --- | --- |
| base `pa1` | 259.30 | 113.14 | 0.375, 117 faults |
| `st1`: own entry, raw system calls, own memory and string functions, paths without `snprintf` | 225.05 | 101.95 | 0.264, 94 |
| `st4`: exact decimal floating constants, signature overflow array from the kernel, baked macro tables copied when a tile names a macro | 217.80 | 101.82 | 0.220, 74 |
| `st5`: `WfEngine`'s large arrays behind its scalars | 215.37 | | 0.211, 65 |
| `st6`: source mapped before its read and its copy | 215.95 | 101.27 | 0.213, 65 |

`st5` against `st4` on large inputs, to see that moving the arrays costs nothing: `sqlite3.c` 47.544 to 47.420,
`radbin_main.c` 55.718 to 55.716, Lua's batch 51.091 to 50.888, musl's batch 155.838 to 155.483; instructions equal
to within 0.012 M. `st6` against `st5`: `lstrlib.c` 5.396 to 5.298 (317 faults to 286), `lvm.c` 10.428 to 10.405.

## Next commit: header descriptors left to exit

buster `34c5a5c9` (`st7`) against the commit above (`st6`), `raw/close_st6_st7.txt`. A process that compiles one unit
leaves its first 128 header descriptors open; the kernel closes them at exit. A unit with `<stdio.h>` alone makes 2
`close` calls where it made 31, and one `prlimit64` call for the descriptor limit.

| Input | before | after | |
| --- | --- | --- | --- |
| c-testsuite, 220 units, one process each | 216.14 | 214.23 | -0.9% |
| musl, 67 units, one process each | 101.03 | 100.15 | -0.9% |
| Lua `lstrlib.c` alone | 5.352 | 5.281 | -1.3% |
| `#include <stdio.h>` (p0, 500 runs) | 1.324 | 1.301 | -1.7% |
| nine standard headers (p0, 500 runs) | 3.527 | 3.463 | -1.8% |

Objects unchanged on 1,657 units; `wf_gates` 9 of 9. Against the base `a09952ea`, c-testsuite's singles are at
214.23 against 260.28 (-17.7%) and musl's 67 at 100.15 against 113.10 (-11.4%).

The commit after it (`st8`) keeps half the descriptor limit, up to 2,048, for RAD's unity units, which read 500 to
800 files. Kernel cycles, mean of three placements: `radbin_main.c` 9.509 to 9.084, `lnk.c` 10.466 to 10.122,
`raddbg_main.c` 25.031 to 24.576. `radbin_main.c`'s system calls with it: 681 `openat` (161 fail: a quoted include
is tried beside the including file first), 514 `fstat`, 489 `read`, 3 `close`. Its kernel profile
(`scripts/profk.sh`): `clear_page_erms` 18%, the read path about 13%, path lookup and open about 8%.

The commit after that (`st9`) cuts the object file with `ftruncate` only if it was longer than the object (one
`fstat` after the open asks). `ftruncate` to a regular file's own size still walks its pages: `shmem_undo_range`
and the inode's lock and times were about 7% of the kernel samples of musl's batch. Cycles, mean of three placements:
musl's batch 156.000 to 152.565 (-2.2%, kernel 25.811 to 23.293), Lua's batch 51.027 to 50.549 (-0.9%).
c-testsuite's units one process each read 213.887 against 214.382: `scripts/sweep_run.sh` writes every unit's object
to one path, so about half of them find a longer file and are cut as before.

`scripts/objcmp.sh` can report `rad_lnk` once in a while: `lnk_config.c` prints `__TIME__`, so two compiles that
straddle a second differ in one byte with any driver. Compile it again.

## Merged with main

buster `8c3922c5` (`mg1`: the branch merged with `main` at `61b855bf`) against that `main` (`main1`). #5210 on `main`
gives a medium unit and a batch a huge page shared by their hot tables and header text, and a huge page for the
token tile from 16 KiB of input. `raw/merged_cycles_small.txt`, `raw/merged_cycles_large.txt` (mean of three
placements, 15 runs), `raw/merged_kern_*.txt` (p0, 500 runs).

| Input | main | branch | |
| --- | --- | --- | --- |
| c-testsuite, 220 units, one process each | 257.52 | 212.75 | -17.4% |
| musl, 67 units, one process each | 111.36 | 99.18 | -10.9% |
| Lua `lstrlib.c` alone | 5.384 | 5.047 | -6.3% |
| Lua `lapi.c` alone | 5.145 | 4.824 | -6.2% |
| Lua `lvm.c` alone | 9.860 | 9.505 | -3.6% |
| `sqlite3.c` | 46.647 | 46.417 | -0.5% |
| `shell.c` | 18.059 | 17.881 | -1.0% |
| RAD `radbin_main.c` | 59.658 | 55.513 | -6.9% |
| RAD `raddbg_main.c` | 188.524 | 188.117 | -0.2% |
| RAD `lnk.c` | 73.518 | 69.695 | -5.2% |
| Lua, 33 units, one process | 49.319 | 48.726 | -1.2% |
| musl, 1,336 units, one process | 154.120 | 150.907 | -2.1% |
| `int x;` (p0), faults 117 to 65 | 0.381 | 0.207 | -45.7% |
| `#include <stdio.h>` (p0), 142 to 108 | 1.461 | 1.246 | -14.7% |
| nine standard headers (p0), 234 to 198 | 3.616 | 3.361 | -7.1% |

The RAD rows include the branch's first commit (unity units emit a static function once something names it,
`../wavefront-4961-lazy-static-2026-12-16`). 1,651 of 1,657 objects are byte-identical to `main`'s; the five RAD units
and the unity fixture differ, as that commit intends. `wf_gates` 9 of 9.

With the shared huge page, a medium unit's first 2 MiB of header text needs no mapping ahead, and the map-ahead of
`a09952ea` now starts past that page, or past a batch's 64 MiB ELF scratch, which it would otherwise have mapped
when a batch's header text first crossed it.

## After the merge: first pages in one call

The commit after the merge (`mg2`) maps, for a unit with an include, the first page of each of about sixty arrays
with one `process_madvise(MADV_POPULATE_WRITE)`, together with the twelve prefixes #5059 mapped with `madvise`.
`raw/map_first.txt`:

| Input | merged branch | with the call | |
| --- | --- | --- | --- |
| `#include <stdio.h>` (p0), page faults 108 to 59 | 1.246 | 1.214 | -2.6% |
| nine standard headers (p0), 198 to 149 | 3.361 | 3.291 | -2.1% |
| c-testsuite, 220 units, one process each | 212.58 | 209.94 | -1.2% |
| musl, 67 units, one process each | 99.13 | 97.64 | -1.5% |
| Lua `lstrlib.c` alone | 5.079 | 5.033 | -0.9% |

The cycles saved are user-mode ones (the fault entries); the kernel side is flat. The same list for a unit without
an include (`mg3`) took `int x;` from 65 faults to 31 and 0.207 M to 0.209 M, and c-testsuite's singles the same as
`mg2` within the noise: it is not in the commit. Against `main` at `61b855bf`, c-testsuite's singles are at 209.94
against 257.52 (-18.5%) and musl's 67 at 97.64 against 111.36 (-12.3%).

## Which units still start glibc

Counted in the cloud container with `strace` (an `arch_prctl` call marks glibc's start-up), same sources:

| Corpus | before the exact constants and the kernel reservation | after |
| --- | --- | --- |
| c-testsuite, 220 units | 5 | 0 |
| Lua, 34 units | 4 | 1 (`lmathlib.c`: a 37-digit constant) |
| musl, 1,336 units | 44 of 334 sampled | 141 of 1,336 (hexadecimal and long decimal constants in `src/math`) |

`sqlite3.c` starts it too (its constants). glibc 2.39's late start-up used 4,696 bytes of stack, measured by
filling the 256 KiB gap with a pattern and finding the lowest byte it changed.

## Checks

- Objects byte-identical to the base's on 1,657 of 1,657 units (`scripts/objcmp.sh` with `MUSL_STRIDE=1`: sqlite3.c
  at three tile targets, shell.c, five RAD units and its assets, Lua's 34 units alone and as a batch, c-testsuite's
  220, musl's 1,336 alone and as a batch, the value and preamble fixtures).
- `wf_gates` 9 of 9 on the 9700X (build with the new link flag and the check of what the driver's object asks glibc
  for, self, tile, c-testsuite 220/220, SQLite, Lua, musl 1,336/1,336, RAD 5/5 and 8/8, ASan+UBSan).
- The build gate's check fails a driver with an added `getenv` and `puts` call, naming both.
- The driver's own `memmove`, `memset`, `memcmp`, `memchr`, `strlen`, `strchr`, `strrchr`, `strcmp`, `strncmp` and
  `strstr` against byte loops on 3 million random cases (`scripts/memtest.c`, which includes the functions' text
  from `tools/wavefront/wf_cc_start.c` under other names): overlapping moves both ways, sizes 0 to 9,000, buffers
  that end at an inaccessible page. No difference and no fault.
- `wf_parse_double` against glibc's `strtod` on 20 million random constants (digits, points, exponents, suffixes,
  hexadecimal prefixes): value bits and end pointers equal; the exact path took 53% of them.
- Value fixtures: 0 of 8 units differ from clang, 0 of 325 tile builds differ; `buster-wf --test`; preamble
  fixtures; `single_return` 0.
- Diagnostics, a unit with `__DATE__` and floating constants, Lua's batch and `--wf-pipe` on `sqlite3.c` (threads)
  all run through the late start and give the base's objects.

## Measured on the way

- One `process_madvise(MADV_POPULATE_WRITE)` over 60 scattered pages in place of 60 faults (`scripts/pv.c`,
  `raw/pv.txt`): 0.140 M against 0.161 M for the process, 0.34 K cycles a page saved of 2.1 K. Sixty separate
  `madvise` calls: 0.153 M. Scattered pages stay expensive however they are mapped; a contiguous range maps for
  about 0.9 K a page (the header arena, the source).
- `MADV_POPULATE_READ` over the whole text: the kernel still maps it 16 pages at a time, and a small unit touches
  7 of its 21 windows.
- The candidate's 65 faults on `int x;` (`raw/pfmap_st6_empty.txt`): 42 in the slabs, 8 in `.bss`, 7 text windows,
  5 stack. A debug build in the cloud container lists the slab pages by array: 18 in the tile (one page for each of
  its nine mask arrays, two depth arrays, kind, length and data, the header and three of intern scratch), 16 the
  first pages of identifier, symbol and section arrays, 2 in the identifier hash. Each array's first page is far
  from the next by the array's capacity.

## Files

- `raw/cycles.txt`: the result table's runs. `raw/kern_*.txt`: the p0 table and system call counts.
- `raw/start_*.txt`: floors, segment sizes, kernel and user symbol profiles of `int x;`.
- `raw/pfmap_*.txt`, `raw/pfimg_*.txt`: page faults by segment, 64 KiB window, faulting function and nearest symbol.
- `raw/merged_*.txt`: the branch merged with `main` against that `main`.
- `raw/map_first.txt`: the first pages mapped in one call.
- `raw/pv.txt`: the vectored populate probe. `raw/close_st6_st7.txt`: the next commit's runs.
- `scripts/`: `start.sh`, `pfmap.sh`, `pfimg.sh`, `pv.c`, `pv.sh`, `profk.sh`, `kern.sh`, `tot.sh`, `sweep_run.sh`, `build.sh`
  (`LEXTRA=-Wl,-e,wf_cc_start` for the candidate), `lock.sh`, `gates.sh`, `objcmp.sh`, `pfb.sh`, `strc.sh`;
  `memtest.c` and `strtod_fuzz.c` (the two differential tests: `strtod_fuzz.c` holds a copy of `wf_parse_double`,
  `memtest.c` includes the text of `wf_cc_start.c` from `#define BUSTER_WF_CC_LIBC` on as `mem_under_test.inc`, with
  the two alias names changed to the test's).
