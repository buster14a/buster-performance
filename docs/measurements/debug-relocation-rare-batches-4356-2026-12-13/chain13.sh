#!/bin/bash
# chain13.sh: the final form (change12.patch: the tenth, the second check of a failing batch with an R_X86_64_NONE
# made by foreign_debug_check_mixed_batch, so that the call graph has no cycle), with the gate, then the gate,
# 7 rounds, against main6 and vec10.
cd ~/buster-fast-bench/4356-claude || exit 1
./mk.sh vec12 change12.patch
./gate.sh g13 7 main6 vec10 vec12
echo done > chain13.status
