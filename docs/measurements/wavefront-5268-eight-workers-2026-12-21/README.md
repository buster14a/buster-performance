# Eight simultaneous `sqlite3.c` compiles on the 9700X: what stands between today and 7.5× (buster#5268, #4961)

The all-core record of 12 November (`../all-core-rerun-2536-2026-11-12`) measured eight simultaneous compiles of
`sqlite3.c` at 3.95 times one worker's throughput. That was the compile path deleted in buster#5156. This record
measures the wavefront engine the same way, splits what eight workers cost into cache contention, memory traffic, page
faults, duplicated work and synchronization, and derives the design that follows from the measured terms.

**Result.**

- **Today, a process a compile:** 4.98× one worker (5,394 MB/s against 1,083). In cycles a compile the eight cost
  1.46× one worker's (69.35 M against 47.55 M); the rest is the clock, 5.12 GHz against 5.55.
- **One warm engine a worker:** 5.84× (56.41 M cycles against 45.90 M). With one `madvise` added to the warm
  reset, measured here as a same-executable A/B: **6.08×, 6.84× in cycles** (53.41 M against 45.64 M), 7,014 MB/s.
- **The clock caps the time ratio at about 7.1×.** At eight workers the package draws 86 to 88 W in every form
  measured (37 to 41 W at one, 75 to 80 W at four) and the cores run at 4.92 to 5.15 GHz against 5.55 GHz alone.
  Eight workers with no slowdown in cycles at all would read 8 × 4.94 / 5.55 = 7.1×.
- **7.5× is reachable in cycles, not in time, on this host as it is set.** In cycles it needs at most 3.04 M more
  a compile at eight than alone (4.5 cycles a token); the measured excess is 7.77 M after the `madvise`, and section 5
  lists it by stage with what each stage must come down to. In time that is 6.7× at this package power.
- **Memory bandwidth is no longer the limit.** The old path moved 1,387 MB a compile (146 bytes a source byte) and
  ran the memory bus at 50%. This engine moves 19 to 51 MB (2.0 to 5.4 bytes a source byte) at 14 to 27 GB/s, 16% to
  31% of the bus, against a ceiling re-measured here at 57.1 GB/s. What costs is which lines stay in the caches.

## Setup

- **Engine:** buster `main` at `611c17495aafbdc0ec5219985fb8a48e609147db`, unchanged. `buster-wf-cc` (static, the
  product's link line) for a process a compile; `buster-wf --bench-warm` for one engine reused (`-O3 -g`, dynamic;
  it reads the source and writes the object every compile and times its own stages). Built on the host with the
  9700X job's clang 23.1.4 (`scripts/setup.sh`, hashes in `host/SHA256SUMS.host`).
- **Input:** `sqlite3.c` 3.53.2 from the pinned corpus, 9,507,037 bytes, 671,739 tokens, `-O0 -c
  -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION`. Objects to `/dev/shm`. The 663 objects hashed at the ends of
  rounds (`raw/*/r*/objects.txt`) all have SHA-256 `9bd44bc7…e38141`, the A/B's included.
- **Host:** the 9700X (`benchpress`, Linux 6.18.50-2-lts), transparent huge pages `always`, 15 of 16 CPUs online,
  CPU 2 on `performance` and the others on `powersave` (`host/env.txt`). Every build and run in its own hold of the
  shared lock (`scripts/lock.sh`, `scripts/queue.sh`); `raw/*/r*/hold.txt` lists the busiest processes before and after.
- **Runner:** `allcore` of the all-core record (`scripts/tools/allcore.c`, same SHA-256 `03bc0268…`): workers pinned
  to CPUs 0 to 7 (1 worker: CPU 2; a second single on CPU 5 as `w1b`), started together, counters per run.
  A cohort of processes runs 40 compiles a worker and the interior ones are reduced; a warm cohort runs one process a
  worker with 300 compiles. Memory traffic from the memory controller's counters net of an idle interval, power from
  `energy-pkg`, frequency from APERF/MPERF.
- **Labels:** `c` a process a compile, `m` warm engine, `n` warm engine with the object to `/dev/null`; `p…` each
  worker on its own copy of the file (`pc`, `pm`, `pn`); `thp` as the host is set, `nothp` under
  `PR_SET_THP_DISABLE`; `w1`, `w2`, `w4`, `w8` workers. Three rounds of the basic counters each (four for the A/B),
  one round of each other counter set.

Every figure below is a compile's, a median over workers and rounds. `tables/summary.md` has all tables
(`scripts/summary.py tables`), `tables/*.tsv` their sources (`scripts/reduce.py raw tables`).

## 1. Where the 3.95× came from

From the old record's own figures (buster `4c8c3c9c`), one worker to eight, a compile:

| | one worker | eight | |
| --- | ---: | ---: | --- |
| time | 124.99 ms | 259.00 ms | |
| user + kernel cycles | 601.5 + 85.0 M | 1,074.4 + 275.6 M | 1.97× |
| clock | 5.55 GHz | 5.28 GHz | 0.951 |
| instructions | 1,348.90 M | 1,348.96 M | no duplicated work |
| memory traffic | 1,387 MB | 1,387 MB | 42.0 GB/s at eight, 50% of the bus |

The 663.5 M more cycles a compile at eight, split with that record's counters:

| cost | M cycles | of one worker's 686.5 M | from |
| --- | ---: | ---: | --- |
| cache contention: more loads leave the caches | 264 | 38% | user cycles at equal page size 658.7 → 1,074.4; loads served from memory 1.43 M → 3.01 M |
| memory traffic: each such load waits longer | 152 | 22% | latency of a load from memory 116 ns → 150 ns over 668.2 M stalled cycles |
| page policy: eight took 4 KiB pages, one took huge pages | 129 | 19% | 57 M user and 72 M kernel between the two page sizes at one worker |
| page faults and their locks, at equal page size | 119 | 17% | kernel 156.6 → 275.6 M: `_raw_spin_lock` 56 M, `do_anonymous_page` 53 M, `lock_vma_under_rcu` 33 M |
| duplicated work | 0 | | instructions equal |
| synchronization in the compiler | 0 | | separate processes; the kernel's locks are in the row above |

The bus alone capped that path near 5.2× (55.3 GB/s over 146 bytes a source byte is 379 MB/s against 73.2).

## 2. Today

| form | workers | ms | user + kernel M cycles | GHz | faults | MB/s | memory read + write MB | bus | W | time ratio | cycle ratio |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| process a compile (`c.thp`) | 1 | 8.776 | 44.85 + 2.70 | 5.548 | 363 | 1,083 | 6.3 + 0.9 | 1% | 37.6 | | |
| | 2 | 9.502 | 46.21 + 4.85 | 5.516 | 468 | 2,001 | 14.4 + 6.2 | 5% | 52.9 | 1.85 | 1.86 |
| | 4 | 10.886 | 48.76 + 9.08 | 5.491 | 412 | 3,494 | 20.3 + 13.6 | 14% | 75.2 | 3.22 | 3.29 |
| | 8 | 14.095 | 51.26 + 18.09 | 5.120 | 414 | 5,394 | 22.2 + 17.1 | 26% | 87.5 | **4.98** | 5.49 |
| the same, no huge pages (`c.nothp`) | 1 | 9.454 | 46.19 + 4.84 | 5.548 | 2,485 | 1,005 | 6.6 + 0.6 | 1% | 38.2 | | |
| | 8 | 12.669 | 50.56 + 8.88 | 5.014 | 2,534 | 6,007 | 15.9 + 9.6 | 18% | 86.6 | 5.97 | 6.87 |
| warm engine (`m.thp`) | 1 | 8.283 | 44.66 + 1.24 | 5.547 | 149 | 1,148 | 4.3 + 0.2 | 1% | 39.2 | | |
| | 2 | 8.464 | 45.17 + 1.42 | 5.504 | 149 | 2,247 | 6.5 + 1.5 | 2% | 54.3 | 1.96 | 1.97 |
| | 4 | 9.212 | 46.71 + 3.43 | 5.445 | 172 | 4,128 | 11.9 + 5.4 | 9% | 80.5 | 3.60 | 3.66 |
| | 8 | 11.338 | 50.06 + 6.35 | 4.963 | 173 | 6,708 | 14.9 + 9.1 | 20% | 87.6 | **5.84** | 6.51 |
| warm, no huge pages (`m.nothp`) | 8 | 10.877 | 49.43 + 4.25 | 4.939 | 209 | 6,993 | 12.2 + 6.4 | 16% | 87.8 | 6.11 | 6.86 |
| warm, object to `/dev/null` (`n.thp`) | 8 | 10.739 | 49.21 + 3.90 | 4.945 | 165 | 7,082 | 12.1 + 7.0 | 17% | 87.8 | 6.14 | 6.89 |
| process, own copy of the file (`pc.thp`) | 8 | 14.945 | 54.87 + 19.51 | 5.152 | 371 | 5,087 | 32.8 + 18.1 | 31% | 87.5 | 4.71 | 5.12 |
| warm, own copy (`pm.thp`) | 8 | 11.545 | 53.10 + 4.43 | 4.978 | 149 | 6,591 | 25.0 + 10.4 | 29% | 87.7 | 5.75 | 6.39 |

- Each ratio is against the same form's single worker. Against today's product alone (`c.thp.w1`), `c.nothp.w8` is 5.55×.
- **The time ratio is the cycle ratio times the clock ratio**, with a third factor for time outside the compile that is
  1.016 for processes and 1.00 for warm engines (`tables/summary.md`, "What the time ratio is made of").
- **User instructions are 102.296 M at every worker count**, retired ops 95.2 to 95.7 M, mispredicts 641 to 649 K.
  The slowdown is stalls: `8 × user cycles = dispatched + frontend-stalled + backend-stalled slots` holds to 0.1% in
  every cohort, and of the warm engine's 5.6 M more user cycles at eight, 4.7 M are backend-stalled slots, 0.7 M
  frontend-stalled and 0.15 M more dispatched ops.
- **An empty unit** (`int x;`) costs 0.21 M cycles and 0.08 ms as a process, 0.22 M and 0.09 ms at eight: the
  process itself is not the cost, its memory is.

## 3. The five costs, separately

M cycles a compile, eight workers minus one, by form:

| cost | process a compile, huge pages | process, no huge pages | warm engine | warm, range marked (section 4.2) | warm, own copy |
| --- | ---: | ---: | ---: | ---: | ---: |
| **cache contention:** user cycles, same instructions | +6.41 | +4.37 | +5.40 | +4.77 | +8.36 |
| **page faults:** clearing fresh pages at memory speed | +11.14 | +0.45 | +2.2 | 0 | in the next row |
| **page faults:** the kernel's other mapping work | +4.05 | +1.89 | +2.9 | +3.00 | +3.19 |
| **synchronization:** kernel lock functions | +0.20 | +1.69 | under 0.14 | under 0.14 | |
| all | +21.80 | +8.41 | +10.51 | +7.77 | +11.55 |

- **Cache contention.** Loads that an engine alone finds in L2 or L3 come from memory at eight: L1 demand fills from
  memory go from 0.2 K to 27.0 K a compile (warm), L2 fills from memory from 2.8 K to 139.9 K, cycles with a load
  pending from 8.77 M to 13.15 M. With a copy of the file a worker the source no longer lies once in L3: 43.6 K
  demand fills from memory, 313.7 K L2 fills, +8.36 M. Four workers already lose 2.05 M, two 0.51 M.
- **Memory traffic.** 7.2 MB a compile alone becomes 39.3 MB at eight for processes with huge pages (4.1 bytes a
  source byte, 22.1 GB/s, 26% of the bus), 25.4 MB without them, 24.0 MB for warm engines, 19.1 MB with the object
  to `/dev/null`, 35.4 MB with a copy of the file a worker (11.4 MB over one shared file; the file is 9.5 MB). The ceiling
  re-measured here is 57.1 GB/s read and 27.0 + 26.8 GB/s written and read back (`tables/ceiling.tsv`). The price
  of the traffic is latency, not rate: a load served from memory waits a median 655 cycles at eight (132 ns; 570
  cycles with own copies) against 447 to 532 alone (a handful of samples here; 467 in
  `../wavefront-4961-m0-table-census-2026-12-21`). If stalls scaled with it, 27% of the warm engine's cache
  contention, about 1.4 M of the 5.4 M, is that longer wait and the rest is more loads leaving the caches.
- **Page faults.** A process maps and clears its own memory: 363 faults and 6 huge pages, 12 MB cleared. Alone that
  is 0.55 M cycles in `clear_page_erms`; at eight, with 96 MB cleared a round against 32 MB of L3, 11.7 M (16.85% of
  all cycles, `raw/kprof/c.thp.w8.symbols.txt`). The fault count does not change; the clearing leaves the cache.
  Without huge pages it is 2,485 faults and the cost moves to the fault path and its locks.
- **Duplicated work.** None in instructions. What repeats is a process's start and end: a process a compile costs
  1.65 M cycles more than a warm engine alone (47.55 against 45.90) and 12.94 M more at eight (69.35 against 56.41);
  5.01 M and 5.76 M without huge pages.
- **Synchronization.** The workers share no lock of their own. In the kernel: `_raw_spin_lock`,
  `native_queued_spin_lock_slowpath`, `_raw_spin_trylock`, `lock_vma_under_rcu` and `down_read_trylock` are 3.40% of
  cycles alone and 5.77% at eight for processes without huge pages (1.74 M → 3.43 M; the contended slow path alone
  1.17 M), 0.34% → 0.52% with huge pages, and no spin-lock or mapping-lock function reaches the profiles' 0.25% line for warm engines. Time outside the
  counted compile (start, exit, reaping) is 0.20 ms alone and 0.52 ms at eight (0.24 and 0.80 without huge pages).
- **The clock**, outside the five: 5.548 → 5.120 GHz for processes (0.923), 5.547 → 4.963 for warm engines (0.895).

## 4. Findings behind the table

### 4.1 The package power limit sets the clock

| workers | W (idle 19.5) | GHz |
| ---: | ---: | ---: |
| 1 | 37.6 to 41.0 | 5.50 to 5.55 |
| 2 | 52.5 to 54.3 | 5.50 to 5.52 |
| 4 | 75.2 to 80.5 | 5.45 to 5.49 |
| 8 | 86.1 to 87.8 | 4.92 to 5.15 |

- Eight workers sit at one power in every form, and the forms that stall less run slower: 5.12 to 5.15 GHz for
  processes with huge pages (26% of their cycles in the kernel), 4.92 to 4.98 for warm engines.
- From the four- and eight-worker points a core draws 15.3 W at 5.445 GHz and 8.5 W at 4.963, a sixth power of the
  clock. Eight cores at 5.20 GHz, which a 7.5× time ratio needs with no slowdown in cycles, would be about 111 W;
  at four workers' 5.45 GHz about 141 W. This is a two-point fit, and the limit itself is a setting of the owner's.

### 4.2 A warm reset drops the source range's page policy: 2.5 M cycles a compile at eight

- `wf_unmap_source` maps the range of a mapped source anonymous again with `mmap(MAP_FIXED)`. A new mapping does not
  keep `MADV_NOHUGEPAGE`, which the engine set on the source arena when it made it.
- The next unit's first `read` of 64 KiB (`wf_read_source_into_slab`) then faults a 2 MiB huge page, cleared by the
  kernel, which the file mapping of a source of 64 KiB or more replaces at once.
- The call chain: `clear_page_erms` 1.76%, 3.88% and 4.13% of all cycles in three warm profiles at eight, under
  `do_huge_pmd_anonymous_page ← _copy_to_iter ← filemap_read ← ksys_read ← wf_read_source_into_slab`; 0.05% with huge
  pages off (`raw/kcall/*.clear-page-callers.txt`).
- **A/B**, one executable, the range marked `MADV_NOHUGEPAGE` again when `BUSTER_WF_AB_NOHUGE` is set
  (`host/ab.diff`, `scripts/ab.sh`, four rounds):

| | workers | ms | user + kernel M cycles | read stage ms | MB/s | time ratio | cycle ratio |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| as `main` (`a`) | 1 | 8.251 | 44.44 + 1.25 | 0.175 | 1,152 | | |
| marked again (`b`) | 1 | 8.237 | 44.46 + 1.18 | 0.163 | 1,154 | | |
| as `main` | 8 | 11.250 | 49.55 + 6.38 | 0.781 | 6,761 | 5.87 | 6.54 |
| marked again | 8 | 10.844 | 49.23 + 4.18 | 0.358 | 7,014 | 6.08 | 6.84 |

- At eight: −2.52 M cycles (−4.5%), −0.41 ms, +3.7% throughput, each of four rounds (6,972 to 7,056 MB/s against
  6,723 to 6,810); alone −0.05 M. A process a compile is not affected: its first read lands in the marked arena.

### 4.3 The warm engine's excess by stage, after 4.2

Stage times of the `b` arm times its clock (5.547 GHz alone, 4.924 at eight), M cycles a compile:

| stage | alone | eight | more | |
| --- | ---: | ---: | ---: | --- |
| read | 0.90 | 1.76 | +0.86 | mapping and unmapping 2,321 file pages: the kernel's per-page loads leave the cache |
| lex | 9.44 | 10.56 | +1.12 | source text arriving from memory; +2.0 with own copies |
| intern | 3.51 | 4.63 | +1.12 | +32%: the identifier sets |
| preprocess | 5.13 | 5.73 | +0.60 | second reads of source text, the macro store |
| structure | 0.90 | 0.94 | +0.04 | |
| lower and encode | 25.07 | 25.75 | +0.68 | +2.7% on 55% of the compile |
| object | 0.53 | 3.12 | +2.58 | `write` of 1.9 MB that has left the cache, into `/dev/shm` |
| outside the stages | 0.16 | 0.92 | +0.77 | the reset between units |
| all | 45.64 | 53.41 | +7.77 | |

### 4.4 Which loads come from memory at eight

IBS op sampling, 600 compiles a worker, loads of the driver's processes, kernel included (`scripts/ibs.sh`,
`raw/ibs/*.levels.txt`); thousands a compile, latency in cycles:

| cohort | from L3 | median | from memory | p10 | median | p90 |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| warm, alone (`m.thp.w1`) | 213.2 | 47 | 1.5 | 447 | 498 | 532 |
| warm, eight (`m.thp.w8`) | 215.4 | 54 | 53.7 | 273 | 655 | 4,116 |
| warm, own copy, alone (`pm.thp.w1`) | 214.1 | 47 | 0.5 | | 400 | |
| warm, own copy, eight (`pm.thp.w8`) | 121.2 | 48 | 119.8 | 186 | 570 | 4,150 |

- **One file for all eight:** `copy_folio_from_iter_atomic` 8.5 K (the object's `write`), `wf_intern_batch_t1_2w`
  7.4 K, `wf_intern_batch_t1l` 3.6 K, `wf_engine_reset_warm` 3.3 K, `wf_build_elf` 2.7 K, `wf_lex_tile_core` 2.1 K.
- **A copy a worker:** `wf_lex_tile_core` 18.0 K, `wf_intern_batch_t1_2w` 13.7 K, `unmap_page_range` 12.1 K,
  `folio_mark_accessed` 9.3 K, `copy_folio_from_iter_atomic` 6.1 K, `wf_build_elf` 4.1 K, `wf_intern_batch_t1l` 3.9 K.
- IBS marks more loads as served from memory than the fill counters count (53.7 K, the kernel's loads included, against 27.0 K demand
  fills in user code), as the table census found; 31% to 39% of them took over 1,000 cycles, a fault or a
  walk under the load. `wf_intern_batch_t1_2w`'s loads from L3 average about 3,000 cycles at one worker and at eight;
  this record does not explain that.

### 4.5 Smaller tiles do not help

`--tile-target` 8,192, 16,384, 24,576 and 100,352 tokens against the default, warm engines on own copies, object to
`/dev/null`, at eight: 11.270, 11.308, 11.295 and 11.022 ms against 11.167 (`pn.thp.w8`); alone 8.368, 8.326, 8.320
and 8.210 against 8.268. The largest window is the fastest at both counts. The token window is not what leaves the
cache.

## 5. The design

**Budget.** A cycle ratio of 7.5 allows 1.0667 times one worker's cycles: 48.68 M a compile at eight against 45.64 M
alone, 3.04 M more, 4.5 cycles a token on 67.9. Alone the engine is 153.2 instructions and 0.954 mispredicts a token
(24 to 33 of its 66.5 user cycles a token at 25.6 to 35 cycles a mispredict), IPC 2.30; none of that changes at eight.

| step | cycles a compile at eight | cycle ratio | time ratio at 88 W | |
| --- | ---: | ---: | ---: | --- |
| today: a process a compile | 69.35 M | 5.49 | 4.98 | measured |
| 1. eight worker processes, one engine each, reused | 55.93 to 56.41 M | 6.51 to 6.54 | 5.84 to 5.87 | measured with `--bench-warm` |
| 2. the source range keeps its page policy | 53.41 M | 6.84 | 6.08 | measured, 4.2 |
| 3. the object leaves while it is in L2 | 50.3 to 51.3 M | 7.1 to 7.3 | 6.3 to 6.5 | bound: `/dev/null` saves 3.30 M at eight, 0.18 M alone |
| 4. lookups and streams scheduled for memory latency, sets that fit L2, no second reads, no clearing pass | 48.7 M | 7.5 | 6.7 | not measured: the gates below |

1. **Worker processes, not threads, one a physical core.** A parent starts once and forks eight workers pinned to
   CPUs 0 to 7; each takes units from one shared counter in runs (buster#5268). Threads share one address space, and
   every unit maps and unmaps its source: the old record measured 776 M cycles a pass of shootdown interrupts for
   lanes against 15 M for processes. The second hardware threads stay idle (buster#5259).
2. **One engine a worker for the whole build**, reset between units, its memory mapped and cleared once. This is
   what removes page clearing (11.1 M), the per-process start (1.65 M alone) and most kernel locks. The reset must
   keep each range's page policy (4.2).
3. **The object leaves while it is in L2.** Today 1.9 MB is built in the engine's memory, has left the cache when
   `write` copies it, and costs 2.58 M more at eight than alone. Either sections go to the file in chunks of at most
   256 KiB as they close, or straight into the destination's pages through the mapped window the cold path has.
   Gate: the object stage at eight at most 0.5 M over alone.
4. **Everything that looks up is scheduled for memory latency.** The engine's prefetches run a few items ahead,
   which covers L3's 47 cycles. At eight the same line is 570 to 655 cycles away: at 13.3 cycles an identifier the
   interner needs its bucket requested about 50 identifiers ahead, the lexer its text 2 to 4 KiB ahead instead of 1.
   A distance set for memory costs nothing alone. Gates: intern at most 0.35 M over alone (1.12 today), lex 0.5 (1.12).
5. **The sets that are probed at random fit L2 with the windows.** `t1_sets` is 1 MiB for 9,493 identifiers; with
   `t1s_sets` and `t1_long` the name store is 1.4 MiB against an L2 of 1 MiB (the table census). A tag array of a
   few tens of KiB in front, or sets sized by their content, keeps a probe in L1 or L2. Gate: demand fills from
   memory at most 8 K a compile at eight (27.0 K today, 43.6 K with own copies).
6. **Source text is read once.** `wf_pp_count_newlines_avx512` and `wf_pp_spell_lit_value_cold` read source text a
   second time (27.8 K loads from L3 a compile alone, from memory at eight with own copies). What the preprocessor
   needs from a line is produced while the lexer has it in L1. Gate: preprocess at most 0.3 M over alone (0.60).
7. **No clearing pass between units.** `wf_engine_reset_warm` takes 3.3 K loads from memory a compile at eight, and
   0.77 M cycles lie outside the stages. Tables carry a generation instead of being cleared. Gate: 0.3 M.
8. **What is read-only is shared.** Eight engines on one file lose 5.40 M user cycles at eight; on eight copies of it,
   8.36 M. Text and tables that every worker reads (headers, the baked tables) are mapped once by the parent, so they
   lie once in L3.

**The gates of steps 3 and 4**, M cycles a compile at eight over alone, on this record's cohorts:

| stage | today (4.3) | gate |
| --- | ---: | ---: |
| object | 2.58 | 0.5 |
| lex | 1.12 | 0.5 |
| intern | 1.12 | 0.35 |
| read | 0.86 | 0.5 |
| lower and encode | 0.68 | 0.5 |
| preprocess | 0.60 | 0.3 |
| reset, outside the stages | 0.77 | 0.3 |
| structure | 0.04 | 0.04 |
| all | 7.77 | 2.99, against a budget of 3.04 |

A change passes its gate on the same cohorts (`scripts/warm.sh`, `scripts/priv.sh`) with the single worker no slower.

**In time.** At this host's package power the steps end at 6.7× and 7,700 MB/s (5,394 today), 7.1× today's single
process. A time ratio of 7.5 needs the clock at eight within 0.94 of the single worker's even with no slowdown in
cycles, which the package power does not allow as set.

**What the measurements rule out:** smaller token windows (4.5); pricing arenas for huge pages a process (the cost
is clearing them every process, which step 2 removes; buster#5267); threads (above).

## 6. Limits

- **One unit, in phase.** Eight workers compile the same 9.5 MB unit from the same instant, as the old record did:
  their lex stages coincide, which a build's do not. buster#5268's musl emulation, small units and many processes, is
  another regime: there the per-unit start dominates.
- **`--bench-warm` is the test driver**, built `-g` and dynamic, with stage timing on (`__vdso_clock_gettime` is
  1.2% to 2.3% of its cycles). Its engine alone is 45.90 M cycles against the product's 47.55 M.
- **Steps 3 and 4 are budgets, not results.** Only steps 1 and 2 were measured; step 3 has a measured bound.
- **Profiles and IBS are single runs** a cohort; counters other than the basic set one round. The alone latency of
  a load from memory rests on a handful of samples.
- **The A/B's two arms are one executable** with an environment switch, so placement is equal; it is not the patch
  as it would be written, which has no switch.
- **The split of the old record** is arithmetic on its published figures, not a new measurement.
- **The power fit** is two points; the package limit was read from `energy-pkg`, not from firmware.
- **The queue logs' `exit 0` lines are not checks** (found 2026-12-21, after this record): `scripts/queue.sh` prints
  the status of the `date` in the same `echo`, always 0, not the command's. The runs' statuses are the `failed`
  columns of `tables/*.tsv` (0 in every cohort) and the `.done` file each script writes only on success (all 30 rounds
  and all 16 profile, IBS and ceiling runs have one).
  [wavefront-5709-warm-reset-page-policy-2026-12-21](../wavefront-5709-warm-reset-page-policy-2026-12-21/README.md)
  has the corrected script and the merged fix measured base against head.

## Files

- `scripts/`: one script a lock hold (`cold.sh`, `warm.sh`, `priv.sh`, `tile.sh`, `empty.sh`, `ceiling.sh`,
  `kprof.sh`, `kcall.sh`, `ibs.sh`, `ab.sh`, `abbuild.sh`), the queues that ran them (`*.q`), `reduce.py`,
  `summary.py`, `tools/allcore.c` and `tools/thpoff.c`.
- `raw/`: every cohort's rows, memory-controller intervals, the warm driver's reports, profiles as text, IBS
  levels, and the hold notes. No samples or binaries are stored.
- `tables/`: the reduced tables and `summary.md`.
- `host/`: `env.txt`, the build logs, queue logs, hashes, the A/B's diff, the commit.

```sh
python3 scripts/reduce.py raw tables
python3 scripts/summary.py tables > tables/summary.md
```
