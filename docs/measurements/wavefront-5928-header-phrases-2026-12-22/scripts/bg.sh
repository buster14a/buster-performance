#!/usr/bin/env bash
# Container side: bg.sh LOG "COMMAND": as bp.sh, but waits for the lock as long as it takes; the command itself gets 115 s.
timeout 5400 tailscale ssh david@benchpress "cd ~/buster-fast-bench/4961-ceiling-claude && scripts/lock.sh timeout -k 5 115 bash -c '$2'" 2>&1 | grep -v '^exclusive.sh: \|^  title: \|^  link: ' > "out/bg_$1.log"
echo "exit ${PIPESTATUS[0]}" >> "out/bg_$1.log"
