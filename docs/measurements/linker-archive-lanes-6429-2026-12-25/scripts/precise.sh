#!/bin/bash
# One short hold: the links that load little of their archives, with many rounds (#6429)
cd ~/buster-fast-bench/6363-claude/lanes || exit 1
export EXCLUSIVE_OWNER=claude-6429 EXCLUSIVE_TITLE="Linker: lanes for links from archives (#6429)" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/6429
here=$PWD; mkdir -p /dev/shm/lanes-6429; clang -O2 lanes.c -o precise || exit 1
grep -E '^(hello-static|sparse-(99|247|497|971|1964)k) ' there/cases > there/precise
~/buster-fast-bench/exclusive.sh timeout -k 5 100 ./precise 220 /dev/shm/lanes-6429/out $here/buster-ld there/precise > precise.txt 2>&1
rm -f /dev/shm/lanes-6429/out; rmdir /dev/shm/lanes-6429
echo finished >> precise.txt
