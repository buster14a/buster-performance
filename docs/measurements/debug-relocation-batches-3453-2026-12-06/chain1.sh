#!/bin/bash
# chain1.sh: main's tree and the change's, each with the gate, then the gate, 7 rounds.
cd ~/buster-fast-bench/3453-debug-claude-fable || exit 1
./mk.sh main gate.patch
./mk.sh head head.patch gate.patch
./gate.sh g1 7 main head
echo done > chain1.status
