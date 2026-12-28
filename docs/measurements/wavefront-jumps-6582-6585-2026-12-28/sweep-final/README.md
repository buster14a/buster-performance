# Ryzen 7 9700X sweep of the corrected PR #6688

The [checked binaries](checks/README.md) compare head
214e4f725e7b9532b7b05caefb4d1026b072fa18 to merge base
0800396d67240272638ae0c0e5b7d95c96e309ba. Each controller was sent
once using `wf_bench --sweep --clocks send` after [source clearance](https://github.com/buster14a/buster/pull/6688#issuecomment-8159667021) on the
corrected PR. The previous comparison in [sweep](../sweep) used
a different head and merge base and is superseded.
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

[The 9700X report](cc/report.md) for `9c9b7e2bd19251cc` is within
the 1% gate on all 64 placements and inputs. There are 17,856 samples,
8,928 after the same executable. All 64 receipts are complete, 60 at
the bounded early stop and four at 25 rounds. No retest was needed.
The three holds ran 96.94, 92.42 and 58.44 seconds. Their clocks
account for 27, 24 and 13 measurements respectively. The controller
reported no busy process on entry.

The largest ratio was 1.0083120 on SQLite at pad 3,696, from 8.96258
to 9.03707 ms. The two main arms had ratio 0.99968 and copy spread
0.165%. The next largest was 1.0081669 on lnk at 1,056. The largest
main spread anywhere was 1.74% on ctest220 at 2,112, with a main
control of 0.98560. The control varies more there than the measured
change. The mean main control over all 64 cells was 1.00087.

Giving each cell equal weight, the arithmetic mean of head/base ratios
was 1.00143 after itself and 1.00181 after another binary. At 44 of 64
positions the change took longer. It added on average 26.2 minor faults
and 33.5 KiB of peak memory in the after-itself measurements. SQLite
averaged 17.25 extra faults across eight placements. See the [earlier
storage experiment](../verified/storage/) for the packed identifier
rows. The sweep does not isolate a cause for any individual ratio.
The benefit here is the [jump work and generated code](../verified/updated/).
These measurements do not show a general compile speedup.
