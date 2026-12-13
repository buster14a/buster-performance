# link_check: one pass over each atom's fixups (buster#4812), 2026-12-13

On the Ryzen 7 9700X (`benchpress`), kernel 6.18.50, every run under the host lock and pinned to CPU 2
(`taskset -c 2`). Release builds (`./build.sh --config Release`).

- base: buster main `1ef26815`.
- fix: the branch's commits on top of it (`claude/intelligent-archimedes-cs93sb`). The final arm is `e3a0bd19`,
  named `snap` in the final logs (`logs/cold-*.log`, `logs/measure-*-r50.log`). Two earlier states of the branch were
  measured on the way and are kept below.

Both arms carry the same temporary timing harness in `link_check` (never committed): `harness/apply.py`, which repeats
the call, and `harness/apply-cold.py`, which reads perf counters around the compile's own single call. The final arm's
`link.c` and `foreign_link.c` with both patches applied were checked against `e3a0bd19` by SHA-256 (`6aef8c06…` and
`bcfcb54e…`). Every run's object was byte-identical between the arms (the `sha256sum` lines in the logs).

## Inputs

- `notape`: `compiler --no-tape -c sqlite3.c` (the full pipeline's link: 4,260 atoms, 2,278 of them with fixups,
  5,859 symbols, 22,390 fixups). It has more fixups than symbols, so `link_check` caches each symbol's target facts.
- `asm`: `compiler assemble sqlite3-gcc-O2.s`, from `gcc -O2 -S` of the same sqlite3.c (15 atoms, 7 with fixups,
  35,689 symbols, 11,120 fixups). It has more symbols than fixups, so it uses the path without cached facts: five
  gathers a batch from the symbols' and atoms' columns.

## Results for the final arm (e3a0bd19)

Warm: `measure.sh W 50 5`. Each process runs `link_check` 50 times in each of 15 rounds; the table gives the median
of the rounds' per-call medians, over 5 interleaved base/fix pairs (`logs/measure-*-r50.log`):

| input  | base       | fix        | fix/base |
|--------|------------|------------|----------|
| notape | 37,607 ns  | 35,325 ns  | 0.939    |
| asm    | 58,662 ns  | 57,479 ns  | 0.980    |

Cold: `cold.sh W 15`. The compile's own single call (the one a compile makes), with perf_event_open user-mode counters,
over 15 interleaved pairs; medians (`logs/cold-*.log`, `harness/cold-summary.py`):

| input  | counter      | base    | fix     | fix/base |
|--------|--------------|---------|---------|----------|
| notape | cycles       | 258,626 | 248,991 | 0.963    |
| notape | instructions | 755,793 | 679,979 | 0.900    |
| notape | branch misses| 1,742   | 1,545   | 0.887    |
| asm    | cycles       | 367,272 | 361,334 | 0.984    |
| asm    | instructions | 685,781 | 673,288 | 0.982    |
| asm    | branch misses| 86      | 58      | 0.674    |

The clock was not the same across these runs. Cycles divided by nanoseconds put 11 of the fix arm's 15 notape runs and
2 of base's at 3.83 GHz instead of about 5.6 GHz, so the overall medians mix clocks: the fix arm's wall-time median was
64.3 µs against base's 47.6 µs. `busy.log` shows other processes running outside the lock during this window. Cycles
are also not independent of the clock, since a memory access costs fewer cycles at a lower clock. The comparison within
each clock is:

| input  | clock    | base: runs, cycles, ns | fix: runs, cycles, ns  | cycles fix/base |
|--------|----------|------------------------|------------------------|-----------------|
| notape | ~5.6 GHz | 13, 262,627, 47,028    | 4, 256,653, 45,676     | 0.977           |
| notape | 3.83 GHz | 2, 255,747, 67,150     | 11, 248,222, 64,872    | 0.971           |
| asm    | ~5.6 GHz | 13, 367,272, 65,884    | 14, 361,726, 64,976    | 0.985           |

One equal-clock notape pair went the other way (base 252,895 cycles, fix 281,367). The instruction counts don't depend
on the clock, and they are the same in every run of an arm.

## The path there

1. Merging the two passes into one loop (`f3bf1aa0`, `6d0b24c9`): first Release build, one pair, one repeat
   (`logs/measure-*-r1.log`). notape went from 37.6 to 44.9 µs and asm from 58.3 to 60.4 µs. `perf record` with 300
   repeats (`logs/perf-notape-*.report`): `link_check_fixup_range` was compiled out of line. Each atom paid a call,
   and the SysV ABI makes every zmm register caller-saved, so the atom loop reloaded its vector constants after each
   call. The batch's gather was also masked by the lanes the record rules accepted, so it waited for every record
   compare.
2. Forcing the pass inline and gathering every active lane with the target clamped into the table (`c731c725`): over 5
   warm pairs (`logs/warm-base-vs-merged-c731c725.log`), notape 0.992, and asm 1.006 (over 4 fix runs: one of them
   printed no line). The merge on its own is neutral:
   the second pass's loads hit L1. `perf stat` over 1,500 calls (`logs/stat-base-vs-merged-c731c725.log`) gave 755,548
   instructions a call for base notape (332 an atom, IPC 3.6) and about zero branch misses. The repeats train the
   predictor on the same link, so the cold harness was added.
3. Cold, the three arms over 15 rounds (an earlier `cold-*.log`, whose summary is kept here since the final run
   overwrote it):

   | input  | counter      | base    | merged (c731c725) | + columns snapshot (5a9fb775) |
   |--------|--------------|---------|-------------------|-------------------------------|
   | notape | cycles       | 262,434 | 265,992 (1.014)   | 250,097 (0.953)               |
   | notape | instructions | 755,793 | 769,363 (1.018)   | 677,439 (0.896)               |
   | asm    | cycles       | 366,713 | 369,407 (1.007)   | 370,000 (1.009)               |
   | asm    | instructions | 685,781 | 701,274 (1.023)   | 676,068 (0.986)               |

   The disassembly of `link_check_with_ranges` showed why the snapshot (`5a9fb775`) helps. Under
   `-fno-strict-aliasing`, a store to the ownership marks may alias the link's columns and counts. So for every atom
   the compiler reloaded about 14 column pointers and counts from `link`, broadcast the counts again, and spilled some
   of them for the batch loop.
4. Dropping the target atom's bound from `link_check`'s own passes (`e3a0bd19`). The symbols' atoms are checked before
   their fixups, and the bound's compare sat on asm's gather chain. This gave the final numbers above.

## Reproducing

From `harness/`, on benchpress, in `~/buster-fast-bench/4812-claude` with trees `base` and `fix` (or `snap`) holding
the two source states:

```sh
for t in base fix; do python3 harness/apply.py $t; python3 harness/apply-cold.py $t; done
./build.sh                       # Release builds of the arms (ARMS="base fix" by default), each its own lock hold
ARMS="base fix" ./cold.sh notape 15
ARMS="base fix" ./cold.sh asm 15
ARMS="base fix" ./measure.sh notape 50 5
ARMS="base fix" ./measure.sh asm 50 5
python3 cold-summary.py cold-notape.log cold-asm.log
```

`stat.sh` (perf stat at 0 and 100 repeats) and `perf.sh` (perf record at 300 repeats) are the scripts behind step 2's
counters and profile. The sqlite3.c is the wavefront corpus copy (`wf-corpus/sqlite/sqlite3.c`, 9,507,037 bytes).
