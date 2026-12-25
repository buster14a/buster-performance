#!/bin/bash
# Where the step has to be: links that load nothing, with many small archives and with few large ones, final build against base at four
# places, two holds (#6429)
set -u
cd ~/buster-fast-bench/6363-claude/lanes || exit 1
export EXCLUSIVE_OWNER=claude-6429 EXCLUSIVE_TITLE="Linker: lanes for links from archives (#6429)" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/6429
here=$PWD; c=$(realpath ../suite)/clang-release; room=/dev/shm/step2-6429; mkdir -p $room; : > step2.txt
end() { rm -f $room/out; rmdir $room; echo "finished: $1" >> step2.txt; exit; }
clang -O2 step/pair4.c -o pair4 -lm || end "pair4 doesn't compile"
hello=$(sed -n 's/^hello [^ ]* //p' there/cases); while read -r name list; do echo "$name $c $hello $list"; done < step/archives2 > there/step2
for h in 1 2; do ~/buster-fast-bench/exclusive.sh timeout -k 5 110 ./pair4 170 $room/out $here/step/base $here/step/head there/step2 >> step2.txt 2>&1 || end "hold $h failed"; sleep 20; done
end "all"
