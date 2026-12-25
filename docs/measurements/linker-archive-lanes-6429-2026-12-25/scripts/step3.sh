#!/bin/bash
# Where the step has to be: links that load nothing, just below and above 4.5 MiB, final build against base at four
# places, two holds (#6429)
set -u
cd ~/buster-fast-bench/6363-claude/lanes || exit 1
export EXCLUSIVE_OWNER=claude-6429 EXCLUSIVE_TITLE="Linker: lanes for links from archives (#6429)" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/6429
here=$PWD; c=$(realpath ../suite)/clang-release; room=/dev/shm/step3-6429; mkdir -p $room; : > step3.txt
end() { rm -f $room/out; rmdir $room; echo "finished: $1" >> step3.txt; exit; }
hello=$(sed -n 's/^hello [^ ]* //p' there/cases); while read -r name list; do echo "$name $c $hello $list"; done < step/archives3 > there/step3
~/buster-fast-bench/exclusive.sh timeout -k 5 60 bash -c 'ulimit -c 0; for b in base head; do for p in 0 1 2 3; do l="$1/final/$b/p$p/buster-ld"; while read -r name folder rest; do cd "$folder" && "$l" $rest --time -o "$2/out" 2> "$2.log" && test "$("$2/out")" = hello || { echo "trial of $b p$p failed"; exit 1; }; [ $p = 0 ] && echo "$b $name: $(head -n 1 "$2.log" | sed "s/.*on/on/")"; done < "$1/there/step3"; done; done; rm -f "$2.log"; echo "trial: all eight run"' _ $here $room >> step3.txt 2>&1 || end "the trial failed"
for h in 1 2; do ~/buster-fast-bench/exclusive.sh timeout -k 5 110 ./pair4 470 $room/out $here/final/base $here/final/head there/step3 >> step3.txt 2>&1 || end "hold $h failed"; sleep 20; done
end "all"
