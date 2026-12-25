#!/bin/bash
# Two short holds: the small links with many rounds, with two thresholds (#6429)
cd ~/buster-fast-bench/6363-claude/lanes || exit 1
export EXCLUSIVE_OWNER=claude-6429 EXCLUSIVE_TITLE="Linker: lanes for links from archives (#6429)" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/6429
here=$PWD; mkdir -p /dev/shm/lanes-6429b; : > pair2.txt
awk '{ n = 0; for (i = 3; i <= NF; i++) n += ($i ~ /\.a$/); print $1, n, "archives" }' there/small >> pair2.txt
for t in 200 350; do ~/buster-fast-bench/exclusive.sh timeout -k 5 100 ./pair 220 /dev/shm/lanes-6429b/out $here/ld-base $here/ld-$t there/small >> pair2.txt 2>&1; sleep 15; done
rm -f /dev/shm/lanes-6429b/out; rmdir /dev/shm/lanes-6429b
echo finished >> pair2.txt
