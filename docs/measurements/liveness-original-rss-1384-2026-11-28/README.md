# Peak memory on the two original Tier 1 liveness inputs

On the project Ryzen 7 9700X, the Release compiler at `a65eb9019c326c6b221304f3c32a6dfb0909df12` compiled the 32,000-operand OR expression in strict Tier 1 with 158.97 MiB peak resident memory. The original issue reported 4,046 MB. The 32,000-statement case used 429.56 MiB, compared with the original report of 4.23 GB. The historical measurements were taken on revision `ef25f566`. The present figures are one child `wait4().ru_maxrss` observation per cell. Each compile ran under the hardware lock on CPU 2.

| Source shape | Count | Tier 0 peak MiB | Strict Tier 1 peak MiB | Tier 1 increase, MiB |
| --- | ---: | ---: | ---: | ---: |
| or | 16,000 | 73.61 | 100.66 | 27.05 |
| or | 32,000 | 97.05 | 158.97 | 61.93 |
| statements | 16,000 | 109.59 | 234.75 | 125.17 |
| statements | 32,000 | 166.68 | 429.56 | 262.88 |

All eight compiles returned zero and every strict compilation reported one compiled function and zero fallbacks. Doubling the source size increased Tier 1 peak RSS by 1.58× on the expression and 1.83× on the statements. Both configurations include the same modern compiler executable and frontend. The historical compiler used five dense matrices whose storage grew with the product of the blocks and live-value counts.

The script and original C generator are included. Compile the generator using Clang -O2 as `1384-results/validate`, place the measured compiler at `baseline` and run the four `generate or|statements 16000|32000 FILE` cases in `1384-original`. Run `original.sh` there on the project host. The JSON reports contain child status, peak RSS in KiB and the full compiler arguments. Object compilation used one lane and the Zen 5 output target. The 8,000-operand AND and OR checks are included separately.

The merged representation changes and independent oracle comparisons for seven generated shapes, both tiers and 15 inputs per shape and size were also qualified on a separate host. That record includes 840 comparisons and the generator's original provenance. [Earlier verification and sources](https://github.com/buster14a/buster-performance/tree/1559655a8811a6d3c67f6da573f967bc47832e1b/docs/measurements/tier1-liveness-1384-verification-2026-11-26)
