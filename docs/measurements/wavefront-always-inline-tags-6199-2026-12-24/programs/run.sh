#!/bin/bash
# run.sh SEED SHARD SHARDS: writes one shard of gen.py's program, builds it with clang -O0 and with the drivers in $BASE and
# $HEAD (directories with buster-wf-cc and buster-wf-opt), and prints how many functions' lines differ from clang's.
here=$(cd "$(dirname "$0")" && pwd); mkdir -p out; cd out || exit 1
n=s$1_$2; python3 "$here/gen.py" "$1" "$2" "$3" > $n.c || exit 1
clang -w -std=gnu17 -O0 $n.c -o $n.clang || { echo "$n clang failed"; exit 1; }
timeout 20 ./$n.clang > $n.want || { echo "$n clang run failed"; exit 1; }
for v in "base-cc $BASE/buster-wf-cc" "head-cc $HEAD/buster-wf-cc" "base-opt $BASE/buster-wf-opt --wf-opt -O2" "head-opt $HEAD/buster-wf-opt --wf-opt -O2" "base-O0-code $BASE/buster-wf-opt --wf-opt -O2 --bisect-fn=99999..99999" "head-O0-code $HEAD/buster-wf-opt --wf-opt -O2 --bisect-fn=99999..99999"
do
    set -- $v; t=$1; shift
    if ! "$@" -std=gnu17 -w -c $n.c -o $n.$t.o 2> $n.$t.err; then echo "$n $t REFUSED: $(head -c 300 $n.$t.err)"; continue; fi
    clang -no-pie $n.$t.o -o $n.$t 2> $n.$t.err || { echo "$n $t LINK: $(grep -c undefined $n.$t.err) undefined"; continue; }
    timeout 20 ./$n.$t > $n.$t.out; r=$?
    echo "$n $t exit $r, $(diff $n.want $n.$t.out | grep -c '^<') of $(wc -l < $n.want) differ"
done
