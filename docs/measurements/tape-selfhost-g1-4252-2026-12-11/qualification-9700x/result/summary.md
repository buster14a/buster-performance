## Self-host qualification

PASS: 49 units; 14 smoke commands; 5 probes; 10 byte comparisons; 10 executable runs.

| Phase | Wall seconds |
| --- | ---: |
| Sequential unit compilation | 2.168 |
| Host link | 0.221 |
| Stage 2 smoke | 82.266 |
| Probe compilation, comparison and execution | 0.359 |
| Total | 85.020 |

Stage 1: 98379816 bytes. Stage 2: 130073728 bytes. Per-command time, peak RSS and exit status are in `timings.tsv`.

This is probe-output equivalence, not a full stage-2/stage-3 compiler-binary fixed point or Tier 1 qualification.
