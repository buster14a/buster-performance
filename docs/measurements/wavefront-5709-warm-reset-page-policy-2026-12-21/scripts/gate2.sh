#!/bin/bash
# gate2.sh GATE: one of wf_gates' gates on the fix's tree with the staged inputs, inside one hold of the lock.
set -u
cd "$(dirname "$0")/head"
gate=${1:?a gate}
mkdir -p ../results/gates2
./build/wf_gates --only "$gate" --inputs "$PWD/../inputs" --tmp /dev/shm/fix5709-claude/gates > "../results/gates2/$gate.txt" 2>&1
status=$?
echo "wf_gates --only $gate exit $status" >> "../results/gates2/$gate.txt"
exit $status
