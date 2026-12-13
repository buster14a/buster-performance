#!/bin/bash
# chain4.sh: with gate.c's pattern 10 (the batches that pass on main too): main, the control (the change's test
# alone), the third form (change3b.patch, its test with changes 22 and 23) and two forms of its partial batch's
# meanings: by one masked gather (change4a.patch) and read from the last lane to the first (change4c.patch); then the
# gate, 7 rounds.
cd ~/buster-fast-bench/4356-claude || exit 1
./mk.sh main4
./mk.sh control4 test.patch
./mk.sh vec3b change3b.patch
./mk.sh vec4a change4a.patch
./mk.sh vec4c change4c.patch
./gate.sh g4 7 main4 control4 vec3b vec4a vec4c
echo done > chain4.status
