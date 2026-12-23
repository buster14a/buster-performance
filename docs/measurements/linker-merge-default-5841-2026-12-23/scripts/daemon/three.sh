#!/bin/bash
cd ~/buster-fast-bench/6108-claude; for h in h1 h2 h3; do scripts/x.sh timeout -k 5 110 scripts/hold.sh $h 40 text letter fde shared constant grown > logs-$h.txt 2>&1; echo "$h exit $?"; sleep 2; done; echo finished
