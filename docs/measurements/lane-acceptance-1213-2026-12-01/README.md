# The lanes' kernel time after #3541, and the huge pages' compaction (2026-12-01)

Evidence for [buster#1213](https://github.com/buster14a/buster/issues/1213): the performance acceptance of
[buster#3541](https://github.com/buster14a/buster/pull/3541) (batched unit discards, first-unit reservations, retained
scratch) on the 9700X, which its own record ([lane-discards-1213-2026-11-24](../lane-discards-1213-2026-11-24/)) lacked,
and what the units' kernel time on eight lanes is now.

## In short

- **#3541 is a gain and changes no output.** Paired with its parent, musl's 1,336 units take 17.8% less wall time on
  one lane (14 of 15 rounds), 8.7% less on two (15/15), 3.4% on four (13/15) and 4.4% on eight (15/15, against an
  A/A spread of 4.2%); the TLB shootdowns on eight lanes fall 17.5% (15/15). Synth's 64 large units, Lua's link and
  sqlite3.c don't move beyond the A/A spread. Peak RSS rises 2% to 12% (Lua's link on one lane: 62.5 → 68.6 MiB), the
  retained scratch. Every object, the Lua executable and the diagnostics are the same bytes as the parent's, on one
  lane and on eight.
- **The units' kernel time on eight lanes is now mostly the arenas' huge pages, not their discards.** With the host's
  memory as it ran today (3.6 to 5.9 GB free, swap full, 49 GB of shared memory), each 8-lane command of main stalled
  56 to 171 times in direct compaction, of which 1 to 3 succeeded, and migrated 17,000 to 47,000 pages; its 2 MB
  faults' clears and compaction were 37% of synth's kernel cycles. Main's eight lanes spend as much time in the kernel
  as in user code (musl: 558 ms system, 651 ms user).
- **Leaving out `MADV_HUGEPAGE` where the host already gives every mapping huge pages removes the compaction.** On the
  9700X (`enabled` `always`, `defrag` `madvise`), the advice's only effect is that a fault may reclaim and compact
  synchronously. An experiment build without it (10 paired rounds) took 12.9% less wall time for musl's units on eight
  lanes, 9.3% for synth and 22.1% for Lua's link (each 10 of 10), with 32% to 44% fewer kernel cycles and 18% to 22%
  lower peak RSS; one to four lanes gain 0.4% to 4.7%. Its loss: sqlite3.c, one large unit on one lane, 1.9% slower
  (0 of 10 rounds faster), the huge pages that direct reclaim found for it.
- **In a third state** (section 5), where a 2 MB fault nearly always failed, the change took 43% off one-lane
  `sqlite3.c` and 6.6% to 30.7% off the one-lane multi-unit commands; keeping the advice for a compile of one source
  (`scripts/followup.patch`) gave that back for `sqlite3.c` (+1.3% against main).
- **The 1.7% was a bug of #3903, not the advice's** (section 6): an arena of tables is carved from the region's lower
  half, which is `VM_NOHUGEPAGE` whole, and without the advice its tables' huge pages were base pages. A watch over the
  stalls won nothing back; carving a thread without a pool's tables from the upper half does (`sqlite3.c` −1.6% in one
  executable, −0.7% between two builds), with no advice and no change to the lanes.
- **The change as proposed** (section 4), which also keeps huge pages for the arenas that the experiment left in
  base pages, against main in 10 paired rounds: 14.7% less wall time for musl's units on eight lanes, 11.6% for synth
  and 26.1% for Lua's link (each 10 of 10), no compaction stall, 2% to 4% lower peak RSS; one to four lanes 0% to
  3.3% less; one-lane `sqlite3.c` 1.7% more.

## Builds and host

- **Source:** buster `2b8c2209e9889cd8d529730936dd94bdb7396187` (`base`, main before #3541: the merge's first parent),
  `e347ec526e0500377f0b329394810da9c879f2e4` (`cand`, #3541's merge), `33996a14e2fe36821bc7cd9e8d9ebb2423eeee87`
  (`main`, today's), and `exp`: main with `scripts/experiment-huge-advice.patch`, which leaves out every
  `MADV_HUGEPAGE` of the anonymous arenas when `BUSTER_EXPERIMENT_HUGE_ADVICE=0` (and changes nothing otherwise).
  Each built `./build.sh --config Release` on the 9700X under the lock (`scripts/build.sh`); `base2` is a copy of
  `base`'s executable, the A/A control.
- **Host:** the 9700X, Linux 6.18.50, transparent huge pages `enabled` `[always]`, `defrag` `[madvise]`. Its memory
  while these ran (`results/vmstat*/host-*.txt`): 63.9 GB, 55 GB used, 49 GB of it shared memory (25 GB in
  `/dev/shm`), 3.6 to 5.9 GB free, the 8 GB of swap full. No other busy process was listed at any hold
  (`results/*/exclusive.txt`).
- **Workloads** (`scripts/round.sh`), on CPU 2 for one lane, CPUs 2–3, 2–5 and 0–7 (the cores' first threads) for two,
  four and eight:
  - `musl`: musl's 1,336 units (the frozen corpus `preprocessor-391e729af658`, the first source of each base name, the
    one-core record's options), one `-c` command;
  - `synth`: 64 units of 200 functions (`test-check-units --generate`, `base`'s), one `-c` command with the frozen
    corpus's headers and predefines, as the 9700X job's `benchmark-check-units`;
  - `lua`: Lua 5.4.8's 33 units but `luac.c` linked, `-std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX -w -o lua … -lm
    -ldl`, as #1203's record;
  - `sqlite`: the frozen corpus's `sqlite3.c` by `-c` on one lane, the control.
- **Rounds** (`scripts/measure.sh`): one hold of the lock a round, a warm-up round first. In each cell (a workload by a
  lane count) every build runs in an order rotated by round and cell, musl once and the others three times (the
  round's value their median). Each run is `perf stat` (user and kernel cycles, user instructions) around
  `scripts/rusage.c` (wall time, user and system time, peak RSS, minor faults, and the TLB shootdown interrupts every
  CPU took while it ran, from `/proc/interrupts`). `scripts/table.py` gives each build's medians and each change
  paired by round; `scripts/pair2.py` and `scripts/summary.py` compare with the geometric mean of the two copies of
  the base in the same round, and give the A/A pair's own spread.

## 1. #3541 against its parent (15 rounds, `results/rounds`)

Medians, and the change paired by round against the A/A pair (`results/summary-3541.md`; all fields in
`results/tables.md`, the A/A spreads in `results/pair-cand.md`):

| command, lanes | wall ms | system ms | kernel M cycles | TLB IPIs | peak RSS MiB |
| --- | --- | --- | --- | --- | --- |
| musl, 1 | 764.0 → 625.7 (−17.8%, 14/15) | 295.3 → 169.4 (−42.1%, 14/15) | 1,585 → 861 (−43.7%, 14/15) | 615 → 355 | 128.4 → 134.6 (+5.9%) |
| musl, 2 | 375.1 → 343.8 (−8.7%, 15/15) | 250.5 → 178.5 (−28.9%, 13/15) | 1,344 → 1,017 (−24.0%, 15/15) | 29,250 → 22,141 (−25.0%, 15/15) | 147.9 → 154.0 (+5.1%) |
| musl, 4 | 226.5 → 217.1 (−3.4%, 13/15) | 294.2 → 276.0 (−8.5%, 11/15) | 1,781 → 1,606 (−8.6%, 12/15) | 96,399 → 74,374 (−21.5%, 15/15) | 182.5 → 188.6 (+3.9%) |
| musl, 8 | 182.4 → 169.2 (−4.4%, 15/15) | 609.1 → 576.4 (−1.5%, 9/15) | 3,534 → 3,182 (−7.2%, 11/15) | 273,300 → 227,673 (−17.5%, 15/15) | 235.3 → 238.4 (+1.7%) |
| synth, 1 | 194.8 → 195.1 (+0.1%, 6/15) | 26.8 → 30.3 | 162.3 → 162.3 (+0.5%) | — | 72.0 → 73.8 (+4.7%) |
| synth, 8 | 90.3 → 89.8 (−0.5%, 9/15) | 325.1 → 354.6 (+2.7%, 6/15) | 1,847 → 1,967 (+3.3%, 5/15) | 93,051 → 92,056 (+0.6%) | 175.9 → 177.8 (+1.9%) |
| lua, 1 | 87.6 → 86.9 (−0.4%, 10/15) | 36.3 → 36.2 | 199.7 → 198.2 (−1.1%) | — | 62.5 → 68.6 (+12.0%) |
| lua, 8 | 70.7 → 67.2 (−0.0%, 8/15) | 337.5 → 324.5 (+0.8%) | 1,786 → 1,823 (+0.9%) | 65,771 → 67,315 (+2.4%) | 148.1 → 150.3 (+1.8%) |
| sqlite, 1 | 236.0 → 237.5 (−0.2%, 9/15) | 136.1 → 133.8 | 713.0 → 720.4 (−0.7%) | — | 184.7 → 184.8 (+0.3%) |

The two-lane and four-lane rows of synth and Lua are within their A/A spreads too (`results/summary-3541.md`).
User instructions are the parent's to 0.1% in every cell. The A/A pair's own spread, by cell, is 0.3% to 9.4% for wall
time and 2.6% to 17.1% for kernel cycles; on eight lanes the kernel cycles' is 4.3% to 12.5%, so #3541's eight-lane gain
is its wall time and its shootdowns, both lower in 15 of 15 rounds, not its kernel cycles alone.

**System calls** (`results/census`, `strace -f -c` of one run each; strace's times are inflated and not used): musl's
command on one lane makes 19,269 `madvise` calls on the parent and 10,360 `madvise` and 1,824 `process_madvise` with
#3541; on eight lanes 17,086 against 8,259 and 1,825. Synth's on eight lanes 973 against 659 and 128; Lua's link 663
against 497 and 66. Of main's remaining `madvise` calls on one lane (`results/advice`, musl's), 5,472 discard up to
64 MB, 2,793 up to 2 MB, 1,821 up to 4 GB and 251 more (ranges past the batch's 2 GB cap, the preprocessor's tables
among them): 7.7 a unit, against the parent's 14.4.

**Outputs** (`results/census`, manifests and diagnostics' digests): every object of musl's 1,336 and synth's 64, the
Lua executable and the diagnostics are the same bytes for `base`, `base2` and `cand`, by one lane and by eight, and
`cand`'s by one lane the same as by eight. `main` differs from them in 309 of musl's objects and its diagnostics, by
the later changes in between, and is the same by one lane and by eight.

## 2. What eight lanes' kernel time is now

Main's 8-lane commands spend as much in the kernel as in user code: musl 557.7 ms system against 651.2 ms user, synth
333.3 against 298.8, Lua's link 326.9 against 99.9 (`results/tables.md`, the first series). That is more than #3541's
own run of synth on the 9700X a week before (131.9 ms system on eight lanes), on the same code.

- **Profiles** (`scripts/profile.sh`, `results/profile`, one `perf record -e cycles` of each build's musl command and of
  five of synth's on eight lanes; `scripts/families.py` with `scripts/kernel-families.tsv`, the all-core record's
  kernel families): besides the TLB flushes (`smp_call_function_many_cond`, 446 M cycles of main's musl command), the
  largest kernel functions are compaction's: `set_pfnblock_bit`, `isolate_migratepages_block`,
  `isolate_freepages_block`, `__reset_isolation_pfn` and `copy_mc_enhanced_fast_string` (a migrated page's copy), which
  the all-core record's families leave as "other kernel" (1,682 M cycles of main's musl command, 4,448 M of synth's
  five). These single profiles moved with the host's memory from one to the next, so they rank the costs; they don't
  compare the builds.
- **Call chains** (`scripts/stacks.sh`, `scripts/chains.py`, `results/stacks`, kernel cycles with `-g`): in synth's
  command on eight lanes, the anonymous 2 MB fault (`vma_alloc_anon_folio_pmd`) is 37.4% of the kernel's cycles:
  27.9% in clearing the page and 9.5% in compaction under it. Of the other callers only a copy-on-write fault (`do_wp_page`, 0.1 M cycles) reached compaction.
- **The kernel's counters** (`scripts/vmstat.sh`, `results/vmstat3`, `/proc/vmstat` before and after each run, means of
  three; the whole host's, under the lock):

| command | build | direct compaction stalls (succeeded) | pages migrated | 2 MB faults (fell back) |
| --- | --- | ---: | ---: | ---: |
| musl, 8 lanes | main's code | 171 (1) | 47,031 | 131 (50) |
| musl, 8 lanes | without the advice | 0 | 0 | 116 (5) |
| synth, 8 lanes | main's code | 72 (3) | 17,511 | 130 (18) |
| synth, 8 lanes | without the advice | 0 | 0 | 98 (1) |
| Lua's link, 8 lanes | main's code | 56 (3) | 18,325 | 143 (12) |
| Lua's link, 8 lanes | without the advice | 0 | 0 | 102 (0) |
| sqlite3.c, 1 lane | main's code | 2 (0) | 0 | 135 (0) |
| sqlite3.c, 1 lane | without the advice | 0 | 0 | 113 (11) |

An earlier reading, with 3.6 GB free (`results/vmstat`), had main's musl command stall 469 times (5 succeeded) and its
`sqlite3.c` 275 times; with huge pages off for the process (`BUSTER_HUGE_PAGES=0`) every command stalled none. With
only the executable's own huge pages off (`BUSTER_EXECUTABLE_HUGE_PAGES=0`, `results/vmstat2`) the arenas' stalls
remained.

**Why the advice is what compacts.** With `defrag` `madvise`, the kernel allocates a 2 MB page for a fault in a
mapping advised `MADV_HUGEPAGE` with direct reclaim and compaction (`GFP_TRANSHUGE`), and for one not advised, where
`enabled` is `always`, only if a free 2 MB block is at hand (`GFP_TRANSHUGE_LIGHT`). The arenas advise their huge
part, and since #2873 the whole 8 TiB region they're carved from, once. So each lane's fault of a 2 MB page, in every
unit (a unit's arenas give their huge pages back for the next unit's), may stop to compact the host's memory, nearly
always in vain here, and every page it migrates is a TLB shootdown to the lanes. Where free 2 MB blocks are plentiful
the two allocations succeed alike.

## 3. Without the advice (10 rounds, `results/advice-ab`)

`exp` with the advice (`exp-adv`, and its A/A copy `exp-adv2`), without it (`exp-noadv`) and with huge pages off for
the process (`exp-nothp`, `BUSTER_HUGE_PAGES=0`), one executable, so the code's layout is the same in all four
(`results/summary-noadv.md`, `results/summary-nothp.md`, `results/advice-ab-tables.md`):

| command, lanes | wall ms: advised → not advised | kernel M cycles | peak RSS MiB | wall ms, huge pages off |
| --- | --- | --- | --- | --- |
| musl, 1 | 566.7 → 562.5 (−0.4%, 8/10) | 539 → 530 (−1.6%) | 194.1 → 168.7 (−13.1%) | 577.8 |
| musl, 2 | 309.4 → 307.0 (−0.8%, 10/10) | 678 → 660 (−2.5%) | 239.7 → 198.8 (−17.1%) | 318.1 |
| musl, 4 | 180.7 → 176.6 (−2.5%, 10/10) | 930 → 870 (−7.6%) | 326.6 → 254.5 (−22.1%) | 182.4 |
| musl, 8 | 137.3 → 121.6 (−12.9%, 10/10) | 1,886 → 1,315 (−32.8%) | 426.0 → 346.8 (−18.4%) | 121.5 |
| synth, 1 | 189.5 → 188.4 (−0.4%, 9/10) | 89.1 → 87.0 (−2.2%) | 101.3 → 90.0 (−11.2%) | 190.8 |
| synth, 8 | 62.8 → 58.2 (−9.3%, 10/10) | 862 → 621 (−32.5%) | 376.5 → 307.2 (−18.5%) | 54.0 |
| lua, 1 | 60.4 → 59.9 (−0.7%, 10/10) | 54.6 → 52.4 (−4.0%) | 106.3 → 94.7 (−10.9%) | 61.3 |
| lua, 4 | 28.6 → 27.1 (−4.7%, 10/10) | 170 → 144 (−14.5%) | 233.6 → 187.0 (−20.3%) | 26.8 |
| lua, 8 | 32.4 → 24.9 (−22.1%, 10/10) | 613 → 329 (−44.2%) | 346.1 → 270.8 (−22.3%) | 22.7 |
| sqlite, 1 | 113.3 → 115.6 (+1.9%, 0/10) | 80.2 → 83.7 (+4.4%) | 247.3 → 241.7 (−2.3%) | 131.4 |

The A/A pair's wall-time spread is 0.1% to 6.2% by cell (`results/pair-noadv.md`). User instructions are the same to
0.1%. Huge pages off altogether does as well on eight lanes but costs `sqlite3.c` 16% and musl's one lane 2%; without
the advice the arenas keep 70% to 90% of their huge pages (section 2's table) and stall for none.

**This depends on the host's memory.** Between the first series (14:21–14:29 UTC) and this one (14:52–15:02), with
1.5 GB more free, the same main code's musl command on eight lanes went from 171.8 ms to 137.3 ms and `sqlite3.c`
from 237 ms to 113 ms; in the first state huge pages off took 34% off `sqlite3.c` (`results/thp-tables.md`). Every
timing on the 9700X that faults huge pages reads this state too. The pairs above are each within one series.

## 4. The pull request against main (10 rounds, `results/pr-ab`)

The change as proposed (`scripts/pr.patch`, buster's `claude/epic-bell-5knziq`): a command that compiles a source,
on a host whose `enabled` is `always` and that isn't busy, gives no `MADV_HUGEPAGE`. Unlike the experiment, an arena
with 2 MB or more of base pages and huge pages past them isn't mapped `MAP_STACK` (whose `VM_NOHUGEPAGE` only the advice
lifts) but advises its base pages by a call, and an arena of tables advises the base pages around its tables' huge
pages, so those keep huge pages too. `strace` of a two-unit command shows no `MADV_HUGEPAGE`; 200 of musl's units on
eight lanes make 1,836 `madvise` calls against main's 1,636 (the base pages' advice that `MAP_STACK` gave). `pr`
against `main` and its A/A copy `main2` (`results/summary-pr.md`, `results/pair-pr.md`, `results/pr-ab-tables.md`):

| command, lanes | wall ms: main → pr (change, rounds lower) | kernel M cycles | TLB IPIs | peak RSS MiB |
| --- | --- | --- | --- | --- |
| musl, 1 | 559.2 → 556.0 (−0.5%, 9/10) | 529 → 521 (−1.5%) | — | 192.3 → 192.1 (−1.0%) |
| musl, 2 | 307.0 → 305.7 (−0.5%, 9/10) | 672 → 667 (−0.7%) | 19,312 → 19,328 | 237.7 → 233.6 (−2.4%) |
| musl, 4 | 183.5 → 177.6 (−3.3%, 9/10) | 1,009 → 910 (−10.5%) | 61,491 → 60,810 (−2.6%) | 304.7 → 304.4 |
| musl, 8 | 144.0 → 123.7 (−14.7%, 10/10) | 2,222 → 1,473 (−35.6%) | 186,996 → 153,383 (−19.3%) | 391.0 → 381.3 (−2.4%) |
| synth, 1 | 189.5 → 188.7 (−0.3%, 8/10) | 88.9 → 88.7 | — | 99.4 → 103.1 (+1.9%) |
| synth, 8 | 66.6 → 58.6 (−11.6%, 10/10) | 1,037 → 671 (−33.6%) | 64,439 → 63,118 (−1.4%) | 335.1 → 328.3 (−2.2%) |
| lua, 1 | 60.1 → 60.1 (−0.0%, 6/10) | 54.1 → 54.1 | — | 105.4 → 110.0 (+1.7%) |
| lua, 8 | 37.0 → 27.5 (−26.1%, 10/10) | 789 → 471 (−41.3%) | 32,084 → 32,644 | 304.6 → 292.4 (−3.7%) |
| sqlite, 1 | 113.3 → 115.1 (+1.7%, 1/10) | 79.5 → 83.9 (+4.5%) | — | 247.3 → 243.3 (−1.6%) |

The A/A pair's wall-time spread is 0.2% to 1.4% on one to four lanes and 2.1% (musl), 2.5% (synth) and 5.6% (Lua) on
eight (`results/pair-pr.md`); the two- and four-lane rows of synth and Lua are within it. User instructions are the
same to 0.1%. The kernel's counters (`results/pr-vmstat`, means of three, 5.5 GB free):

| command | build | compaction stalls | pages migrated | 2 MB faults (fell back) |
| --- | --- | ---: | ---: | ---: |
| musl, 8 lanes | main | 209 | 15,429 | 115 (66) |
| musl, 8 lanes | pr | 0 | 0 | 106 (70) |
| synth, 8 lanes | main | 106 | 13,381 | 114 (33) |
| synth, 8 lanes | pr | 0 | 0 | 109 (39) |
| Lua's link, 8 lanes | main | 110 | 8,424 | 125 (34) |
| Lua's link, 8 lanes | pr | 0 | 0 | 121 (37) |
| sqlite3.c, 1 lane | main | 2 | 0 | 135 (0) |
| sqlite3.c, 1 lane | pr | 0 | 0 | 101 (23) |

On eight lanes the change keeps 92% to 97% of main's huge pages and stalls for none. `sqlite3.c` on one lane, which
compacted only twice, gets 34 fewer: those main's faults found by reclaiming the host's memory (direct reclaim, which
the advice allows as it allows compaction), and that is its 1.7%. On a host with free 2 MB blocks to spare, both
kinds of fault find them.

## 5. Advice back for a compile of one source, and a third state (10 rounds, `results/f-ab`)

`sqlite3.c`'s 1.7% in section 4 is the huge pages direct reclaim found it. `scripts/followup.patch` (on top of
`scripts/pr.patch`) tried to win it back: only a reservation by a thread with a pool, which only the units' lanes set,
goes without the advice; a compile of one source, which has no lanes, advises its huge pages at their first commit as
main does. `pr2` is that build; `main`, `pr`, `pr2` and `main2` (A/A) ran in one series, 16:46 to 16:58 UTC.

By then the host's memory was in a third state: 6.2 GB free, more free 2 MB blocks than before by `/proc/buddyinfo`
(669 in the normal zone, against 458 at 14:51), but a 2 MB fault nearly always failed, advised or not
(`results/f-vmstat`, means of three):

| command | build | compaction stalls | pages migrated | 2 MB faults (fell back) |
| --- | --- | ---: | ---: | ---: |
| `sqlite3.c`, 1 lane | main | 373 | 8,246 | 13 (122) |
| `sqlite3.c`, 1 lane | pr | 0 | 0 | 3 (121) |
| `sqlite3.c`, 1 lane | pr2 | 373 | 8,990 | 13 (122) |
| musl, 8 lanes | main | 528 | 24,004 | 8 (174) |
| musl, 8 lanes | pr | 0 | 0 | 2 (173) |
| musl, 8 lanes | pr2 | 2 | 0 | 6 (170) |
| Lua's link, 8 lanes | main | 431 | 3,366 | 16 (139) |
| Lua's link, 8 lanes | pr2 | 24 | 486 | 11 (147) |

Against main, paired by round against the A/A pair (`results/summary-pr-again.md`, `results/summary-pr2.md`,
`results/f-ab-tables.md`):

| command, lanes | wall ms: main → pr | wall ms: main → pr2 |
| --- | --- | --- |
| musl, 1 | 630.9 → 566.2 (−9.6%, 10/10) | 565.1 (−9.8%, 10/10) |
| musl, 8 | 162.2 → 120.0 (−27.0%, 10/10) | 120.8 (−26.1%, 10/10) |
| synth, 1 | 202.0 → 188.5 (−6.6%, 10/10) | 189.3 (−6.0%, 9/10) |
| synth, 8 | 83.7 → 53.7 (−37.6%, 10/10) | 55.5 (−37.0%, 10/10) |
| lua, 1 | 88.3 → 61.3 (−30.7%, 8/10) | 62.4 (−24.5%, 9/10) |
| lua, 8 | 66.6 → 24.2 (−62.4%, 10/10) | 26.7 (−54.4%, 10/10) |
| sqlite, 1 | 227.8 → 129.7 (**−43.0%**, 9/10) | 231.0 (**+1.3%**, 2/10) |

In this state the advice costs `sqlite3.c` 43%, where in section 4's it gained it 1.7%; `pr2` does as main does for
it in both. `/proc/buddyinfo` doesn't tell the two states apart (it doesn't say which free blocks a movable page may
take, nor the watermarks a light fault must clear), so the process can't choose by reading it at its start. `pr2` isn't
proposed: it trades a 1.7% gain in one state for a 43% loss in another. The multi-unit commands, whose lanes have
pools, are the same in `pr` and `pr2` (Lua's link, whose link runs on the main thread, advised in `pr2`, stalled 24
times).

## 6. Watching for stalls, and what the 1.7% was (healthy memory, 17:30 to 19:00 UTC)

By 17:30 the host's memory was healthy: 34 to 39 GB free, 6 GB of shared memory, plentiful free 2 MB blocks. Main
(`2f6788126`, #3903 merged) was the base from here on.

**A watch over the stalls** (`scripts/watch.patch`, not proposed). A thread without a pool advised what each of its
commits made writable past an arena's base pages, while `/proc/vmstat`'s `compact_stall` stayed within 8 of its count at
the process's first advice, and advised no more after that. `test-lanes` checked it (and two mutants of it), and the
units' tests passed. One executable ran as the watch (`w`), as #3903 (`w-nowatch`, `BUSTER_TEST_HUGE_WATCH=0`), fully
advised as before #3903 (`w-advised`, `BUSTER_TEST_HUGE_ADVICE=1`) and as an A/A copy, sampled six times, three runs
each (`scripts/sample-sqlite.sh`, `scripts/sampler.sh`, `results/samples`):

| `sqlite3.c`, 1 lane | wall, mean of 18 | 2 MB faults | faults | compaction stalls |
| --- | ---: | ---: | ---: | ---: |
| watch | 114.9 ms | 124 | 8,285 | 0 |
| #3903 | 116.6 ms | 124 | 8,489 | 0 |
| A/A | 115.3 ms | 124 | 8,430 | 0 |
| fully advised | 113.2 ms | 135 | 5,139 | 0 |

With no stall and memory to spare, the advised compile still took 11 huge pages more and 1.7% less time, and the watch
didn't: the 1.7% is not the reclaim's or the compaction's.

**What it was.** Sampling the compile's `/proc/PID/smaps` as it runs (`scripts/peaks.sh`, `results/peaks.txt`; with
`SOURCE_DATE_EPOCH` set, as every series here and the 9700X job set it: without it this command compiles by another path
in 18 ms, `scripts/same2.sh`) found eight mappings that hold huge pages only when advised, 4 MB to 1 GB, 24 MB of huge
pages in all: arenas of tables. A reservation taken from the region is carved from it without a mapping of its own, so it
has the region's flags, and the region's lower half, which takes an arena of tables (`MAP_NORESERVE`), is mapped
`MAP_STACK`, which makes all of it `VM_NOHUGEPAGE`. Until #3903 each table's `MADV_HUGEPAGE` lifted that; #3903 left it
out, and its base-page advice around the tables changed nothing there. #3903's `test-lanes` checks didn't see it: a test's
process doesn't take its tables from a region.

**Which tables to give huge pages** (`scripts/tables-exp.patch`: one executable, `BUSTER_EXPERIMENT_TABLES_UP` carving
unadvised tables from the upper half for every thread, `all`, or for threads without a pool, `alone`; 10 rounds,
`results/t-ab`, `results/summary-t-*.md`):

| against #3903 | `sqlite3.c`, 1 lane | musl's units, 1 to 8 lanes | peak RSS, musl |
| --- | --- | --- | --- |
| threads without a pool | −1.6% (10/10), 135 huge pages | −0.2% to +0.4% | unchanged |
| every thread | −1.6% (10/10) | +0.2% to +0.8% (0 to 2 of 10 lower) | +1.9% to +5.1% |
| fully advised (before #3903) | −1.7% (10/10) | +0.3% to +1.0% | +1.9% to +5.0% |

Synth's and Lua's rows are within ±1% for all three. A units lane's tables are written sparsely and given back after each
unit; 2 MB pages for them cost more than they save.

**The fix** (`scripts/tables.patch`, buster's `claude/epic-bell-5knziq`): where huge pages are taken unadvised, a mapping
without `MAP_STACK` is carved from the upper half; a thread without a pool's arena of tables is such a mapping, its base
pages advised around its tables' huge pages, and a units lane's is base pages, `MAP_STACK`, in the lower half, as on a
busy host. Against main, two executables built at `2f6788126` and an A/A copy of main's, 10 rounds (`results/tf-ab`,
`results/summary-tf.md`, `results/pair-tf.md`, `results/tf-vmstat`):

| command, lanes | wall ms: main → fix | kernel M cycles | 2 MB faults | faults | peak RSS MiB |
| --- | --- | --- | ---: | ---: | --- |
| `sqlite3.c`, 1 | 114.5 → 113.7 (−0.7%, 10/10; A/A ±0.2%) | 79.4 → 75.8 (−5.3%, 10/10) | 124 → 135 | 8,970 → 5,636 | 243.3 → 247.3 (+1.6%) |
| musl, 1 to 8 | −0.3% to +0.2% (A/A ±0.2% to ±0.7%) | −0.3% to +0.0% | 174 → 175 (8 lanes) | | +0.2% at most |
| synth, 1 to 8 | +0.3% to +0.5% (A/A ±0.6% to ±1.8%) | −0.8% to +0.6% | 148 → 147 (8 lanes) | | +0.1% at most |
| Lua's link, 1 to 8 | −0.3% to +0.3% (A/A ±0.3% to ±1.2%) | −0.2% to +0.6% | 159 → 157 (8 lanes) | | +0.5% to +1.8% |

No series of this section stalled in compaction. The one executable's `alone` against its own #3903 (−1.6%) measures
the change alone; the two executables' −0.7% also carries their code's layout, which moves a compile by about half a
percent on this host (buster-performance `tier1-verifier-intervals-1379-2026-11-30`). Synth's one- and two-lane +0.5%
(1 and 0 of 10 lower) are within that and the A/A spreads; neither executable changes its arenas.

## Reproducing

```sh
# On the 9700X, in ~/buster-fast-bench/1213-claude:
scripts/setup.sh; scripts/build.sh base cand main; scripts/inputs.sh; cp bin/base bin/base2
scripts/measure.sh 15 $PWD/results/rounds base cand main base2      # a hold a round
scripts/extras.sh                                                     # the census and the profiles
# exp: a clone of main with scripts/experiment-huge-advice.patch applied, scripts/build.sh exp, and wrappers
# bin/exp-adv, bin/exp-adv2 (exec bin/exp), bin/exp-noadv (BUSTER_EXPERIMENT_HUGE_ADVICE=0), bin/exp-nothp
# (BUSTER_HUGE_PAGES=0):
scripts/measure.sh 10 $PWD/results/advice-ab exp-adv exp-noadv exp-nothp exp-adv2
scripts/vmstat.sh $PWD/results/vmstat3 exp-adv exp-noadv exp-nothp    # under exclusive.sh
scripts/stacks.sh $PWD/results/stacks main                            # under exclusive.sh
# pr: a clone of main with scripts/pr.patch applied, scripts/build.sh pr; bin/main2 a copy of bin/main:
scripts/measure.sh 10 $PWD/results/pr-ab main pr main2
scripts/vmstat.sh $PWD/results/pr-vmstat main pr                      # under exclusive.sh
python3 -I scripts/table.py results/rounds/rows.tsv base cand base2 main
python3 -I scripts/summary.py results/rounds/rows.tsv base base2 cand
```

`results/thp` is a first comparison of main with and without `BUSTER_HUGE_PAGES=0` (8 rounds), in the first state.
The first `results/advice-ab` series, with an experiment flag that one unity unit set and the arenas' unit never read,
was discarded; `scripts/experiment-huge-advice.patch` is the corrected one, checked by `strace` (one `MADV_HUGEPAGE`
with the switch unset, none with it at `0`).
