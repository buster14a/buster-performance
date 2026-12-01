# Tier 1: sqlite3VdbeExec's instruction-cache misses and a hot-first layout (#3894), 2026-12-01

For [#3894](https://github.com/buster14a/buster/issues/3894): why [#3824's `unmerge.patch`](../tier1-handler-unmerge-3824-2026-12-01/README.md)
runs 10.5 M fewer instructions in `sqlite3VdbeExec` but no fewer cycles, and whether a block layout that groups its hot
paths changes that.

- **base**: main (`33996a14`, whose speedtest1 `.text` is byte-identical to the #3824 record's base `7edaaff1a`).
- **head**: base with `unmerge.patch` (`.text` byte-identical to that record's head).
- `patches/experiment-x3894.patch`: an experiment build (`BUSTER_BUILD_DEFINES=-DBUSTER_X3894`), not for main. Without
  its environment variables it compiles base's objects byte for byte; `BUSTER_X3894_UNMERGE` gives head's. It dumps each
  function's layout numbering and each block's first record (`BUSTER_X3894_DUMP`), and lays out a function hot blocks
  first from a profile (`BUSTER_X3894_HOT`, `BUSTER_X3894_MIN`) or with loop blocks first (`BUSTER_X3894_STATIC`).

speedtest1 is the campaign's (`--size 5 --testset mix1`, `--tier1 --lanes 1`, the #2553 flags). On the 9700X every run is
pinned to CPU 2 under `perf stat` with **five** events (the NMI watchdog holds the sixth counter; a sixth event multiplexes
and makes even the instruction counts wobble by 1%), each executable linked after each of the 32 padding objects
(0 to 16,368 bytes in steps of 528, i.e. 16 bytes mod 64) and checked by `--verify` (all 416 passed, `builds.txt`).
Each round is one hold of the lock, variants rotated. Tables give 100 ln(variant / reference) per padding: the mean over
the 32 paddings, its 95% t interval, and at how many paddings the variant is higher. base, head and the pad variants were
compiled on the 9700X by the #3824 record's compilers; the layout variants in a cloud container by the experiment build
(`objects.sha256`).

## 1. The extra misses come from where code falls on lines, not from a handler

**The record's `perf stat` reproduces, at padding 0 only** (`9700x/replicate.txt`, its command, ASLR on and off): head
+1.2 to +1.6% cycles, the generic `L1-icache-load-misses` +11 to +17%. The record's own executables and this
campaign's relinks of the same objects (identical loaded bytes; only the unloaded `.strtab` differs) also read 0.3 to 0.6%
apart at padding 0: one placement is not a measurement.

**Over the 32 paddings head is cycle-neutral.** Four campaigns here (`9700x/exp1` to `exp4`, 8 or 10 rounds each; exp4
on fresh copies of the executables), reference base:

| head | exp1 | exp2 | exp3 | exp4 | the #3824 record |
| --- | --- | --- | --- | --- | --- |
| cycles | +0.09 (±0.22), 17/32 | +0.05 (±0.20), 19/32 | -0.33 (±0.23), 10/32 | -0.04 (±0.23), 17/32 | +0.25 (+0.08 to +0.41), 21/32 |
| instructions | -0.457 | -0.457 | -0.457 | -0.457 | -0.46 |
| L1i fills from L2 (`ic_cache_fill_l2`) | +0.10 (±0.26) | -0.01 (±0.29) | -0.12 (±0.31) | -0.07 (±0.32) | |
| L1i tag misses (`ic_tag_hit_miss.instruction_cache_miss`) | +0.86 (±0.52) | +0.90 (±0.60) | +0.90 (±0.73) | +1.00 (±0.69) | |

The campaigns spread from -0.33 to +0.25, wider than each one's interval: something that stays put within a campaign
(where the executables' pages sit in memory, at a guess) moves the same comparison by about 0.3% between campaigns. A
result here is one that repeats across campaigns.

`L1-icache-load-misses` is not one of Zen 5's documented instruction-cache events and swings ±10% between rounds of one
executable (`9700x/exp1/analysis.txt`, ±3% per padding); `ic_cache_fill_l2` (lines filled from L2) and `ic_tag_hit_miss`
are the ones used here.

**What moves.** Only two functions change: `sqlite3VdbeExec` shrinks by 880 bytes (17,659 to 17,447 instructions: the
dispatch's edge stubs and moves), `testset_orm` grows by 16. Everything after `sqlite3VdbeExec` (`yy_reduce`,
`sqlite3Insert`, ...) is the same code 880 bytes earlier. Two controls with a pad function after `sqlite3VdbeExec`
(`inputs-pad`, `variants1.txt`; `9700x/exp1`):

| | cycles | L1i tag misses |
| --- | --- | --- |
| headA880: head, later functions back at base's addresses | +0.11 (±0.18) | +0.84 (±0.69) |
| baseA3216: base, later functions at head's line and set offsets (-880 mod 4096) | +0.15 (±0.24) | -0.06 (±0.53) |
| baseA880: base, later functions 880 bytes later | +0.05 (±0.16) | +0.09 (±0.56) |

So the 880-byte shift moves no average cost; head's extra tag misses (+0.9%) go with `sqlite3VdbeExec`'s own code.

**The padding pattern is the dispatch loop's line.** The loop every opcode runs (the latch's `pOp++`, the header's
`nVmStep++` and bound test, the dispatch's `lea`/`movslq`/`add`/`jmp *`: 34 bytes, 5.9 M times a run) starts at byte 25
of its 64-byte line in base and byte 45 in head. The paddings move code by 16 bytes mod 64, so base's loop fits one line
at phases +0 and +48 and head's at +32 and +48. Mean cycles by phase (8 paddings each; `9700x/exp2/cycles-by-phase.txt`,
exp1 and the record's runs agree):

| | +0 | +16 | +32 | +48 |
| --- | --- | --- | --- | --- |
| base | **707.56 M** | 710.67 M | 712.23 M | **707.27 M** |
| head | 711.59 M | 711.26 M | **708.23 M** | **708.14 M** |

(bold: the loop in one line). Straddling costs 3 to 4 M cycles (0.5%, about 0.6 cycles a dispatch). Padding 0 is a phase
where base fits and head doesn't: the record's +0.86%. Where both fit (+48) or both straddle (+16), head is still +0.1%:
its 10.5 M fewer instructions don't show at any phase. (exp3's phases show the same order, less sharply:
`9700x/exp3/cycles-by-phase.txt`.)

**Where the misses go** (`9700x/ibs`: IBS fetch samples, 10 runs per build at padding 0, ASLR off, about 87 K samples each;
`by-symbol-*.txt`, `vdbe-blocks-*.txt` per block of `sqlite3VdbeExec` keyed by its pre-layout id, `by-set.txt`):

- `sqlite3VdbeExec`'s own sampled misses don't rise (1,164 base, 1,123 head). Head's extra misses are in functions it
  didn't change: `sqlite3BtreeTableMoveto` 55 to 132, `sqlite3Prepare` 172 to 237, `resolveSelectStep` 70 to 108, ...;
  others fall (`sqlite3FindTable` 242 to 193).
- speedtest1's hot code is larger than the L1i in every set: 827 distinct 64-byte lines with 20 or more samples (52 KB)
  over 64 sets of 8 ways, the fullest set 19 lines; 95% of misses are in sets holding more than 8 such lines. These are
  capacity misses; any code change reshuffles which lines evict which.
- `sqlite3VdbeExec`'s executed code is scattered: by callgrind (`cloud/hot-base.txt`), its 787 blocks that run 1,000
  times or more hold 19.8 KB in 489 lines across 18 of its 20 pages; the 129 that run 100,000 times or more, 3.4 KB in
  106 lines.

## 2. A hot-first layout lets the patch save cycles

The experiment's profile mode: callgrind's per-instruction counts of base's speedtest1 (`scripts/cloud/cgrun.sh`) give
each block of `sqlite3VdbeExec` its count (`scripts/cloud/cgblocks.c` with the dump; `cloud/hot-base.txt`, keyed by the
block's id before layout, which base and head share). `ir_optimize_layout_order` then cuts every chain link between a
block counted at least MIN times and one counted less, lets a hot conditional branch left without a successor fall into
its hot target, and places the entry's chain, the hot chains and then the cold ones. Only `sqlite3VdbeExec` matches the
profile; every other function's code is unchanged (those after it move). The cut links' jumps grow it by 928 bytes at
MIN 1, 560 at MIN 1,000.

| MIN | `sqlite3VdbeExec`'s hot blocks | their bytes, lines (plain layout) | hot-first layout |
| --- | --- | --- | --- |
| 1 (all executed) | 1,380 | 34.1 KB, 780 lines | 34.1 KB, 534 lines from its start |
| 1,000 | 787 | 19.8 KB, 489 lines | 19.6 KB, 306 lines |
| 100,000 | 129 | 3.4 KB, 106 lines | 3.5 KB, 55 lines |

On the 9700X (`9700x/exp2`, 8 variants x 32 paddings x 10 rounds, 2,560 runs, none failed), against plain base:

| | cycles | instructions | L1i fills from L2 | L1i tag misses |
| --- | --- | --- | --- | --- |
| head | +0.05 (±0.20), 19/32 | -0.457 | -0.01 | +0.90 |
| baseH1 | -0.42 (±0.23), 9/32 | -0.434 | -3.29 | -2.49 |
| headH1 | **-0.84 (±0.18), 2/32** | -0.911 | -3.70 | -3.98 |
| baseH1000 | -0.67 (±0.20), 4/32 | -0.711 | -4.17 | -3.74 |
| headH1000 | **-0.92 (±0.11), 0/32** | -0.932 | -4.27 | -4.29 |
| baseH100000 | -0.42 (±0.25), 8/32 | -1.001 | -0.37 | -2.80 |
| headH100000 | -0.37 (±0.17), 7/32 | -1.090 | -0.60 | -2.75 |

And the patch against base under the same layout (`9700x/exp2/analysis.txt`):

| layout | cycles | instructions | L1i fills from L2 |
| --- | --- | --- | --- |
| plain | +0.05 (±0.20), slower at 19/32 | -0.457 | -0.01 |
| hot-first, MIN 1 | **-0.43 (±0.18), slower at 8/32** | -0.477 | -0.40 |
| hot-first, MIN 1,000 | **-0.25 (±0.16), slower at 9/32** | -0.221 | -0.10 |
| hot-first, MIN 100,000 | +0.06 (±0.25), slower at 15/32 | -0.090 | -0.23 |

With every executed block grouped first, head's instructions turn into cycles about one for one (-0.48% instructions,
-0.43% cycles). The instructions the patch saves depend on the layout (merges follow layout predecessors): 10.5 M plain,
11.0 M at MIN 1, 5.1 M at MIN 1,000. Grouping only the 129 hottest blocks shrinks fetch nothing (fills -0.4%) and the patch
gains nothing. The layout also removes taken jumps (-0.43% to -1.0% instructions in base) and 3 to 4% of the L1i fills.

Repeated on fresh copies of the executables (`9700x/exp4`, 6 variants x 32 paddings x 8 rounds, 1,536 runs, none
failed):

| | against plain base | patch against base, same layout |
| --- | --- | --- |
| plain head | -0.04 (±0.23), 17/32 | -0.04 (±0.23), slower at 17/32 |
| baseH1 / headH1 | -0.56 (±0.23) / **-0.88 (±0.23), 3/32** | **-0.31 (±0.21), slower at 8/32** |
| baseH1000 / headH1000 | -0.71 (±0.26) / **-1.08 (±0.17), 0/32** | **-0.38 (±0.21), slower at 9/32** |

Fills from L2: -3.2% (baseH1) to -4.3% (headH1000), as in exp2.

In IBS at padding 0 (`9700x/ibs`), MIN 1,000 cuts `sqlite3VdbeExec`'s sampled misses by a third (1,164 to 789; fetch
latency 16,224 to 9,989) and head's to 799.

## 3. Without a profile

The layout needs to know which of the dispatch loop's blocks run. The profile-free rule tried, loop blocks first
(`BUSTER_X3894_STATIC`: every natural loop's blocks before the rest, in every function), leaves `sqlite3VdbeExec` as it
was: its 787 blocks that run 1,000 times hold 469 lines (plain 489), its 129 hottest 105 (plain 106). Nearly the whole
function is inside the dispatch loop; what is cold is rare handlers and rare paths of hot ones, which loop structure
doesn't distinguish. Applied to every function it costs (`9700x/exp3`, 4 variants x 32 paddings x 8 rounds, 1,024 runs,
none failed; reference base): baseS +0.20% cycles (±0.26), +0.98% instructions (the cut links' jumps), +2.0% fills from L2;
headS +0.37% (±0.23), and headS against baseS +0.17% (±0.24).

## Conclusions

- The source: speedtest1's hot code overfills the 32 KB L1i in every set, so the misses are capacity misses that move with
  any code change; head reshuffles them (tag misses +0.9%, fills unchanged, extra misses in functions it didn't change).
  The phase-dependent part is the dispatch loop's 64-byte line, which is why padding 0 read +0.86%. Over 32 paddings head
  is cycle-neutral: -0.33 to +0.09% in four campaigns here, +0.25% in the record.
- A layout that groups `sqlite3VdbeExec`'s executed blocks first makes the patch faster in both campaigns that ran it:
  -0.43% (±0.18) and -0.31% (±0.21) at MIN 1, -0.25% (±0.16) and -0.38% (±0.21) at MIN 1,000, over 32 paddings; head
  under it is -0.84 to -1.08% against plain base. That layout needs a profile: Tier 1 has no profile input, and the
  profile-free rule tried doesn't compact the interpreter and is slower.
- Profile-free levers left: keeping a dispatch loop's latch, header and dispatch inside one 64-byte line (worth the 0.5%
  it costs at half of the placements, to base and head alike; it does not by itself make the patch pay); a profile input
  for Tier 1's layout.

## Files

- `patches/experiment-x3894.patch` (on `base-commit.txt`), the experiment build.
- `scripts/9700x/`: `common.sh`, `build.sh` (variants, links, `--verify`), `rounds.sh` (timed rounds), `ibs.sh` and
  `ibs2tsv.sh` (IBS fetch samples), `replicate.sh` (the record's `perf stat`), `copies.sh` (exp4's fresh copies),
  `chain2.sh`, `chain3.sh`, `run.sh`,
  `variants*.txt`; `inputs-pad/` is speedtest1's inputs with `pad3894_after` (`-DPAD3894_AFTER=N`), see
  `patches/sqlite3-pad.patch`.
- `scripts/cloud/`: `cgrun.sh` (callgrind), `cgblocks.c` (blocks' counts), `blockibs.c`, `ibsagg.c`, `ibssets.c` (IBS by
  block, symbol and set), `runs.c` (the tables above).
- `cloud/`: the profile (`hot-base.txt`), the experiment build's dumps of base and head.
- `9700x/`: `exp1/` to `exp4/` (runs, analyses, logs), `ibs/`, `replicate.txt`, `builds.txt` (variants' landmarks),
  `objects.sha256`.
