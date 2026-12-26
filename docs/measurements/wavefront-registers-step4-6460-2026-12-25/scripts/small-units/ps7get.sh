#!/bin/bash
# ps7get.sh JOB: fetches a job of ps7.sh and prints medians and means against its first arm
S=/tmp/claude-0/s/038137940478/scratchpad/step4; timeout 60 tailscale ssh david@benchpress "cd ~/buster-fast-bench/claude-6460-work; echo \"# done \$(cat $1.done 2>/dev/null)\"; cat $1.txt" 2>/dev/null > $S/bp/$1.txt; head -1 $S/bp/$1.txt; python3 $S/ps7tab.py $S/bp/$1.txt $(cat $S/bp/$1.names)
