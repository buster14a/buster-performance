# Independent A/A and Position Analysis for #7187

A standalone C17 reader verified the raw block logs and hold receipts directly against the frozen plan without prior result tables. All 130 locked blocks on the Ryzen 7 9700X passed verification, covering 100 A/A screens (98,000 children, 140 distinct tmpfs copies per block) and 30 position blocks (130,200 children, 12 copies per block), totaling 228,200 children. Every seal, manifest digest, placement receipt, `t7s` copy identity, launch schedule, zero-major-fault check, output check, and hardware condition (CPU 2 alone, sibling offline, 4 KiB pages, ASLR 2) matched.

## A/A screen results

Under the preplanned primary endpoint, counting a screen whenever `t7s` exceeded any of the five voting controls in 28-launch median minor faults across 25 comparisons, an identical `t7s` copy lost in **59/100 blocks** (59.00%, 95% Wilson CI 49.20% to 68.13%, `z = 1.959963984540054`). All 59 losses came from `00162.c` at `-O0` (25/100 at pad 0, 26/100 at pad 3168, and 31/100 at pad 3696), with block maxima of `+0.5` in 31 blocks and `+1.0` in 28 blocks. Both `00129.c` `--wf-opt -O2` pads gave 0/100 (0.00% to 3.70%). Losses in consecutive groups of ten (`A000` to `A099`) were 6, 6, 8, 6, 5, 5, 6, 8, 4, and 5 of 10. At pad 0, `t7s` minus non-voting `t6s` had 3 at `-1.0`, 5 at `-0.5`, 89 ties, 2 at `+0.5`, and 1 at `+1.0`.

Separately on `00129.c`, the candidate exceeded the ceiling of 138 in **0/100 blocks** (0.00% to 3.70%). The strict guard (`t7s >= t4p` or `>= t5p`) failed in **100/100 observed blocks** (96.30% to 100.00%, 99/100 at pad 1584 where `A033` drew 137.5 against 138.0, and 100/100 at pad 3696), giving 100/100 for the original full stop. Ties fail that strict rule by definition, though copies can still draw different medians.

In an exploratory restriction to the 13 direct contrasts with equal historical fixed-address counts in `startup-00162`, identical copies lost in 55/100 blocks (55.00%, 95% Wilson CI 45.24% to 64.39%).

## Position diagnostic on `00162.c`

F puts the file first, L leaves it at its original later position and S runs it alone. Across 30 matched blocks at pads 0, 3168, and 3696, the primary contrast `F - L` had paired medians of **+1.0 minor fault** at every pad, with (`+`/`0`/`-`) signs 30/0/0, 29/1/0, and 29/1/0 and preplanned two-sided exact sign-test `p` values `1.86e-9`, `3.73e-9`, and `3.73e-9` (below `0.05/3`). `S - L` gave paired medians `+1.0` (30/0/0, 29/1/0, 30/0/0). `S - F` gave paired medians `0.0` (1/29/0, 1/28/1, 1/25/4), which cannot establish zero length effect or an unchanged distribution.

## Limitations and next step

All blocks ran on one 9700X host under one kernel, C library, and ASLR regime. Independence, stationarity, and absence of bias remain working assumptions that stability checks cannot prove. The diagnostic measures neither a later-position screen rate nor a fault address. It makes no speed or object-equivalence claim.

The current gate and prior `startup-00162` stop remain unchanged. Run offline calibration on the archived raw streams before deciding on any future screen rule.

---
Agent session: mcp:740564d0-da13-4ede-8b6e-9519ab64bbf9 (T3 thread ID, private URL withheld)
Model: Google Antigravity / gemini-4-neon (thought_level=xhigh)
