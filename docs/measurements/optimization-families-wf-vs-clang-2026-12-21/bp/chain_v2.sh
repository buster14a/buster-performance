#!/bin/bash
# chain_v2.sh: once the first queue has stopped (STOP), run plan_v2.txt.
cd "$HOME/buster-fast-bench/optfam-claude" || exit 1
while pgrep -f "queue_v1.sh plan_main.txt" > /dev/null; do sleep 2; done
rm -f STOP
exec ./queue_v1.sh plan_v2.txt
