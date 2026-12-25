#!/bin/bash
# Two holds for links that load little of 2 to 20 MB of index, and one for Firefox's stages (#6429)
cd ~/buster-fast-bench/6363-claude/lanes || exit 1
export EXCLUSIVE_OWNER=claude-6429 EXCLUSIVE_TITLE="Linker: lanes for links from archives (#6429)" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/6429
here=$PWD; c=$(realpath ../suite)/clang-release; room=/dev/shm/lanes-6429c; mkdir -p $room; : > large.txt
hello=$(sed -n 's/^hello [^ ]* //p' there/cases)
for size in 2000 2500 3000 4000 5000 6000 8000 12000; do
    list=$(awk -v most=$((size * 1000)) '{ if (sum + $1 <= most) { sum += $1; print $2 } }' there/archives | tr '\n' ' ')
    index=$(awk -v most=$((size * 1000)) '{ if (sum + $1 <= most) sum += $1 } END { print int(sum / 1000) }' there/archives)
    echo "sparse-${index}k $c $hello $list"
done | awk '!seen[$1]++' > there/large-sparse
awk '{ print $1, NF }' there/large-sparse >> large.txt
for n in 1 2; do ~/buster-fast-bench/exclusive.sh timeout -k 5 100 ./pair 400 $room/out $here/ld-base $here/ld-1500 there/large-sparse >> large.txt 2>&1; sleep 20; done
rm -f firefox-stages
~/buster-fast-bench/exclusive.sh timeout -k 5 100 bash -c 'cd "$1/../suite/firefox-release"; ulimit -c 0; for r in $(seq 1 24); do for b in base head head base; do echo "== $b" >> "$1/firefox-stages"; "$1/ld-int-$b" @rsp --time -o "$2/out" >> "$1/firefox-stages" 2>&1 || exit 1; done; done' _ $here $room >> large.txt 2>&1
rm -f $room/out; rmdir $room
echo finished >> large.txt
