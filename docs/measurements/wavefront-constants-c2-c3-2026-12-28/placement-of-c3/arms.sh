#!/bin/bash
# arms.sh SECONDS: cycles and mispredictions of the arms in this directory (ARM/PAD/buster-cc) on Lua, 8 file copies an arm and pad, interleaved, on CPU 2
cd "$(dirname "$0")" || exit 1; W=/dev/shm/c6202pf; rm -rf $W; mkdir -p $W; END=$((SECONDS+$1)); L=$(ls $PWD/lua/*.c | grep -v "/luac.c$"); A=$(ls -d arms/* | xargs -n1 basename); P=$(ls arms/$(echo $A | cut -d' ' -f1))
for a in $A; do for p in $P; do for c in 0 1 2 3 4 5 6 7; do mkdir -p $W/$a-$p-$c; cp arms/$a/$p/buster-cc $W/$a-$p-$c/cc; done; done; done
EV=cycles:u,instructions:u,ex_ret_brn_misp:u,ic_tag_hit_miss.instruction_cache_miss:u,cycles:k; r=0
while [ $SECONDS -lt $END ]; do c=$((r % 8)); for p in $P; do O=$A; [ $((r % 2)) = 1 ] && O=$(echo $A | tr ' ' '\n' | tac); for a in $O; do cd $W/$a-$p-$c; perf stat -x, -o st -e $EV taskset -c 2 ./cc -c $L > /dev/null 2>&1; awk -F, -v k="$a $p $c" '/:[uk],/{v=v" "$1} END{print k v}' st; done; done; r=$((r+1)); done
echo "rounds $r"; rm -rf $W
