#!/bin/bash
# cnt.sh NAME=BINARY...: sends the drivers to the 9700X and prints their counts against the first
D=buster-fast-bench/claude-6202-t4-prof; A=()
tar cf /tmp/cnt.tar -C /root/t4/pads count.sh; mkdir -p /tmp/c; rm -f /tmp/c/*
for x in "$@"; do cp ${x#*=} /tmp/c/${x%%=*}; A+=(${x%%=*}); done
cp /tmp/m1336.lst /tmp/c/; tar rf /tmp/cnt.tar -C /tmp c; gzip -1 -f /tmp/cnt.tar
cp /tmp/m1336.lst /tmp/c/ 2>/dev/null; true
tailscale ssh david@benchpress "cd ~/$D && rm -rf c && tar xzf - && rm -f count.done count.out" < /tmp/cnt.tar.gz || exit 1
tailscale ssh david@benchpress "cd ~/$D; EXCLUSIVE_OWNER=claude-6202-t4-prof EXCLUSIVE_TITLE='T4 of #6202: instruction counts, 5 s' EXCLUSIVE_LINK=https://github.com/buster14a/buster/pull/6665 nohup setsid ~/buster-fast-bench/exclusive.sh ./count.sh ${A[*]} > count.log 2>&1 < /dev/null & sleep 1; echo sent"
