## Self-host qualification

PASS: 45 units; 14 smoke commands; 5 probes; 10 byte comparisons; 10 executable runs.

| Phase | Wall seconds |
| --- | ---: |
| Sequential unit compilation | 36.799 |
| Host link | 0.995 |
| Stage 2 smoke | 703.751 |
| Probe compilation, comparison and execution | 1.344 |
| Total | 742.899 |

Stage 1: 232186760 bytes. Stage 2: 128952168 bytes. Per-command time, peak RSS and exit status are in `timings.tsv`.

This is probe-output equivalence, not a full stage-2/stage-3 compiler-binary fixed point or Tier 1 qualification.
