#!/bin/bash
# chain1.sh: the base clone, main's tree, the control (the change's test alone) and the change, each with the gate, then
# the gate, 7 rounds.
cd ~/buster-fast-bench/4356-claude || exit 1
[ -d base ] || git clone -q https://github.com/buster14a/buster.git base || exit 1
git -C base fetch -q origin "$(cat base.commit)" || git -C base cat-file -e "$(cat base.commit)" || exit 1
./mk.sh main
./mk.sh control test.patch
./mk.sh vec change.patch
./gate.sh g1 7 main control vec
echo done > chain1.status
