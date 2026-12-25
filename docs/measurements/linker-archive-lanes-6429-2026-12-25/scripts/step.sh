#!/bin/bash
# The lane change just below and just above its step, by the final build at four places; and TensorFlow's instructions (#6429)
set -u
cd ~/buster-fast-bench/6363-claude/lanes || exit 1
export EXCLUSIVE_OWNER=claude-6429 EXCLUSIVE_TITLE="Linker: lanes for links from archives (#6429)" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/6429
here=$PWD; c=$(realpath ../suite)/clang-release; room=/dev/shm/step-6429; mkdir -p $room; : > step.txt
end() { rm -f $room/out; rmdir $room; echo "finished: $1" >> step.txt; exit; }
hello=$(sed -n 's/^hello [^ ]* //p' there/cases)
while read -r name list; do echo "$name $c $hello $list"; done < step/archives > there/step
hold() { ~/buster-fast-bench/exclusive.sh timeout -k 5 105 bash -c "$@" >> step.txt 2>&1; }
hold 'ulimit -c 0; for b in base head; do for p in 0 1 2 3; do l="$1/step/$b/p$p/buster-ld"; while read -r name folder rest; do cd "$folder" && "$l" $rest --time -o "$2/out" 2> "$2.log" && test "$("$2/out")" = hello || { echo "trial of $b p$p failed"; exit 1; }; [ $p = 0 ] && echo "$b $name: $(head -n 1 "$2.log")"; done < "$1/there/step"; done; done; rm -f "$2.log"; echo "trial: all eight run"' _ $here $room || end "the trial failed"
sleep 15
for h in 1 2; do hold 'for p in 0 1 2 3; do echo "hold $3, place $p"; "$1/pair" 380 "$2/out" "$1/step/base/p$p/buster-ld" "$1/step/head/p$p/buster-ld" "$1/there/step" || exit 1; done' _ $here $room $h || end "a pair failed"; sleep 20; done
hold 'ulimit -c 0; cd "$3/tensorflow-release"; for r in 1 2 3 4 5 6; do for b in base head; do perf stat -x, -e instructions:u,instructions:k "$1/../four/$b/p0/buster-ld" @rsp -o "$2/out" 2> "$2.perf" || { echo "tensorflow failed"; cat "$2.perf"; exit 1; }; echo "tensorflow $b $(cut -d, -f1 "$2.perf" | tr "\n" " ")"; done; done; rm -f "$2.perf"' _ $here $room $(realpath ../suite) || end "perf failed"
end "all"
