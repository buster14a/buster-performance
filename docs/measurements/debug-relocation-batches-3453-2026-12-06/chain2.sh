#!/bin/bash
# chain2.sh: fields out of order kept in the common path (order.patch), with the gate, then the gate against main, 7
# rounds.
cd ~/buster-fast-bench/3453-debug-claude-fable || exit 1
./mk.sh order order.patch gate.patch
./gate.sh g2 7 main order
echo done > chain2.status
