#!/bin/bash
# Two short holds: the cases below 7 MB of index, then the large ones (#6429).
cd ~/buster-fast-bench/6363-claude/lanes || exit 1
export EXCLUSIVE_OWNER=claude-6429 EXCLUSIVE_TITLE="Linker: lanes for links from archives (#6429)" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/6429
here=$PWD; mkdir -p /dev/shm/lanes-6429
~/buster-fast-bench/exclusive.sh bash -c "clang -O2 lanes.c -o lanes && bash cases.sh $here/../suite $here/there && cd there && grep -vE '^(clang|godot|blender|[a-z]*-(7|19)[0-9]*k) ' cases > small && grep -E '^(clang|godot|blender|[a-z]*-(7|19)[0-9]*k) ' cases > large && timeout -k 5 90 ../lanes 25 /dev/shm/lanes-6429/out $here/buster-ld small" > sweep.txt 2>&1
sleep 30
~/buster-fast-bench/exclusive.sh timeout -k 5 100 ./lanes 10 /dev/shm/lanes-6429/out $here/buster-ld there/large >> sweep.txt 2>&1
rm -f /dev/shm/lanes-6429/out /dev/shm/lanes-6429/x; rmdir /dev/shm/lanes-6429
echo finished >> sweep.txt
