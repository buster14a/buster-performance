#!/bin/bash
# chain_v3.sh PID: once the stopped queue (PID) has exited, run plan_v3.txt.
cd "$HOME/buster-fast-bench/optfam-claude" || exit 1
while kill -0 "$1" 2> /dev/null; do sleep 2; done
rm -f STOP
exec ./queue_v1.sh plan_v3.txt
