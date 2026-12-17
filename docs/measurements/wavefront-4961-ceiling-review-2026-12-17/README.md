# Wavefront on `main` after #5212: where the time is, and what the ceiling issues rest on (buster#4961)

Measured on the 9700X (`benchpress`, Linux 6.18.50-2-lts) on 2026-12-17, every build, run, profile and report under
the shared lock. They are the measurements behind the reviews of buster#5213 to #5219 and behind the issues filed
with them.

- **Engine:** buster `main` at `c4a534a1` (the merge of #5212), unchanged.
- **Builds:** CI's clang 23.1.4, `-O3 -g -march=znver5 -fno-strict-aliasing`, static `buster-wf-cc` at three code
  placements and `buster-wf` (`scripts/build_one.sh`). The hot symbols sit where #5212's record has its candidate's
  (`provenance.txt`).
- **Runs:** CPU 2, its SMT sibling offline, inputs in the page cache, objects to `/dev/shm`. Commands a corpus:
  `scripts/corp.sh` (the ones #5212's record used).

Cycles are millions unless a unit is given.

[Another record of the same day](../wavefront-5219-coverage-2026-12-17/README.md) has stage counters of the same
commit from another session, with coverage counts and no timings of a fresh process. Its warm stage cycles agree
with section 1 within 2.5%. It notes that one of its `sqlite3.c` compiles ran outside the lock at 09:17:14 UTC; the
run of this record in progress then was `profiles/hello_kernel.txt` (300 profiled runs between 09:15 and 09:24), whose
shares do not rest on any one run.

## 1. Stages of a warm compile (`buster-wf --perf-stages 5`, never multiplexed)

| unit | all | `LEX` | `INTERN` | `PP` | `STRUCT` | `FILE_SCOPE` | `FUNC_BODY` | `ENCODE` | `ELF` | instructions | mispredicts |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| `sqlite3.c` | 42.02 | 9.48 | 3.63 | 4.98 | 0.32 | 1.68 | 20.28 | 1.61 | 0.21 | 97.4 | 620.7 K |
| `shell.c` | 14.42 | 4.59 | 1.23 | 1.47 | 0.09 | 0.65 | 5.88 | 0.50 | 0.14 | 35.1 | 195.1 K |
| `raddbg_main.c` | 153.76 | 25.84 | 20.33 | 22.30 | 2.10 | 16.92 | 57.92 | 4.82 | 1.29 | 495.6 | 1,249.5 K |
| `radbin_main.c` | 44.48 | 9.63 | 5.72 | 9.94 | 0.44 | 3.23 | 13.72 | 1.03 | 0.11 | 133.7 | 454.4 K |
| `lnk.c` | 56.53 | 10.33 | 6.35 | 10.24 | 0.52 | 3.82 | 22.76 | 1.60 | 0.19 | 158.6 | 638.4 K |

`all` is the uninstrumented reference pass; the stages sum within 1.5% of it. Per stage, with caches and Zen 5's
front-end and back-end slots: `stages/`.

- `sqlite3.c`'s `FUNC_BODY`: 45.8 M instructions and 363.6 K mispredicts over 542,731 body tokens (the census, section
  6): 37.4 cycles, 84 instructions and 0.67 mispredicts a body token.
- `raddbg_main.c`'s `INTERN`: 20.33 M cycles, 66.4 M instructions (59 an identifier over 1,125,193), 141.2 K
  mispredicts, 44.3 M dispatch slots stalled on the back end (5.5 M cycles at eight a cycle: 27% of the stage).

## 2. Functions of a warm compile (`perf record -e cycles:u`, `buster-wf --bench-warm`)

Share of the compile's user cycles (`profiles/e1p_*.txt`; `sqlite3.c` was sampled every 20,011 cycles, which the
kernel throttles, the RAD units every 100,003).

| | `sqlite3.c` | `raddbg_main.c` | `radbin_main.c` |
| --- | ---: | ---: | ---: |
| `wf_eval_expr` | 15.8% | 10.6% | 9.6% |
| `wf_lex_tile_core` (tokens and comments) | 8.9% | 7.0% | 6.2% |
| `wf_lower_function_body_fast` | 7.1% | 2.3% | 2.1% |
| `wf_warp_inactive_if` (skipped `#if` groups) | 5.5% | 1.3% | 2.6% |
| `wf_pp_expand_raw_to_tile` | 3.9% | 2.5% | 2.4% |
| `wf_handle_directive` | 2.4% | 1.5% | 2.5% |
| `wf_intern_batch_t1_2w` (names of 9 to 24 bytes) | 1.7% | 4.3% | 2.3% |
| `wf_intern_resolve_t1_mask_cold` | 1.1% | 2.1% | 3.2% |
| `wf_init_global_step_cold` + `wf_init_flat_struct_array_avx512` | 0.4% | 4.8% | 0.5% |

`LEX` on `sqlite3.c` (22.5% of the compile) is therefore the token loop 8.9, skipped groups 5.5 and directive
handling (handler, `#define` registration and bodies, `#if` evaluation, line tails) about 8.

## 3. A fresh process (`buster-wf-cc`, `perf stat -r 15`, objects overwritten in place)

| input | user | kernel | kernel share | elapsed | system calls | faults |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| `sqlite3.c` | 42.66 | 2.91 | 6.4% | 8.26 ms | 545 | 283 |
| `shell.c` | 15.17 | 2.08 | 12.1% | 3.28 ms | 559 | 160 |
| `raddbg_main.c` | 161.18 | 24.38 | 13.1% | 34.54 ms | 2,772 | 1,016 |
| `radbin_main.c` | 44.80 | 8.71 | 16.3% | 9.98 ms | 1,696 | 291 |
| `lnk.c` | 57.28 | 9.07 | 13.7% | 12.32 ms | 1,850 | 298 |
| Lua, 33 units, one process | 39.33 | 4.07 | 9.4% | 7.78 ms | 1,233 | 428 |
| musl, 1,336 units, one process | 112.15 | 26.41 | 19.1% | 25.31 ms | 12,444 | 651 |

`cold/perfstat_strace_*.txt`. musl's 12,444 calls: `openat` 3,298 (180 failed), `close` 3,103, `fstat` 3,050,
`read` 1,568, `write` 1,329, `getdents64` 48.

**Where the kernel's cycles go** (`perf record -e cycles`, one run a profile, 25 to 60 runs merged, kernel symbols
resolved; `profiles/cold_*.txt`). The sampling inflates the kernel's share, so each figure is the symbol's share of
the kernel's own samples times the kernel cycles above:

| | `sqlite3.c` | `raddbg_main.c` | Lua batch | musl batch |
| --- | ---: | ---: | ---: | ---: |
| `clear_page_erms` (zeroing new pages) | 0.87 (1.9% of the run) | 9.16 (4.9%) | 1.62 (3.7%) | 5.48 (4.0%) |
| mapping file pages (`next_uptodate_folio`, `filemap_map_pages`, `folio_add_file_rmap_ptes`) | 0.45 | 2.96 | not in the top 30 | not in the top 30 |
| path lookup, open and close (`__d_lookup_rcu`, `__legitimize_mnt`, `do_dentry_open`, `lockref_*`, `__fput`, ...) | 0.22 | 2.35 | 0.44 | 7.41 (5.3%) |
| copies of `read` (`_copy_to_iter`, `filemap_read`, `filemap_get_read_batch`, ...) | 0.21 | 2.17 | 0.43 | 2.29 |
| reading directories (`btrfs_real_readdir`, `filldir64`, ...) | 0.05 | 0.47 | 0.02 | not in the top 30 |
| `entry_SYSCALL_64` + `do_syscall_64` | 0.04 | 0.29 | 0.05 | 0.96 (0.7%) |

Each row sums the named symbols among a profile's 30 largest, so the rows other than the first are lower bounds.

- **Zeroing** is the largest single kernel cost of every cold compile: 2% to 5% of all its cycles.
- **What `raddbg_main.c` reads** (`cold/io_raddbg.txt`): 5.19 MB through `read`, in 700 files of at most 64 KiB
  (median 2.4 KB); every larger file is already mapped (`MAP_PRIVATE|MAP_FIXED`), among them one of 11.9 MB and one
  of 6.3 MB. Its 60 `getdents64` calls return 70 KB, 32.5 KB of it `/usr/include`.
- **musl's batch, user side** (`profiles/cold_musl.txt`, `cold_musl_memmove_callers.txt`), as shares of its user
  cycles: `wf_pre_restore_cold` 2.8% and its copies 2.0%; `wf_pre_capture_cold`, `wf_pre_put_sparse` and their
  copies 3.3%; `wf_engine_reset_warm` 2.8%; `wf_pre_block_scan_ex` 0.8%. The preamble pool and the reset are about
  11.7% of user cycles, 13 M, 2.4 ms of the 25.3. Header replay and include handling are another 11%.
- **A unit with `<stdio.h>` alone** (`profiles/hello_kernel.txt`, section 5): 120 system calls; of its kernel samples
  `clear_page_erms` is 25.9%, the page allocator's lock 9.3%, reading directories 6%, file reads 6%, path lookup 5%.
- **Fills** (`cold/fills_raddbg_sqlite.txt`): the whole `raddbg_main.c` compile takes 316 K demand fills from L3 and
  101 K from memory; `sqlite3.c` 82 K and 2 K.

## 4. The two-thread tile pipeline that exists (`--wf-pipe`, #5066)

Each arm timed alone, twice, 15 fresh processes a pass, `taskset` inside the timer for both (`pipe/e5b_*.txt`):

| | one thread, CPU 2 | `--wf-pipe`, CPUs 2 and 3 | ratio | cycles, one thread | cycles, pipe |
| --- | ---: | ---: | ---: | ---: | ---: |
| `sqlite3.c` | 8.599, 8.585 ms | 8.052, 8.252 ms | 0.94 to 0.96 | 42.8 user + 2.9 kernel | 44.7 + 9.5 |
| `raddbg_main.c` | 34.914, 34.955 ms | 31.703, 31.819 ms | 0.91 | 160.6 + 24.1 | 168.9 + 29.3 |

Objects are identical to the one-thread ones. By the stage table a two-stage pipeline's ideal is 1.75 times on
`sqlite3.c` (front 18.1 M, back 24.1 M) and 1.82 on `raddbg_main.c`; it gets 1.04 to 1.07 and 1.10. The second
thread and its tables cost `sqlite3.c` 6.6 M kernel cycles (RSS 23 MB to 49 MB, faults 398 to 785).
`pipe/e5_three_arm_*.txt` is an earlier interleaved run: its two one-thread arms read 4% apart on `sqlite3.c`,
which is the neighbour effect of section 7.

## 5. The on-disk header cache that exists (`--hdr-cache DIR`)

Fresh processes, second run onward, `perf stat -r 25` (`hdr-cache/hdr_cache.txt`); objects identical in every row.

| unit | plain: user + kernel | with the cache | total |
| --- | ---: | ---: | ---: |
| `#include <stdio.h>` and a `main` | 0.671 + 0.637 | 0.201 + 0.663 | 1.31 to 0.86 |
| five standard headers | 2.151 + 0.947 | 0.542 + 1.023 | 3.10 to 1.57 |
| Lua `lstrlib.c` | 3.636 + 1.201 | 1.752 + 1.407 | 4.84 to 3.16 |
| Lua `lapi.c` | 3.445 + 1.188 | 2.182 + 1.355 | 4.63 to 3.54 |
| Lua `lvm.c` | 7.908 + 1.471 | 5.670 + 1.769 | 9.38 to 7.44 |
| `sqlite3.c` | 42.729 + 2.833 | 41.739 + 3.451 | 45.56 to 45.19 |
| `radbin_main.c` | 43.839 + 8.124 | 51.949 + 13.434 | 51.96 to 65.38 |

The cache takes three quarters of a header-only unit's user cycles and none of its kernel cycles, which are then
three quarters of what is left; it makes the unity unit slower.

## 6. Census (`buster-wf --census`, `cold/census_rad_sqlite.txt`)

| unit | expanded tokens | in function bodies | skipped-group bytes | `#define` | `#undef` |
| --- | ---: | ---: | ---: | ---: | ---: |
| `sqlite3.c` | 689,267 | 542,731 | 3,634,352 | 5,241 | 225 |
| `raddbg_main.c` | 3,713,633 | 1,456,631 | 2,410,056 | 26,007 | 860 |
| `radbin_main.c` | 950,847 | 405,818 | 1,531,969 | 8,449 | 732 |
| `lnk.c` | 1,123,004 | 554,197 | 1,677,431 | 8,562 | 712 |

With the kept and lowered tokens of the
[lazy-static record](../wavefront-4961-lazy-static-2026-12-16/README.md), the tokens of bodies that are kept back and
never lowered are 321,689 in `raddbg_main.c` (8.7% of its expanded tokens), 265,738 in `radbin_main.c` (27.9%) and
266,575 in `lnk.c` (23.7%).

## 7. `wf_bench --pair` with two arms reads one round, and not the state a build is in

`pair-recount/` recomputes the 21 cells of
[#5212's record](../wavefront-4961-zen5-throughput-2026-12-16/README.md) from its own samples
(`pairclass.py`, `recount.txt`, `by_predecessor.txt`).

- **A sample depends on what ran before it.** A fresh process is faster after a run of its own binary than after the
  other arm's: the base by 0.8% to 5.5%, the candidate by 0.2% to 3.1%, and the two differ most where the builds'
  memory differs most (`radbin_main.c`: base 5.3% to 5.5%, candidate 2.5% to 3.1%; musl: 3.0% and 0.3%).
- **With two arms the round types alternate**, so the per-round ratios fall in two groups (`radbin_main.c` at `p0`:
  0.897 and 0.971), and the median of seven is the lowest of the four rounds in which the base ran first: in these
  receipts round 0, the only round in which each arm follows the other.
- **Round 0 is still starting up.** Its base sample, the first timed run, reads 0.1% to 2.5% above the base's later
  samples after the other arm in 20 of 21 cells; the candidate's round-0 sample is within 0.5% of its own in 17.

Ratios of medians, candidate over base, at `p0`, `p1040`, `p2096`:

| corpus | reported | each arm after itself | each arm after the other |
| --- | --- | --- | --- |
| `sqlite3.c` | 0.980, 0.977, 0.971 | 0.992, 0.983, 0.986 | 0.987, 0.985, 0.983 |
| `shell.c` | 0.939, 0.941, 0.929 | 0.950, 0.946, 0.941 | 0.951, 0.950, 0.944 |
| `raddbg_main.c` | 0.981, 0.972, 0.978 | 0.989, 0.982, 0.984 | 0.982, 0.973, 0.976 |
| `radbin_main.c` | 0.923, 0.911, 0.912 | 0.945, 0.942, 0.941 | 0.924, 0.916, 0.917 |
| `lnk.c` | 0.925, 0.914, 0.923 | 0.954, 0.948, 0.950 | 0.935, 0.923, 0.927 |
| Lua batch | 0.900, 0.887, 0.889 | 0.892, 0.884, 0.884 | 0.897, 0.889, 0.888 |
| musl batch | 0.897, 0.892, 0.889 | 0.921, 0.917, 0.912 | 0.895, 0.894, 0.888 |

A build starts the same compiler again and again, which is the middle column. There #5212 wins in every cell, by
1.3% on `sqlite3.c` (2.4% reported), 5.7% on `radbin_main.c` (8.5%), 4.9% on `lnk.c` (7.9%) and 8.3% on musl
(10.7%); Lua's 11.3% is above its reported 10.8%.

## 8. Two scanners for skipped `#if` groups, kernels alone (`skip/`)

`wf_warp_inactive_if` is 5.5% of `sqlite3.c`'s compile. An instrumented engine (`skip/wf_skip_dump.patch`) writes
every skip's text and the directive it stopped at; `skip/skipbench.c` runs three scanners over those segments, checks
each stop against the engine's, and is timed with `perf stat` (15 runs; a load-only run subtracted).

- **`ref`**: the engine's scanner, ported with its helpers.
- **`new`**: comment state, line tails after a quote or `//`, and first-non-blank positions as segmented fills (one
  add-with-carry each on 64-bit masks), with an exact scalar line scanner for ambiguous blocks.
- **`cand`**: candidates first. The block loop finds only `#`, `/*` and `*/`, and keeps the end of the last `*/`
  and the first `/*` after it; a `#` is judged where it stands. A pending opener with a quote or `//` before it on
  its line, and the overlaps `/*/` and `*/*`, hand the segment to `ref`.

All three give the engine's stop on every one of the 20,890 segments (0 mismatches). `cand` hands one segment
of `shell.c` to `ref`.

One pass in a fresh process (what a compile pays), then a pass in a loop of 100 (`skip/results_9700x.txt`):

| corpus | segments | bytes | directive lines | first pass: `ref`, `new`, `cand` | in a loop: `ref`, `new`, `cand` |
| --- | ---: | ---: | ---: | --- | --- |
| `sqlite3.c` | 2,613 | 3,603,808 | 9,493 | 2.167, 2.004, **1.452** | 1.882, 1.588, 1.060 |
| `shell.c` | 1,366 | 995,694 | 8,384 | 0.791, 0.824, 0.729 | 0.350, 0.630, 0.495 |
| `raddbg_main.c` | 2,761 | 2,375,378 | 21,940 | 1.434, 4.917, 1.506 | 0.808, 4.698, 1.197 |
| `radbin_main.c` | 1,969 | 1,506,466 | 14,820 | 1.026, 2.502, 0.999 | 0.503, 2.169, 0.781 |
| `lnk.c` | 2,104 | 1,650,241 | 18,066 | 1.112, 2.679, 1.167 | 0.563, 2.308, 0.901 |
| Lua batch | 3,619 | 825,899 | 17,908 | 0.866, 1.205, 1.077 | 0.583, 1.014, 0.917 |
| musl batch | 6,458 | 714,271 | 19,441 | 0.588, 1.496, 1.319 | 0.594, 1.449, 1.322 |

- **`new` is refuted.** It removes the mispredicts (23.8 K a pass to 0.7 K on `sqlite3.c`) and spends 2.3 times the
  instructions (7.2 M against 3.1 M): 125 a 64-byte block, nine of them mask moves. It gains 7% on `sqlite3.c` and
  loses everywhere else; on RAD, where 185 of 545 source files end their lines with a carriage return, its rule for carriage returns sends
  1,758 to 3,982 blocks to the scalar scanner.
  Keeping the masks in mask registers (`newk` in the source) is worse still with clang 23, which moves them to
  general registers and back.
- **`cand` wins only where skipped text is code**: `sqlite3.c`'s first pass falls by 0.72 M cycles (33%; 1.7% of its
  compile). It is level on RAD and loses on header text, where a segment is 110 to 230 bytes and holds a directive
  every 37 to 46 bytes: the engine's scanner costs 30 cycles a directive line on musl's and 33 to 48 on Lua's.
- The engine's scanner costs 0.60 cycles a byte on its first pass over `sqlite3.c`'s skipped text and 0.52 in a loop.
- **It cost half that on 13 December.** The takeover's replay of the scanner as it then was
  ([ledger](../wavefront-4961-takeover-2026-12-13/frontend/ledger.md), "L-skip") read 1.04 M cycles a pass in a loop
  over the same text (0.29 a byte) and 2.8% of the compile in the profile, about 1.5 M; today it is 1.88 M in a loop
  and 5.5%, 2.3 M. Between the two, quotes and `//` became events of the block loop (buster `f4fbca72`, `55023ae2`),
  which made the scan exact for a `/*` inside a literal and took its mispredicts from 1.9 K a pass to 23.8 K.
  `cand` reads 1.06 M in a loop with today's answers.
- **A switch on a segment's length does not make `cand` safe** (`skip/results_hybrid_9700x.txt`, a second run, 25
  processes an arm; `hybN` gives `cand` the segments whose stop is at least N bytes away and `ref` the rest, which is
  the bound of a scanner that starts as `ref` and changes over):

  | first pass | `ref` | `cand` | `hyb512` | `hyb2048` |
  | --- | ---: | ---: | ---: | ---: |
  | `sqlite3.c` | 2.213 | 1.401 | 1.435 | 1.486 |
  | `shell.c` | 0.770 | 0.723 | 0.757 | 0.752 |
  | `raddbg_main.c` | 1.416 | 1.517 | 1.499 | 1.506 |
  | `radbin_main.c` | 0.988 | 1.040 | 1.016 | 1.021 |
  | `lnk.c` | 1.067 | 1.194 | 1.181 | 1.184 |
  | Lua batch | 0.869 | 1.081 | 0.931 | 0.903 |
  | musl batch | 0.607 | 1.344 | 0.648 | 0.620 |

  RAD's long skipped groups are header text too (a directive line every 108 bytes, against every 380 in
  `sqlite3.c`), so the change-over has to follow how often `#` is met, not how far the scan has gone.

## 9. A process a unit against one process for the same units (`per-unit/per_unit.txt`)

`perf stat -r 5` over the whole job, children followed; the per-unit rows start each compiler with `posix_spawn` from
`wf_bench --run-list-once`, so they hold that launcher's spawns as a build tool's would.

| units | a process a unit: user + kernel | elapsed | one process: user + kernel | elapsed | cycles, ratio |
| --- | ---: | ---: | ---: | ---: | ---: |
| c-testsuite, 220 | 56.01 + 91.75 | 27.19 ms | 8.94 + 4.57 | 2.45 ms | 10.9 |
| musl, 1,336 | 615.19 + 887.59 | 274.50 ms | 111.54 + 26.81 | 24.99 ms | 10.9 |
| Lua, 33 | 91.76 + 41.96 | 24.25 ms | 39.41 + 4.45 | 7.92 ms | 3.0 |
| `int x;`, 500 times | 21.76 + 117.46 | 26.06 ms | | | |

A unit costs 0.67 M cycles as a process and 0.061 M in a batch on c-testsuite, 1.12 M and 0.104 M on musl. With a
process a unit the kernel has 59% to 62% of all cycles on c-testsuite and musl. The last row is the floor of any
compile that is a process: 0.278 M cycles with its spawn.

## 10. What the kernel charges a fresh process for memory (`zero/`)

`zero/zerocost.c` maps anonymous memory and touches it one way; `perf stat -r 15`, user plus kernel cycles above the
same program that only maps (0.20 M):

| fresh memory | huge pages, a byte every 2 MiB | 4 KiB pages, a byte each | 4 KiB pages, one `MADV_POPULATE_WRITE` |
| --- | ---: | ---: | ---: |
| 2 MB | 0.12 | 0.97 | 0.51 |
| 8 MB | 0.45 | 3.90 | 2.04 |
| 32 MB | 3.33 | 18.44 | 11.93 |
| 64 MB | 11.66 | 40.57 | 27.03 |

- A 2 MiB huge page costs 0.11 M cycles while the process's fresh memory fits the caches, 0.21 M at 32 MB and 0.36 M
  at 64 MB: past the 32 MiB L3 zeroing runs at memory's speed, about 0.18 M cycles a megabyte.
- A first touch of a 4 KiB page costs 1,900 cycles (2,500 at 64 MB); the same page populated in one call 1,000
  (1,650).
- So a huge page pays for itself when the unit would touch more than about 60 of its 512 small pages one by one
  (240 KB), or more than about 115 populated in one call (460 KB); twice to three times that in a unit whose fresh
  memory is past the L3, as `raddbg_main.c`'s is (RSS 89.8 MB).

## 11. A batch divided among cores, with nothing shared (`par/`)

`par/parrun.c` starts N compilers at once, each pinned to its own core (CPUs 0 to N-1) with a contiguous share of the
batch's unit list and its own output directory, and times from the first `fork` to the last exit: 9 repetitions after
one warm-up, the median. It is what N engines cost before any of them shares a pool, a queue or memory. Cycles are
`perf stat`'s over the launcher and its children, a repetition. Every object a split writes is the object the batch
in one process writes (1,336 and 33 files, at 2, 4 and 8 shares, contiguous and round-robin: `par2.txt`).

CPU 2 runs the `performance` governor; the other CPUs run `powersave` with `balance_performance`. Eight shares
together averaged 4.8 to 5.3 GHz (cycles over CPU time) against 5.5 to 5.6 GHz for one process.

| musl, 1,336 units | together: elapsed | against one process | user + kernel | the same shares, each alone on CPU 2: user + kernel | longest, mean share alone |
| --- | ---: | ---: | ---: | ---: | ---: |
| 1 process | 25.30 ms | | 112.3 + 28.2 | | |
| 2 | 15.66 ms | 1.62 | 124.3 + 36.5 | 117.9 + 26.4 | 13.68, 12.98 ms |
| 4 | 10.82 ms | 2.34 | 146.7 + 72.0 | 127.4 + 28.4 | 7.48, 7.00 ms |
| 8 | 11.18 ms | 2.26 | 181.3 + 216.4 | 136.8 + 36.8 | 5.11, 3.91 ms |

| Lua, 33 units | together: elapsed | against one process | user + kernel | each alone: user + kernel | longest, mean share alone |
| --- | ---: | ---: | ---: | ---: | ---: |
| 1 process | 8.04 ms | | 39.6 + 4.8 | | |
| 2 | 5.89 ms | 1.36 | 47.7 + 11.4 | 45.9 + 7.3 | 5.16, 4.82 ms |
| 4 | 5.77 ms | 1.39 | 66.5 + 45.7 | 56.3 + 12.6 | 3.62, 3.12 ms |
| 8 | 7.55 ms | 1.06 | 95.8 + 182.9 | 69.8 + 20.6 | 2.61, 2.05 ms |

- **Alone, a split is cheap.** Eight shares of musl cost 173.6 M cycles one after another against the batch's 140.5 M:
  3.5 M user cycles more an engine (its own preambles and headers) and 1.2 M kernel cycles. The longest share takes
  5.11 ms, which would be 4.95 times.
- **Together, the kernel's cycles are 5.9 times the same shares' alone** (216.4 M against 36.8 M; 8.9 times on Lua)
  and user's 1.33 times. The eight take 11.18 ms: no better than four.
- Round-robin shares cost more user cycles than contiguous ones (228.1 M against 181.3 M at eight): neighbours in
  musl's list share preambles.

**Where the kernel's cycles go** (`par3.txt`, `par/prof/`: `perf record -e cycles -c 200003 -g` following the children,
and `/proc/vmstat` around ten repetitions; no compaction, no huge-page fallback, no reclaim in any row):

| | kernel's share of all cycles | `clear_page_erms` | huge pages faulted a repetition | cycles a huge page |
| --- | ---: | ---: | ---: | ---: |
| musl, one process | 20.4% | 2.37% | 14 | 0.24 M |
| musl, 8 together | 54.3% | 38.77% | 69 | 2.23 M |
| Lua, one process | 10.8% | 2.50% | 8 | 0.14 M |
| Lua, 8 together | 66.3% | 53.48% | 57 | 2.62 M |

The cycles a huge page are the first tables' totals times the share, over the pages. Of musl's 38.77%, 38.33 are under
`vma_alloc_anon_folio_pmd`, a huge page of anonymous memory (`prof/musl.8.clear_page_callers.txt`): first writes from `wf_engine_init_ex` (8.3% of all cycles),
`wf_hdr_pool_ensure_cold` (5.7%), `wf_pre_pool_get_cold` (5.4%) and `wf_hdr_rec_start_cold` (5.4%), and first writes
after a read from `wf_t1s_update_kind` (5.5%) and `wf_populate_t1_l2_from_pool_cold` (5.4%). Eight engines zero
138 MB at once; one engine's 28 MB fits the 32 MiB L3, where section 10 priced a huge page at 0.11 M cycles.

**The same split with the children's huge pages off** (`PARRUN_THP=off`: `PR_SET_THP_DISABLE` before `exec`, so
every page is faulted 4 KiB at a time as it is touched; `par4.txt`):

| musl | elapsed, as the engine maps | huge pages off | kernel cycles | sum of peak RSS | page faults |
| --- | ---: | ---: | ---: | ---: | ---: |
| 1 process | 25.42 ms | 26.89 ms | 28.3 to 31.8 | 32 to 24 MB | 690 to 6,499 |
| 2 | 15.71 ms | 16.04 ms | 36.4 to 39.8 | 50 to 32 MB | 1,044 to 8,910 |
| 4 | 10.84 ms | 9.89 ms | 71.5 to 52.4 | 86 to 44 MB | 1,622 to 13,136 |
| 8 | 11.19 ms | 8.00 ms | 215.1 to 78.2 | 155 to 67 MB | 2,603 to 20,663 |

| Lua | elapsed, as the engine maps | huge pages off | kernel cycles | sum of peak RSS | page faults |
| --- | ---: | ---: | ---: | ---: | ---: |
| 1 process | 8.05 ms | 8.81 ms | 5.0 to 6.9 | 19 to 9 MB | 461 to 2,794 |
| 2 | 5.92 ms | 5.99 ms | 11.4 to 11.4 | 37 to 16 MB | 816 to 4,983 |
| 4 | 5.77 ms | 4.66 ms | 45.4 to 22.4 | 72 to 28 MB | 1,432 to 9,279 |
| 8 | 7.66 ms | 4.50 ms | 182.0 to 47.1 | 127 to 51 MB | 2,448 to 17,052 |

- Eight shares without huge pages take 8.00 ms on musl (3.18 times the one process) and 4.50 ms on Lua (1.79 times).
  Their CPU time is 49.4 ms and 28.3 ms a repetition: 6.2 ms and 3.5 ms a core if the eight finished together.
- One process alone is slower without huge pages on every input: `sqlite3.c` 8.46 to 9.17 ms, `shell.c` 3.23 to 3.81,
  `raddbg_main.c` 34.57 to 38.04, `radbin_main.c` 9.72 to 11.80, `lnk.c` 12.26 to 14.58, musl 25.42 to 26.89, Lua
  8.05 to 8.81. The engine's layout is right for one engine and wrong for eight that start together.

**What an engine has resident after its last unit** (`smaps.txt`: the last object's name is a FIFO, the compiler
blocks opening it and `/proc/PID/smaps` is read there; kB, mappings in address order):

| mapping, kB | Lua, first 5 units: as mapped | huge pages off | musl, first 167 units: as mapped | huge pages off |
| --- | ---: | ---: | ---: | ---: |
| 4,096 | 4,096 | 776 | 4,096 | 844 |
| 262,316 | 2,048 | 24 | 2,048 | 480 |
| 2,048 | 2,048 | 780 | 2,048 | 1,012 |
| 2,048 | 2,048 | 452 | 2,048 | 380 |
| 2,048 | 2,048 | 1,884 | 2,048 | 1,896 |
| 65,536 | 2,048 | 1,044 | 2,048 | 732 |
| 5,120 | | | 2,056 | at most 60 |
| all mappings | 16,264 | 6,888 | 19,060 | 8,036 |

An engine with 5 units of Lua or 167 of musl has 14.3 MB or 16.4 MB zeroed in 7 or 8 huge pages and touches 5.0 MB
or 5.3 MB of them. With all 1,336 units the 262,316 kB mapping holds 14.3 MB as mapped and 13.8 MB touched, and the
process 32.6 MB against 24.3 MB. `int x;` alone leaves 0.76 MB resident either way.

The one-unit inputs the same way (`smaps1.txt`), for the price list of section 10: `sqlite3.c` has 12.3 MB zeroed in
6 huge pages and touches 8.0 MB of them, no mapping under 47% (968 kB of 2,048); `raddbg_main.c` has 61.4 MB in 30
and touches 47.6 MB, no mapping under 61%. Every one of those huge pages is past the 460 kB at which it pays for
itself in one process. On the batches the pages under it are the one of the 262,316 kB mapping early in a batch (24
to 480 kB) and the one of the 5,120 kB mapping (at most 60 kB): two huge pages, about 0.3 M cycles a batch.

## Files

- `provenance.txt`: host, compiler, huge-page settings, binaries' SHA-256, hot symbols, corpus hashes, the segment
  dumps' SHA-256 (the dumps hold corpus text and are not kept; `skip/skip_run.sh` makes them again).
- `stages/`, `profiles/`, `cold/`, `pipe/`, `hdr-cache/`, `pair-recount/`, `skip/`, `per-unit/`, `zero/`, `par/`: the
  receipts named above. `par/parrun.c` is the launcher as its last run used it; `par2_run.sh` and `par3_run.sh` ran it
  before it had the `PARRUN_THP` switch.
- `scripts/`: every script as it ran. `lock.sh` takes the lock for one command; nothing here holds it around a
  series.
