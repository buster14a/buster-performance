#!/bin/bash
# chain3.sh: a control: main with the change's test alone (test.patch), whose check is main's at other addresses; then
# the gate over main, the control and the change, 7 rounds.
cd ~/buster-fast-bench/3453-debug-claude-fable || exit 1
./mk.sh control test.patch gate.patch
./gate.sh g3 7 main control order
echo done > chain3.status
