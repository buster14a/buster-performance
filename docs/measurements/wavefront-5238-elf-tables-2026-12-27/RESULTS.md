# Cost of the ELF writer on the 9700X

[Base](https://github.com/buster14a/buster/tree/44984253b78fc8c52df1d770e010955903999858)
`44984253b78fc8c52df1d770e010955903999858` to
[head](https://github.com/buster14a/buster/tree/7c257cc580ce3e6d83568a3b84174d7b3c8df053)
`7c257cc580ce3e6d83568a3b84174d7b3c8df053`.
Single-threaded runs on CPU 2 of benchpress. The [cold sweep](COLD.md) measures the
whole command at eight placements. The following comparisons ask which work changed.
[Reproduction](REPRODUCE.md) includes the scripts and the order of the runs.

## Stock stage counters

Each process ran `buster-wf --perf-stages 21`, one trace driver per revision in
each pair. Successive pairs alternate who goes first. These are averages inside
a warmed process with contiguous output. The driver takes separate passes for core,
cache and frontend/backend events. BE_STAL counts stalled backend dispatch slots.
It does not measure a number of cycles that can be subtracted from elapsed time.

I planned nine pairs per unit. Raddbg had one unusually high stall
reading in the ninth pair on the head, so I took another 15 pairs, starting in
the opposite order. The combined set has 12 pairs per order. All observations,
including pair nine, count. The raw [original](stages/) and [confirmation](confirm/)
reports have [separate](stages.tsv) [summaries](confirm.tsv) and the [raddbg comparison](pairs.tsv)
includes the two batches, both orders and the combined result. The columns for each
side use the median of that arm. Paired changes use head minus base *within each pair*,
so a median change need not equal the difference between medians.

### Raddbg

| ELF_WRITE, 24 pairs | Base | Head | Paired median | Paired mean | Lower in |
|---|---:|---:|---:|---:|---:|
| Cycles (M) | 1.8155 | 1.5870 | −0.2255 | −0.2315 | 24/24 |
| Instructions (M) | 2.700 | 2.101 | −0.599 | −0.599 | 24/24 |
| IPC | 1.49 | 1.32 | −0.17 | −0.16 | 24/24 |
| Branch misses (k) | 9.275 | 3.550 | −5.720 | −5.726 | 24/24 |
| FE_NOOP (M) | 1.364 | 0.7005 | −0.658 | −0.6603 | 24/24 |
| BE_STAL (M) | 8.857 | 8.774 | −0.0605 | −0.0502 | 17/24 |
| L1D loads (M) | 1.328 | 0.845 | −0.483 | −0.483 | 24/24 |
| L1D misses (k) | 196.86 | 196.44 | −0.43 | −0.411 | 24/24 |
| L1I misses (k) | 0.34 | 0.33 | −0.01 | −0.010 | 15/24 |
| Op-cache misses (M) | 0.0155 | 0.0170 | +0.001 | +0.0012 | 2/24 |

The stage takes **12.6% fewer cycles** by arm medians and retires 22.2% fewer instructions.
At 2,935,264 tokens this is 0.920 → 0.716 instructions/token and 0.619 → 0.541 cycles/token.
Branch misses fall from 0.00316 to 0.00121 per token. At 25.6–35 cycles per miss, the change
is worth 0.050–0.068 cycles/token before overlap. The paired cycle saving ranges from 187k
to 340k. It has a median of 224k when the base runs first and 227.5k when the head runs first.
Fewer instructions retire per cycle as well. Absolute L1D misses fall just 0.21% despite 36%
fewer reported loads. The gain comes with roughly the same volume of cache misses.

**The stall change is smaller and noisy.** BE_STAL is 0.94% lower by arm medians. Paired
median changes are −44k (first nine) and −61k (next fifteen), but the combined middle half
runs from −221k to +99k. In the first batch [pair nine on the head](stages/raddbg.head.8.stages)
reported 10.251M, up 1.444M, so that batch's paired *mean* is +61.9k. The second batch's mean
is −117.5k. Both run orders favor the head on combined means and medians. This supports a
modest measured reduction with substantial variation between processes. The cycle change is
much more consistent.

### Other units and controls

On each of the three other units, all nine pairs were lower on both cycles and backend
stalls. Each cell below gives the two arm medians.

| ELF_WRITE | Cycles (k) | Change | BE_STAL (k) | Change | Instructions (k) | IPC | Branch misses (k) | L1D misses (k) |
|---|---:|---:|---:|---:|---:|---:|---:|---:|
| SQLite | 349 → 251 | −28.1% | 923 → 772 | −16.4% | 861 → 797 | 2.46 → 3.18 | 3.73 → 1.18 | 37.41 → 37.01 |
| radbin | 172 → 138 | −19.8% | 471 → 400 | −15.1% | 413 → 368 | 2.40 → 2.66 | 1.59 → 0.89 | 21.42 → 21.46 |
| lnk | 281 → 217 | −22.8% | 762 → 643 | −15.6% | 688 → 649 | 2.44 → 2.99 | 2.71 → 1.20 | 35.95 → 35.68 |

The unchanged stages also shift. Here are cycle changes by arm medians in the
original nine pairs, plus the confirmation. The driver reports 100% minimum running
time in the core pass of all 102 processes. The [first raddbg](logs/head-raddbg.log),
[second raddbg](logs/head-confirm.log) and [other input](logs/head-other.log)
logs give the order and the hashes of both trace drivers.

| Input | LEX | PP | ENCODE | All stages |
|---|---:|---:|---:|---:|
| raddbg | −0.44% | −0.35% | +0.27% | −0.57% |
| raddbg confirmation | −0.48% | −0.41% | −0.16% | −0.65% |
| SQLite | −0.26% | −0.26% | −0.49% | −0.92% |
| radbin | −0.44% | −0.30% | +0.20% | −0.67% |
| lnk | −0.53% | −0.36% | +0.11% | −0.72% |

LEX and PP both shift in the same direction in every row. There is only one code
placement here. The raddbg writer saving of about 226k cycles amounts to roughly
0.14% of 159M total cycles. Attributing the entire 0.57% difference to the change
would overstate the case.

## Inside a cold writer

[Pre-implementation](profile/) and [candidate](final/) phase medians use the same
boundary probes in fresh buster-cc processes, 41 runs per side, unit and path. The
two sets were collected at different times. They complement the paired production
measurements. The [candidate run](logs/head-cold.log) checked the diagnostic objects
against stock before each set. Symbol and relocation counts and name-length histograms
match in the raw rows.

Columns from fold to total give thousands of user cycles. Total includes the other
parts of the writer and file handoff as [defined here](METHOD.md#what-the-probes-measure).
The last two columns give millions of backend stall slots and thousands of L1D misses
across the whole writer. Each column takes its own median.

| Output | Input | Fold | Symbols + names | .rela.text | .rela.data | Total | BE_STAL | L1D misses |
|---|---|---:|---:|---:|---:|---:|---:|---:|
| mapped | raddbg | 515.4 → 458.5 | 471.1 → 258.2 | 223.9 → 141.1 | 41.4 → 35.1 | 2066.0 → 1711.1 | 11.251 → 9.664 | 197.6 → 196.9 |
| mapped | sqlite3 | 131.4 → 100.7 | 81.6 → 75.4 | 43.5 → 10.5 | 8.7 → 2.8 | 340.6 → 267.0 | 1.127 → 0.930 | 37.5 → 36.9 |
| mapped | radbin | 75.4 → 64.6 | 36.7 → 34.1 | 20.8 → 8.6 | 5.3 → 2.6 | 188.9 → 156.3 | 0.701 → 0.517 | 22.0 → 21.9 |
| mapped | lnk | 122.2 → 105.0 | 89.0 → 68.7 | 29.4 → 9.1 | 4.7 → 2.6 | 325.8 → 266.6 | 1.341 → 1.009 | 36.9 → 36.1 |
| slab | raddbg | 494.6 → 421.3 | 470.0 → 265.7 | 215.0 → 70.9 | 30.3 → 20.0 | 1473.1 → 1035.9 | 6.645 → 4.344 | 131.8 → 130.9 |
| slab | sqlite3 | 130.7 → 98.5 | 84.2 → 74.1 | 43.2 → 8.6 | 8.7 → 2.7 | 335.3 → 253.1 | 1.082 → 0.807 | 35.3 → 34.5 |
| slab | radbin | 71.1 → 63.7 | 34.5 → 33.7 | 19.4 → 6.4 | 4.1 → 1.6 | 167.2 → 145.3 | 0.546 → 0.408 | 19.9 → 19.9 |
| slab | lnk | 118.5 → 98.2 | 95.2 → 77.0 | 29.0 → 7.4 | 4.5 → 2.1 | 315.1 → 250.0 | 1.259 → 0.876 | 34.9 → 34.0 |

On raddbg mapped output, total cycles fall 17.2%, with middle halves of 2.056–2.078M
and 1.695–1.733M. BE_STAL falls 14.1%. The combined name, symbol and final packing
interval falls from 735k to 434k cycles. A breakdown of the tradeoff follows.

| Mapped raddbg | Instructions (k) | L1D misses (k) | BE_STAL (M) |
|---|---:|---:|---:|
| Fold | 651 → 686 | 58.8 → 59.2 | 2.088 → 1.809 |
| Symbols + names | 511 → 533 | 10.5 → 9.6 | 3.265 → 1.376 |
| .rela.text | 648 → 127 | 22.4 → 22.2 | 0.386 → 0.843 |
| .rela.data | 134 → 32 | 5.5 → 5.5 | 0.163 → 0.208 |
| Bulk sections | 70 → 70 | 65.6 → 65.6 | 4.095 → 4.131 |

The name copies and folding take more instructions yet finish sooner. Vector packing
saves 624k instructions across the two streams. It exposes **more** backend stalls on
mapped output. Most of the net reduction comes from prefetching and copying names.
The difference is smaller in the warm trace. The diagnostic runs on
[base](profile/raddbg.stages) and [head](final/raddbg.stages), respectively 21 and 17
repetitions, show 1.375M → 0.780M stalls for names, 2.349M → 2.224M for folding and
0.554M → 0.997M for final packing. This helps explain why the stock trace sees a
smaller stall saving than cold processes.

On slabs, raddbg total user cycles fall 29.7% and BE_STAL falls 34.6%. File handoff
still takes 1,437 → 1,427 µs of counter enabled time, mostly in the kernel.
On the mapped path it is under a microsecond in both versions. These are two
different ways to produce a file, with very different costs outside the measured
user cycles. The patch changes neither protocol.

## Repeated table emission

As a check on sustained work, I used two [diagnostic builds](scripts/pulse.patch)
on raddbg. Each process reached the final symbol and relocation tables normally,
spent 150 ms in the preceding frame measurement and emitted the same tables and
tail 4,097 times into the same slab. The interval excludes folding and file output.
The input has 3,913 internal symbols including index zero, and 43,672 final text
and data relocations. All 22 output files matched stock. The first interval has
one invocation and includes the initial accesses and probe overhead. Later ones
have much warmer data than real compiles.

These are [medians](pulse.tsv) of the per-invocation values over [11 pairs](energy/pulse.tsv).
All 11 pairs used fewer cycles and less time in each interval.

| Interval | Cycles (k) | Instructions (k) | Time (µs) | Package energy (µJ) |
|---|---:|---:|---:|---:|
| First | 726.4 → 372.5 | 1,298 → 692 | 132.79 → 69.04 | below update interval |
| Next 64 | 238.9 → 171.0 | 1,297 → 692 | 43.14 → 30.84 | 2,035 → 1,389 |
| Next 1,984 | 226.2 → 169.7 | 1,297 → 692 | 41.48 → 30.88 | 1,881 → 1,389 |
| Last 2,048 | 225.0 → 168.8 | 1,297 → 692 | 41.40 → 30.85 | 1,879 → 1,361 |

The last two intervals are similar. The median of each run's package energy divided
by time in the final interval is 45.22 → 43.82 W. The package counter includes every
core and the rest of the package. Its value changed in just one of 22 first intervals.
It cannot measure the energy of one table write. This loop supplies no estimate of
the end-to-end compile saving.

## Whole-command counters

These [12 pairs per unit](command/) use each arm's single unpadded buster-cc executable
built on benchpress, a reused tmpfs destination per unit and a fresh process for each
measurement. They alternate the arm that starts. The [run](logs/head-command.log)
used `perf stat`, with 100% running time on all five events. The [summary](command.tsv)
includes paired differences. Each entry here is a median in millions. Total cycles are
summed within a process before taking the median. BE_STAL is raw event `0x100001ea0:u`.

| Input | User instructions | User cycles | Kernel cycles | Total cycles | User BE_STAL |
|---|---:|---:|---:|---:|---:|
| raddbg | 506.069 → 505.497 | 165.690 → 165.620 | 23.122 → 23.593 | 188.613 → 189.199 | 295.482 → 291.971 |
| SQLite | 105.897 → 105.852 | 46.515 → 46.568 | 3.462 → 3.561 | 49.998 → 50.166 | 46.690 → 45.904 |
| radbin | 131.439 → 131.403 | 47.581 → 47.389 | 8.171 → 8.097 | 55.728 → 55.549 | 65.787 → 65.040 |
| lnk | 162.446 → 162.421 | 62.249 → 62.280 | 9.245 → 9.285 | 71.590 → 71.500 | 75.527 → 74.574 |

Instructions fall in all 48 pairs. The paired median saving for raddbg is 571,405
instructions. User cycles move both ways, with the head lower in six of 12 pairs
on each unit. On raddbg kernel cycles are higher in ten pairs and the total by arm
medians is up 0.31%. Each input's middle half of paired total-cycle changes includes
zero. This comparison uses one copy of each executable, with a different link
environment from the [placement sweep](COLD.md). Use the sweep to judge wall time.
