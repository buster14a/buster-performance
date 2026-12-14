## Self-host qualification

PASS: 50 units; 14 smoke commands; 5 probes; 10 byte comparisons; 10 executable runs.

| Phase | Wall seconds |
| --- | ---: |
| Sequential unit compilation | 2.379 |
| Host link | 0.232 |
| Stage 2 smoke | 83.400 |
| Probe compilation, comparison and execution | 0.369 |
| Total | 86.386 |

Stage 1: 100229048 bytes. Stage 2: 132972696 bytes. Per-command time, peak RSS and exit status are in `timings.tsv`.

This is probe-output equivalence, not a full stage-2/stage-3 compiler-binary fixed point or Tier 1 qualification.
