#!/bin/bash
# chain12.sh: the eleventh form (change11.patch: the tenth, its first section of strings checked as main checks it,
# the further ones only where a lane's section differs), with the gate, then the gate, 7 rounds, against main6, bisA
# and vec10.
cd ~/buster-fast-bench/4356-claude || exit 1
./mk.sh vec11 change11.patch
./gate.sh g12 7 main6 bisA vec10 vec11
echo done > chain12.status
