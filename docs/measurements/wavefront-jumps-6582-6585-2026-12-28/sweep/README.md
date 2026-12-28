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
per-copy median times after themselves. Ratios above 1 indicate longer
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
/tmp/jump-cells "$RECORD/opt"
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

## Status

Partial evidence. The two controllers are running. No gate verdict yet.
