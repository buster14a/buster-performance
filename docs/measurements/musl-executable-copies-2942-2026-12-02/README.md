# Musl executable-copy measurements for buster#2942

This record uses the frozen `preprocessor-391e729af658` musl corpus on
benchpress. The November 17 measurements provide the workload and compiler
flags. The November 30 audit gives the follow-up criteria and PMU event
definitions. [Original measurements][original] · [Evidence audit][audit]

## Natural copies

Both sets used the same executable bytes for all five files. Each set had
ten measured rounds, so the two sets recorded 100 passes and 133,600
successful timed compiles. The table shows the largest absolute paired median
across the ten file pairs in each set.

| Set | Kernel cycles | User cycles |
| --- | ---: | ---: |
| A | 0.49% | 0.27% |
| B | 0.27% | 0.49% |

In set A, copy 1 read 0.49% below copy 0 in kernel cycles, with quartiles
of −0.66% to −0.24%. It read lower in all ten rounds. In set B, copy 1 read
0.49% above copy 0 in user cycles, with quartiles of +0.41% to +0.54%. It
read higher in all ten rounds. The two sets exceed the issue's 0.1% criterion
for quiet copies. [Set A](tables/natural-a.txt) · [Set B](tables/natural-b.txt)

A separate replay compiled all 1,336 units on every one of the ten copies.
Each object matched by SHA-256 across both sets.
[Set A output digests](raw/verify-natural-a) · [Set B output digests](raw/verify-natural-b)

## PMU calibration on `aio/aio.c`

The host ran Linux `6.18.50-2-lts` and perf `7.2.9-1`. The generic
`L1-icache-load-misses:u` and explicit raw `r81:u` matched in all 160
simultaneous readings. Two byte-identical copies of the reconstructed `fin`
build read 162,118 and 135,475 at the median. The paired legacy-event delta
was −16.61%, with quartiles of −16.87% to −16.11%. For the same copies the
Zen 5 named tag-miss event `0x18e/0x18` went the other way, +0.96% paired,
and the op-cache miss event `0x28f/0x04` differed by +0.05%. The legacy counter
describes a different observable on this kernel. [Legacy event](tables/events-a-0.txt) ·
[L2 events](tables/events-a-1.txt) · [Instruction and op-cache events](tables/events-a-2.txt)

The five later per-unit probes used the same `base2` copies as the whole
corpus, after each set's eviction intervention. The table shows the largest
absolute paired median for raw `0x81` among the ten pairs per set. These are
per-process measurements of the page states at probe time.

| Unit | Set A | Set B |
| --- | ---: | ---: |
| `aio/aio.c` | 3.33% | 5.27% |
| `aio/aio_suspend.c` | 3.82% | 4.56% |
| `complex/__cexp.c` | 4.78% | 3.39% |
| `conf/sysconf.c` | 3.22% | 4.03% |
| `ipc/msgctl.c` | 3.70% | 1.95% |

All three rebuilds used the archived source revision, the matching archived
patches and Clang 23.1.4. Their SHA-256 digests differ from the November
executables. The reconstructed `base2` matches its archived start-section
address and length. `fin` and `finoff` match each other in their start and
checker section addresses and lengths, but the reconstructed start section
is 32 bytes longer than the archived `fin` section. The results characterize
these reconstructed builds. [Build identities](raw/identities.txt)

## Same-inode eviction and refault

In set A, the target and untreated control used the same compiler bytes and
the same inodes before and after the intervention. The paired kernel-cycle
gap shrank from 0.59% to 0.08%. The target's executable segment had 3,415
resident 4 KiB pages before eviction, zero immediately after eviction and
3,415 after warm-up. The control reported 3,415 pages through the eviction.
[Before](tables/refault-a-before.txt) · [After](tables/refault-a-after.txt) ·
[Eviction receipt](raw/refault-a/target-evicted.tsv)

In independent set B, the target's paired kernel-cycle gap shrank from
0.72% to 0.33%, and the user-cycle gap shrank from 0.48% to 0.02%. The target
again passed through 3,415, zero and 3,415 resident pages, while the control
stayed at 3,415 through eviction. The second kernel gap retained a residual
after rewarming. [Before](tables/refault-b-before.txt) ·
[After](tables/refault-b-after.txt) · [Eviction receipt](raw/refault-b/target-evicted.tsv)

On `aio/aio.c`, the same intervention changed the high legacy-event reading
on the first reconstructed `fin` copy. Its median dropped from 161,378 to
131,488. The unchanged `fin` copy read 134,658 before and 134,827 after.
The named tag-miss event differed by +0.65% before and −0.01% after, measured
as the control's paired delta against the target. The output hashes matched
throughout the experiment. [Legacy event before](tables/event-refault-a-before-0.txt) ·
[Legacy event after](tables/event-refault-a-after-0.txt) ·
[Eviction receipt](raw/event-refault-a/target-evicted.tsv)

Together the two corpus interventions establish a page-cache state effect for
the measured workload on benchpress. Byte identity, matching executable
addresses and equal resident-page counts after warm-up can coexist with
different timings. These tests resolve the copy effect on the reconstructed
workload. The archived November instances and their exact state are gone.

## Executable mappings

At the exit syscall of a fresh Btrfs diagnostic copy, the compiler's sampled
executable mapping had zero huge PMDs. The next `aio.c` compile had 4 MiB in
huge PMDs. Explicit collapse raised this to 8 MiB, covering the start and
checker sections, with 24 KiB of the sampled executable mapping still in
base pages near the ELF segment's end. The corresponding warmed tmpfs test
had 8 MiB in huge PMDs even with the kernel's shmem policy set to `never`.
The compiler can explicitly request collapse for later processes through its
exit helper. [Btrfs scans](raw/mappings-b) · [Tmpfs scans](raw/mappings-tmpfs)

In the timed tmpfs comparison, all five same-build copies initially used
base pages. Their largest paired medians were still 0.42% in kernel cycles
and 0.66% in user cycles. After explicit promotion, slots 0 and 2 mapped
8 MiB of code in huge PMDs, covering the start and checker sections, with
24 KiB of base pages at the tail in the sampled compile. The other three
slots retained base pages. Each promoted slot read 6.77–7.22% fewer kernel
cycles, 2.21–2.92% fewer user cycles and 86.00–86.44% fewer instruction TLB
misses than each control. These ranges use the median paired difference as
a fraction of each control's median. The experiment keeps the backing
filesystem, executable bytes, flags and inodes fixed across the blocks.
It shows the effect of explicit code-page promotion under these conditions.
[All base pages](tables/page-size-page-base.txt) ·
[Two promoted copies](tables/page-size-page-mixed.txt) · [Mapping snapshots](raw/page-size-a)

## Rule for musl PR tables

For separately built executables, use two independently created five-copy
sets with ten balanced rounds each in a matched same-base control lane.
Retain the per-set results and use the measured control spread to interpret
the change. Treat differences inside that spread as inconclusive. Use a
same-executable interleave for changes controlled by a setting. The observed
0.49% is specific to the natural runs in this record.

## Measurement design

- Whole-CPU counts use `perf stat -C 2` on CPU 4. Each unit runs on CPU 2 in a
  new process, and the original `waitall` subreaper waits through exit-helper
  teardown. Each measured corpus pass checks all 1,336 compile statuses.
  The reference order, argument list and raw events are retained per run.
- The pilot uses three copies and the five original diagnostic units, with one
  warm-up per copy and a complete six-round Williams schedule per unit. It
  counts 90 measured plus 15 warm-up launches, capped at 590 seconds under
  the machine lock. The harness stops at a failed compile, a missing event or
  a counter whose running time is below 100% as printed by perf.
- Each natural set uses five new, byte-equal executable files with distinct
  inodes on Btrfs. After validating identities, it evicts the executable
  segments and checks residency, then performs one whole-corpus warm-up per
  copy. It measures ten Williams-ordered rounds. There are two independent
  sets, with a 360-second cap per set. The process lane records user events for
  five units. The output lane replays every unit and checks object hashes across
  all five copies in each set outside the timed passes.
- The refault intervention uses paired rounds on a target and an untreated
  inode. The target is the copy with the highest median kernel cycles in its
  natural set, and the control is the middle copy by that median. A positive
  gap of at least 0.1% with a positive first quartile in the repeated
  pre-intervention block is needed to interpret a reduction. It evicts only
  the target using `POSIX_FADV_DONTNEED`, verifies each
  executable `PT_LOAD` range has zero resident pages with `mincore`, and
  repeats the warm-up and paired rounds with the same files. The check covers
  residency. Physical page numbers and PMD sizes require separate evidence.
- The `fin` and `finoff` lane compares two copies per build on `aio/aio.c`,
  40 samples per copy per group, with balanced run order. It reads the generic
  event beside explicit `r81:u` and measures the other events in two separate
  groups. Process counters have a different boundary from CPU-wide counters.
- The page-map diagnostic captures the compiler's own `smaps` at the exit
  syscall, scans its address ranges with `PAGEMAP_SCAN`, and checks collapse
  results in each aligned executable file range. The scan reports present
  base pages and huge mappings by virtual address and file offset.
  The tracer changes process timing, so these captures serve as mapping
  evidence only.
- The page-size comparison uses five fresh copies on the same tmpfs. With
  `BUSTER_EXECUTABLE_HUGE_PAGES=0` in both blocks, it first verifies that all
  five copies map their executable code with base pages and measures ten
  balanced rounds. It then requests collapse in every aligned executable
  file range for slots 0 and 2, verifying huge PMD coverage of the start
  and checker sections before and after the second timed block. The other
  three copies remain controls. Each block keeps the original whole-CPU and
  exit-helper boundary. The 420-second cap covers the entire comparison.

Every hardware build, measurement and diagnostic uses the benchpress lock
for its own run. `host.txt` and the lock logs record the machine's load and
busy processes. The table reader is the original `abstat`, with round and copy
filenames normalized by `summarize.sh`. Its bracketed values are quartiles of
paired round differences. The ten pairs in a five-file set share their copies.

## Reproduction

Place the supporting scripts, `page-pmds.c` and `page-residency.c` in an
isolated benchpress task directory. Bring
`scripts/musl-common.sh`, `scripts/tools/waitall.c`, `scripts/tools/collapse.c`
and `patches/{files-fin,files-finoff,order-fin}.patch` from the linked original
record. Prepare three worktrees at Buster
`2d817432864947a0853abd1e79879b0086fbd9b7` named `base2`, `fin` and `finoff`.
Apply `files-fin.patch` and `order-fin.patch` to `fin`, and `files-finoff.patch`
and `order-fin.patch` to `finoff`. `build-historical.sh` records the Release
builds, executable digests and ELF segments. Run the measurement commands
from that directory and keep the raw output and exit statuses together.

The initial command is `bash locked-run.sh 590 pilot pilot-a`.
`bash run-natural.sh` runs both natural sets, the unit probes and the output
checks. The 240-second refault runs use `refault refault-a natural-a 0 3` and
`refault refault-b natural-b 1 4` after the cap. The 120-second event run uses
`events events-a` and the 90-second follow-up uses
`event-refault event-refault-a`. These subcommands all use `locked-run.sh`.
Run `page-maps.sh` under the lock with a 90-second timeout and CPU 4 affinity
to build the mapping helpers and diagnose Btrfs (`mappings-b`) or tmpfs
(`mappings-tmpfs tmpfs`). Then run
`bash locked-run.sh 420 page-size page-size-a`. The raw host receipts retain
the acquisition order when lanes wait independently on the shared lock.

[original]: https://github.com/buster14a/buster-performance/tree/16010b2e0f7c774d239aa1eacb31f3ff884f388e/docs/measurements/include-asks-2873-2026-11-17
[audit]: https://github.com/buster14a/buster/blob/7d7620708c8d1553f5a73e8bb85c86c091609029/docs/executable-copy-controls.md
