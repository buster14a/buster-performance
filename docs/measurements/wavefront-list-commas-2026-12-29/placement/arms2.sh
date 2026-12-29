#!/bin/bash
# arms2.sh SECONDS CORPUS [COPIES]: counters of the arms in this directory (arms/ARM/PAD/buster-cc) on one corpus with -O2, interleaved, on CPU 2
cd "$(dirname "$0")" || exit 1; W=/dev/shm/c6202pf; rm -rf $W; mkdir -p $W/out; END=$((SECONDS+$1)); K=$2; N=${3:-4}; IN=$(cat inputs)
mapfile -t L < <(sed "s|@IN@|$IN|" args-$K); A=$(ls -d arms/* | xargs -n1 basename); P=$(ls arms/$(echo $A | cut -d' ' -f1))
for a in $A; do for p in $P; do for ((c = 0; c < N; c++)); do mkdir -p $W/$a-$p-$c; cp arms/$a/$p/buster-cc $W/$a-$p-$c/buster-cc; done; done; done
EV=cycles:u,instructions:u,ex_ret_brn_misp:u,ic_tag_hit_miss.instruction_cache_miss:u,cycles:k; r=0; cd $W/out
while [ $SECONDS -lt $END ]; do c=$((r % N)); for p in $P; do O=$A; [ $((r / N % 2)) = 1 ] && O=$(echo $A | tr ' ' '\n' | tac); for a in $O; do perf stat -x, -o ../st -e $EV taskset -c 2 $W/$a-$p-$c/buster-cc --wf-opt -O2 "${L[@]}" > /dev/null 2>&1 || echo "failed $a $p"; awk -F, -v k="$a $p $c" '/:[uk],/{v=v" "$1} END{print k v}' ../st; done; done; r=$((r+1)); done
echo "rounds $r"; rm -rf $W
