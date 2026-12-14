#!/bin/bash
# chain9.sh: the seventh form (change7.patch: one batch function made twice, the common one with no R_X86_64_NONE's
# masks and the one that takes their lanes apart cold), with the gate, then the gate, 7 rounds, against main6, vec6
# (the third form) and chain8's parts A and B.
cd ~/buster-fast-bench/4356-claude || exit 1
./mk.sh vec7 change7.patch
./gate.sh g9 7 main6 vec6 bisA bisB vec7
echo done > chain9.status
