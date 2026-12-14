#!/bin/bash
# chain10.sh: the eighth form (change8.patch: the seventh, its batch function answering whether the batch passes and
# its caller reporting a failing one, so that no result goes through memory), with the gate, then the gate, 7 rounds,
# against main6, bisA and vec7.
cd ~/buster-fast-bench/4356-claude || exit 1
./mk.sh vec8 change8.patch
./gate.sh g10 7 main6 bisA vec7 vec8
echo done > chain10.status
