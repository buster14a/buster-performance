#!/bin/bash
# gate.sh GATE: one of wf_gates' gates on the fix's tree, inside one hold of the lock.
set -u
cd "$(dirname "$0")/head"
gate=${1:?a gate}
mkdir -p ../results/gates
./build/wf_gates --only "$gate" > "../results/gates/$gate.txt" 2>&1
status=$?
echo "wf_gates --only $gate exit $status" >> "../results/gates/$gate.txt"
exit $status
