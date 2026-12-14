#!/bin/bash
# chain11.sh: the tenth form (change10.patch: the eighth, its common batches taking an R_X86_64_NONE's lane as a
# 4-byte field's but for the values' check, the exact form only where that fails), with the gate, then the gate,
# 7 rounds, against main6, bisA and vec8.
cd ~/buster-fast-bench/4356-claude || exit 1
./mk.sh vec10 change10.patch
./gate.sh g11 7 main6 bisA vec8 vec10
echo done > chain11.status
