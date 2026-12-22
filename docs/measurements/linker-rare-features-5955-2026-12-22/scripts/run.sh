#!/bin/bash
D=$HOME/buster-fast-bench/5955-claude; cd $D
export EXCLUSIVE_OWNER=claude-5955 EXCLUSIVE_TITLE="Linker: recover the regression since #4871 (#5955)" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/5955
X=~/buster-fast-bench/exclusive.sh
if [ ! -d trees/self ]; then mkdir -p trees; git clone -q --no-checkout --depth 1 https://github.com/buster14a/buster trees/self; fi
(cd trees/self && git fetch -q --depth 1 origin fe606dc70c9dcefaac26b3fd87522a5acd6368c0 && git checkout -q --detach FETCH_HEAD)
R=inputs/raddebugger; git init -q $R; (cd $R && git fetch -q --depth 1 https://github.com/EpicGamesExt/raddebugger 5b0d5f67a46af5fffa52322e95a116dabf393103 && git checkout -q --detach FETCH_HEAD)
(cd trees/self && $X timeout -k 15 600 ./build.sh --config Release) > logs/self.log 2>&1; echo "self $?"
$X timeout -k 5 110 scripts/prep-rad.sh > logs/rad.log 2>&1; echo "rad $?"
mkdir -p inputs/hello; printf '#include <stdio.h>\nint main(void) { puts("hello"); return 0; }\n' > inputs/hello/hello.c
$X clang -O2 -c inputs/hello/hello.c -o inputs/hello/hello.o; echo "hello $?"
for h in 1 2; do for b in old base h2 h3; do cp --reflink=never bin/$b bin/$b$h; done; done
python3 scripts/lists.py $D buster-link-command.txt; ls lists | wc -l
while read -r i h r p; do $X timeout -k 5 115 scripts/hold.sh $i $h warm $r $p 95 > logs/$i.$h.log 2>&1; echo "$i $h $?"; sleep 2; done < queue/q
$X timeout -k 5 110 scripts/perf.sh > logs/perf.log 2>&1; echo "perf $?"
echo finished
