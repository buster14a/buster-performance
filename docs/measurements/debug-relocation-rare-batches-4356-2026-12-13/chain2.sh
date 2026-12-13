#!/bin/bash
# chain2.sh: the restructured change (change2.patch: the common batch as main's, the NONE lanes compressed only in a
# batch that has one, the first section of strings straight-line) with the gate, then the gate, 7 rounds, against main,
# the control and the first form (change.patch).
cd ~/buster-fast-bench/4356-claude || exit 1
./mk.sh vec2 change2.patch
./gate.sh g2 7 main control vec vec2
echo done > chain2.status
