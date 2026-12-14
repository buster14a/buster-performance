#!/bin/bash
# wait.sh LOG: wait for a benchpress log under int/ to finish (its "load after" line), then print its figures
log=$1
while true; do out=$(timeout 40 tailscale ssh david@benchpress "grep -c '^load after' ~/buster-fast-bench/3743-claude/int/$log 2>/dev/null" 2>/dev/null); [ "$out" = "1" ] && break; sleep 40; done
timeout 40 tailscale ssh david@benchpress "cd ~/buster-fast-bench/3743-claude/int && grep -v 'exclusive.sh\|  title:\|  link:' $log | grep -E '^==|cycles:u|instructions:u|branch-misses|elapsed|codegen cycles' | cut -c1-210"
