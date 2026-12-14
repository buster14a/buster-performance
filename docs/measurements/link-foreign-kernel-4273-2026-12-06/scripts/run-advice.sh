#!/bin/bash
cd ~/buster-fast-bench/4273-opencode
while pgrep -u david -f "queue-a[2].txt" > /dev/null; do sleep 5; done
scripts/queue.sh queue-advice.txt "PR A huge page advice"
