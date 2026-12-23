#!/bin/bash
# hold.sh HOLD ROUNDS EDIT...: each input's edits, main's daemon and this change's in every round, a fresh pair of daemons an edit.
# After each, both last outputs against a fresh link (but "grown", whose patched output has a layout of its own), and whether
# each daemon patches the edit: one more by --time, whose "write" line only a full link has.
D=$HOME/buster-fast-bench/6108-claude; cd $D; R=results/$1; rounds=$2; seed=$1; shift 2; mkdir -p $R; bash scripts/lines.sh $D/lines
for e in "$@"; do for i in synth_o buster_self synthcpp_g; do [ -d v/$i/$e ] || continue
    d=$(mktemp -d /dev/shm/e6108.XXXX); for a in main head; do $D/$a --daemon --socket $d/$a.sock 2>/dev/null & done
    while [ ! -S $d/main.sock ] || [ ! -S $d/head.sock ]; do sleep .01; done
    bash scripts/arms.sh $d $i $e > $d/arms; scripts/edits3 $d/arms $rounds ${seed//[a-z]/7} > $R/$i-$e.tsv; echo "$i $e exit $?" >> $R/check.txt
    while IFS=$'\t' read -r -a f; do
        if [ $e != grown ]; then env -u BUSTER_LD_SOCKET "${f[@]:5:${#f[@]}-6}" $d/fresh 2>/dev/null && cmp ${f[-1]} $d/fresh && echo "$i $e ${f[0]##*-}: a fresh link's bytes" >> $R/check.txt; fi
        cat ${f[3]} > ${f[2]}; BUSTER_LD_SOCKET=${f[1]} "${f[5]}" --time "${f[@]:6}" > $d/t 2>&1; cat ${f[4]} > ${f[2]}; BUSTER_LD_SOCKET=${f[1]} "${f[5]}" --time "${f[@]:6}" > $d/t 2>&1
        echo "$i $e ${f[0]##*-}: $(grep -q write $d/t && echo full || echo patched)" >> $R/check.txt
    done < $d/arms
    for a in main head; do $D/$a --stop --socket $d/$a.sock; done; wait; rm -r "${d:?}"
done; done
