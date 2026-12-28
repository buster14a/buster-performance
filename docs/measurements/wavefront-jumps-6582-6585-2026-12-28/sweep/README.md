# Ryzen 7 9700X sweep of PR #6688

The [checked binaries](checks/README.md) compare head
2702e2b9a6bc69fe68cee5521e3070c0fcb6c6a0 to merge base
100934651f685136b7fdc3593431f3b2d56f5768. Every controller was sent
once using `wf_bench --sweep --clocks send` after source clearance.
The driver-specific admission queue is separate from the machine lock.
The regular runner checks the manifest, pins the workload to CPU 2
and holds the machine for one turn at a time through exclusive.sh.

Both arms cover the eight standard placements. Their code layouts
differ. A single placement cannot show the effect. Each corpus at each
placement uses fresh processes, in the order main, head, head, main,
four executable copies of a revision. The ratio compares means of
the per-copy median times when a binary runs immediately after itself. Ratios above 1 indicate longer
compile times. The harness retests any first pass over 1.01 with eight
copies of each build and 25 rounds. The retest then decides at that
placement. Only the complete `wf_bench --sweep report` verdict counts.

The raw/ directories contain sample streams and their closing receipts.
Each directory's manifest hash identifies the exact run. clocks.tsv
keeps only sweep-clock-v1 rows. holds.txt retains the turn summaries.
The numbers in cells.tsv give a breakdown per individual measurement.
Regenerate the table using the buster work tree at the reviewed commit
and the directory holding this note as RECORD.

```sh
clang -std=gnu17 -O2 -Wall -Wextra -Werror -fno-strict-aliasing -Isrc "$RECORD/cells.c" -lm -o /tmp/jump-cells
/tmp/jump-cells "$RECORD/cc"
```

The program calls the official wfs_ratio reader and checks that its
after-itself calculation agrees. Other_ratio uses each copy's median
after another executable. The control is the second main arm divided
by the first. Spread is the range of main-copy medians relative to
the fastest one. Faults and peak KiB are means of the after-itself
per-copy medians from the corresponding run. These figures describe
resource use and controls independently of the gate. First and retest
rows are separate. The program skips unmeasured placements and rejects
any supplied file without a valid matching receipt.

## Ordinary driver

[The report](cc/report.md) verified 64 placements and inputs with
18,336 timed samples, 9,168 after the same executable. Of those
64 cells, 62 finished early within the harness's bounds and two used
all 25 rounds. None required a second pass. The three holds lasted
97.79, 97.20 and 59.17 s. At entry to the second hold the runner
reported a busy gzip on CPU 12. It did not report how long that
process ran. The slowest ratio, SQLite at pad 2,112 in this hold,
was 1.0084858 (8.9381 to 9.0139 ms). Its main control was 0.99908
and its main copy spread was 0.238%. The next slowest, SQLite at pad
3,168, was 1.0080709. Both ran all 25 rounds.

The ordinary driver is within the 1% gate. At 58 of 64 placements
and inputs the measured ratio exceeded one. The arithmetic mean of
these 64 ratios, giving each cell equal weight, was 1.00314 after
the same binary and 1.00309 after another binary. The control mean
was 1.00124 and the largest individual main copy spread was 1.76%.
This does not show a compile speedup on the standard inputs. The
benefit is on the [scaling cases](../verified/final/) and in the
generated code. The [separate probe](pages/) investigates why the
new process has more minor faults. In the 9700X measurements
SQLite had about 70 additional faults per run and RAD Debugger 220,
averaging the differences in [cells.tsv](cc/cells.tsv).

## Optimizing driver superseded before admission

The first ordinary comparison ran on the reviewed head above.
Further correctness testing found that a backward jump outside a
GNU statement expression could add a temporary for an array inside.
The ordinary driver's output now failed on a 1 MiB stack where the
parent passed. The optimizer already emitted this extra copy.
Neither result here qualifies a later fix.

On that discovery the submitting session recorded [supersession](opt/clocks.tsv)
and stopped controller 001d1c57c4df9ac7.00000000 while it was
waiting for admission. This optimizing run had no holds or samples.
The two preceding clock rows have the same manifest ID and run key.
Do not resume the old controller. [Lifetime controls](../verified/lifetimes/)
include the opposite case, where a jump in the final operand can
read the previous array and the parent's ordinary driver loses it.
