## Self-host qualification

PASS: 49 units; 14 smoke commands; 5 probes; 10 byte comparisons; 10 executable runs.

| Phase | Wall seconds |
| --- | ---: |
| Sequential unit compilation | 9.918 |
| Host link | 0.470 |
| Stage 2 smoke | 653.260 |
| Probe compilation, comparison and execution | 1.287 |
| Total | 664.942 |

Stage 1: 94798456 bytes. Stage 2: 130046688 bytes. Per-command time, peak RSS and exit status are in `timings.tsv`.

This is probe-output equivalence, not a full stage-2/stage-3 compiler-binary fixed point or Tier 1 qualification.
