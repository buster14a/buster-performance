#!/bin/bash
cd ~/buster-fast-bench/5842-claude; . scripts/env5842.sh
~/buster-fast-bench/exclusive.sh timeout -k 5 110 scripts/counters5842.sh 5 100 hello_pie hello_static sqlite_o raddbg > logs/counters1.log 2>&1; echo "counters1 $?"
