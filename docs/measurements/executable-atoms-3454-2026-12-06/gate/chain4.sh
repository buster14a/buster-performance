#!/bin/bash
# chain4.sh: the dynamic links again, 15 rounds (one of them is bimodal by every compiler), then every link on 4 lanes.
cd ~/buster-fast-bench/3454-atoms-claude-fable || exit 1
rm -f chain4.status
MODES=dynamic ./gate.sh g4 15 1 2 main head4
./gate.sh g5 5 4 2-5 main head4
echo done > chain4.status
