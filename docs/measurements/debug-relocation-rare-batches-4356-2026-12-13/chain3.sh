#!/bin/bash
# chain3.sh: the third form (change3.patch: the further sections' loop and a NONE batch's compressed tail out of line
# and cold, the types by a table of bits) with the gate, then the gate, 7 rounds, against main, the control and the
# second form (change2.patch).
cd ~/buster-fast-bench/4356-claude || exit 1
./mk.sh vec3 change3.patch
./gate.sh g3 7 main control vec2 vec3
echo done > chain3.status
