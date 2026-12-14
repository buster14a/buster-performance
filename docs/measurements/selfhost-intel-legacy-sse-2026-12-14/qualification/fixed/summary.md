## Self-host qualification

PASS: 45 units; 14 smoke commands; 5 probes; 10 byte comparisons; 10 executable runs.

| Phase | Wall seconds |
| --- | ---: |
| Sequential unit compilation | 36.115 |
| Host link | 0.684 |
| Stage 2 smoke | 118.950 |
| Probe compilation, comparison and execution | 0.492 |
| Total | 156.249 |

Stage 1: 232206824 bytes. Stage 2: 128628768 bytes. Per-command time, peak RSS and exit status are in `timings.tsv`.

This is probe-output equivalence, not a full stage-2/stage-3 compiler-binary fixed point or Tier 1 qualification.
