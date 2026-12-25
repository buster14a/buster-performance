#!/bin/bash
# The lanes' build and its base, each at four places of its code: Firefox, ClickHouse and TensorFlow, with their stages (#6429)
set -u
cd ~/buster-fast-bench/6363-claude/four || exit 1
export EXCLUSIVE_OWNER=claude-6429 EXCLUSIVE_TITLE="Linker: lanes for links from archives (#6429)" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/6429
here=$PWD; suite=$(realpath ../suite); room=/dev/shm/four-6429; mkdir -p $room; : > four.txt; rm -f stages-*
hold() { ~/buster-fast-bench/exclusive.sh systemd-run --user --scope --quiet -p Delegate=yes bash ../contain/contain.sh 105 "$@" >> four.txt 2>&1; }
end() { rm -f $room/out; rmdir $room; echo "finished: $1" >> four.txt; exit; }
# Every executable once, before anything is timed: its version, and hello, which runs.
hold bash -c 'ulimit -c 0; cd ../lanes/there; line=$(sed -n "s/^hello [^ ]* //p" cases); for b in base head; do for p in 0 1 2 3; do l="$1/$b/p$p/buster-ld"; "$l" --version > /dev/null && "$l" $line -o "$2/out" && test "$("$2/out")" = hello || { echo "trial of $b p$p failed"; exit 1; }; done; done; echo "trial: all eight run"' _ $here $room || end "the trial failed"
sleep 15
rounds() { # LINK ROUNDS HOLD
    hold bash -c '
        ulimit -c 0; cd "$1/$2-release" || exit 1; start=$(date +%s); log="$5/stages-$2"
        "$5/base/p0/buster-ld" @rsp -o "$6/out" || exit 1
        for r in $(seq "$3"); do
            # Each of the eight once, in an order that is new each round.
            for a in $(printf "%s\n" base/p0 base/p1 base/p2 base/p3 head/p0 head/p1 head/p2 head/p3 | shuf --random-source=<(yes "$2 $4 $r")); do
                echo "== $4 $r $a" >> "$log"; "$5/$a/buster-ld" @rsp --time -o "$6/out" >> "$log" 2>&1 || { echo "$a failed on $2: $?"; exit 1; }
            done
            now=$(date +%s); if [ $(( (now - start) * (r + 1) / r )) -gt 92 ]; then break; fi
        done; echo "$2, hold $4: $r rounds in $(( $(date +%s) - start )) s"' _ $suite $1 $2 $3 $here $room || end "$1 failed"
    rm -f $room/out; sleep 25; }
for h in 1 2; do rounds firefox 14 $h; done
for h in 1 2 3; do rounds clickhouse 3 $h; rounds tensorflow 2 $h; done
rounds tensorflow 2 4
end "all rounds"
