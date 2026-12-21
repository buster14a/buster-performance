# Wavefront: what the header-range remap of the source arena costs (buster#5709)

[buster#5709](https://github.com/buster14a/buster/issues/5709) listed two anonymous remaps of the source arena that
drop its `MADV_NOHUGEPAGE`. [buster#5713](https://github.com/buster14a/buster/pull/5713) fixed the first, the remap of
a mapped source in `wf_unmap_source`
([record](../wavefront-5709-warm-reset-page-policy-2026-12-21/README.md)). This record measures the second. When a
unit's include directories hash differently from the last unit's, `wf_prepare_unit_cold`
(`src/buster/compiler/c_wavefront.c`) drops the header cache and maps the range above `src_map_limit` anonymous
again, without the mark. Headers of 64 KiB or more are mapped into that range, from the arena's top down
(`c_wavefront_pp.c`), and only by an engine that is not a batch and has no `--hdr-cache`: a batch reads every header
into the arena.

## Result

Nothing to fix.

- **The unmarked range takes no huge page.** Nothing writes it as anonymous memory: the next unit's headers are mapped
  over it from their files, and the lexer's padding reads at most the 4 KiB page after each (`c_wavefront_pp.c`
  leaves that page out of the mapping). Forced to remap at every unit, an engine
  faults the same 7 huge pages a process whether the range is marked again or not, and every process ends with the
  same 2 MiB of huge pages in its source arena (the header cache's own `MADV_HUGEPAGE` page).
- **Marking it again changes nothing measurable:** 5.796 against 5.800 ms a compile alone, 7.995 against 8.004 at
  eight workers, inside the spread of the control (5.787, 8.010), which is the as-main arm run a second time.
- **No driver reaches the remap in use.** `buster-wf-cc` compiles one unit in an engine that maps headers, so its
  include set never changes; `buster-wf --bench-warm` remaps once a process, at its first timed repetition, and only
  for a unit that maps a header.

What a change of include set does cost is the rest of the change: the header cache is dropped and the next unit reads
and maps its headers again, +0.23 ms a compile alone and +0.72 ms at eight workers in the forced runs below.

## Where the remap runs

Main's two drivers (`c177a7a`, the 9700X build) under `strace -e trace=mmap,madvise` (`scripts/census.sh`,
`raw/check/census.txt` and `raw/check/census/`). A file mapped at the arena's start is the unit's source, a file
mapped elsewhere in the arena a header; an anonymous `MAP_FIXED` mapping at the start is `wf_unmap_source`'s remap,
one elsewhere the header-range remap.

| run | units | source maps | header maps | source remaps | header-range remaps |
| --- | ---: | ---: | ---: | ---: | ---: |
| `buster-wf-cc -c shell.c` | 1 | 1 | 1 (`sqlite3.h`) | 0 | 0 |
| `buster-wf-cc -c wrap.c` | 1 | 0 | 1 (`sqlite3.c`) | 0 | 0 |
| `buster-wf-cc -c shell.c wrap.c` (a batch) | 2 | 1 | 0 | 1 | 0 |
| `buster-wf --bench-warm 3 shell.c` | 4 | 4 | 2 | 3 | 1 |
| `buster-wf --bench-warm 3 sqlite3.c` | 4 | 4 | 0 | 3 | 0 |

`wrap.c` is one line, `#include "sqlite3.c"`: the amalgamation as a 9,507,037-byte header (`scripts/wrap.c`). Every
run has `-I` the corpus's `sqlite` directory and the sqlite gate's two `-D` options.

- `buster-wf-cc` with two inputs, or a manifest of several jobs, is a batch and maps no header.
- `--bench-warm` remaps at its first timed repetition: the first unit appends the system include directories to the
  engine's list (`wf_pp_init_sys_dirs_cold`), so the second unit's list hashes differently and the header cache is
  dropped once. `sqlite3.c`'s headers are all under 64 KiB: nothing is mapped and nothing remapped.
- `--perf-stages` repeats one unit with one include set, as `--bench-warm` does, and the fuzzer has no include
  directories (`-nostdinc`, none given). The warm server of
  [buster#5249](https://github.com/buster14a/buster/issues/5249) and the worker processes of
  [buster#5268](https://github.com/buster14a/buster/issues/5268) would reach it; neither exists yet.

## Forced: every unit changes the include set

One executable, `buster-wf --bench-warm 400` from main's tree with `scripts/ab.patch.py`'s switches (`host/ab.diff`;
measurement only). Every process compiles `shell.c` on even repetitions and `wrap.c` on odd ones, so a remap covers
680 KiB after `shell.c` (`sqlite3.h` and the page after it) and 9,292 KiB after `wrap.c` (`sqlite3.c` and its).

- **one set:** the include set stays; the range is remapped once, at the first repetition (as `--bench-warm` does).
- **as main:** the first `-I` directory is spelled another way (`DIR/.`) on odd repetitions, so the list's hash
  changes at every repetition and nothing else does: the engine drops the header cache and remaps the range 400
  times a process, as main does.
- **re-marked:** as main, and the remapped range is marked `MADV_NOHUGEPAGE` again (what buster#5713 does for the
  source range).
- **control:** as main, a second time.

Per compile, medians over four rounds (one worker on CPU 2: 4 processes, 1,604 compiles an arm; eight workers on
CPUs 0–7: 32 processes, 12,832 compiles; `tables/hdr.tsv`, rounds in `tables/hdr-rounds.tsv`).

| | one set | as main | re-marked | control |
| --- | ---: | ---: | ---: | ---: |
| **One worker**, ms | 5.574 | 5.800 | 5.796 | 5.787 |
| user + kernel cycles (M) | 30.48 + 0.414 | 30.55 + 1.556 | 30.54 + 1.554 | 30.51 + 1.551 |
| user instructions (M) | 70.811 | 70.272 | 70.272 | 70.272 |
| page faults | 19.3 | 97.2 | 97.2 | 97.2 |
| memory read + written (MB) | 2.92 + 0.09 | 3.13 + 0.13 | 3.15 + 0.12 | 3.19 + 0.12 |
| **Eight workers**, ms | 7.280 | 8.004 | 7.995 | 8.010 |
| user + kernel cycles (M) | 33.88 + 2.140 | 34.51 + 5.197 | 34.54 + 5.148 | 34.49 + 5.069 |
| page faults | 23.8 | 161.0 | 159.1 | 157.1 |
| memory read + written (MB) | 8.36 + 4.72 | 8.82 + 5.65 | 8.87 + 5.66 | 8.85 + 5.63 |
| **Every process**, header-range remaps | 1 | 400 | 400 | 400 |
| huge-page faults | 7 | 7 | 7 | 7 |
| huge pages in the source arena at its end | 2 MiB | 2 MiB | 2 MiB | 2 MiB |
| `MADV_NOHUGEPAGE` mappings in the source arena at its end | 3 | 2 | 3 | 2 |

- Re-marked against as main: −0.004 ms alone, −0.009 ms at eight; the control reads −0.013 and +0.006 from as main.
  The rounds overlap: at eight, as main 7.996 to 8.012 ms, re-marked 7.980 to 8.013, control 8.001 to 8.018.
- Huge-page faults are the kernel's `thp_fault_alloc` over each cohort: 7 a process, the engine's huge-page slabs at
  its start (56 for eight). The counter is the host's: it read 2 to 6 more in 6 of the 24 cohorts that remap at every
  unit, in all three arms (as main 10 and 58, re-marked 59, control 62, 59 and 58), against 400 remaps a process and
  3,200 in an eight-worker cohort. A huge page faulted in the range at each unit would add one a remap.
- The last two rows are each process's own `/proc/self/smaps` at its end (its `ab:` line): the re-marked range joins
  the arena's marked mapping again, and neither way holds a huge page.
- One set against as main is what the include change costs here: +0.226 ms alone (+1.14 M kernel cycles, 78 more
  page faults: every unit maps its header again and faults it in) and +0.724 ms at eight (+3.06 M kernel and
  +0.63 M user cycles, 137 more faults). The three arms that remap run 0.539 M fewer user instructions a compile than
  one set, the same in each (not studied here).

## Checks

- Every cohort's runs exited 0: 144 processes, `failed` 0, and each round wrote its `.done`, which `hdrab.sh` writes
  only when every cohort succeeded; no other process above 50% of a CPU before or after any cohort (`*.strays.txt`
  empty).
- All 144 `shell.c` objects hash to `d7009c551cd4443db18715a1b70613aa15fb8f4e5c123b7c495d98d69e65fb23` and all 144
  `wrap.c` objects to `4bc9089212ac7ebf06a4c6b4caed647f91bf6f4812b5d51147c1e1ae6ae902b6`, as do the census's and the
  check's (`raw/check/objects.txt`). The second is the `sqlite3.c` object of the warm-reset record: the amalgamation
  compiles to the same object as a header as it does as a source.
- Every process's `ab:` line reports 400 header-range remaps (1 with one set) and 2,048 kB of huge pages in the
  source arena (`raw/hdr-basic/r*/reports/`).
- Each round held the lock for about 24 s, its own script the holder before and after (`raw/hdr-basic/r*/hold.txt`).
- `tables/` reproduces from `raw/`: `python3 scripts/reduce.py raw tables`.
- `host/hdr.log`'s exit lines are the commands' own statuses: `scripts/queue3.sh` takes each on its own line before
  logging it, and stops at the first that fails.

## Setup

- Ryzen 7 9700X (`benchpress`), kernel 6.18.50-2-lts, transparent huge pages `always` (defrag `madvise`,
  `max_ptes_none` 511, the huge zero page on), SMT on with CPU 10, CPU 2's sibling, offline; the `performance`
  governor (`host/env.txt`). Every run inside one hold of the shared lock (`scripts/lock.sh`).
- `main` is a `git archive` of `c177a7a8c95c52f4d105cb63695b9520fd31d04b` (it has buster#5713). `scripts/build.sh`
  patches a copy with `scripts/ab.patch.py` and builds, with the 9700X job's clang 23.1.4 (`host/toolchain.txt`),
  main's `buster-wf` (`-O3 -g -march=znver5`) and static `buster-wf-cc`, the guide's lines, the patched `buster-wf`,
  and the cohort runner `allcore` of
  [wavefront-5268-eight-workers-2026-12-21](../wavefront-5268-eight-workers-2026-12-21/README.md)
  (`scripts/tools/allcore.c` there, byte for byte; not copied here). `host/SHA256SUMS.bin` has the executables'
  hashes.
- `scripts/check.sh` runs the census and each arm for 4 repetitions. `scripts/hdrab.sh ROUND basic 400` runs eight
  cohorts a round, four arms at one and eight workers, their order rotated by round, objects on `/dev/shm`, with the
  memory controllers' and the package's counters and the kernel's `thp_*` counters around each cohort.
  `scripts/queue3.sh` ran `scripts/hdr.q`, one hold a line. On the host `wrap.c` was `wrap/wrap.c`.

## Limits

- The forced arms spell one directory two ways: the include set's hash changes and the files found do not. A real
  change of directories also finds other headers; the remap's own work is the same.
- `wrap.c` is a stress unit, a 9.5 MB header; `shell.c` with `sqlite3.h` is the half a real build has.
- The huge-page fault counts are host-wide; the `ab:` lines see the arena only at each process's end.
- One host and kernel. The warm server of buster#5249 and the workers of buster#5268 are designs, and their engines
  may place headers differently.
