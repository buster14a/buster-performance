#!/bin/bash
# The record's tables from results/INPUT/{1t,mt}.tsv (steps.c's summaries): medians in milliseconds.
# usage: table.sh RESULTS_DIR
cd "$1" || exit 1
v() { awk -F'\t' -v c="$2" -v k="$3" '$1 == c && $2 == k { print $3; f = 1 } END { if (!f) print 0 }' "$1"; }
for mode in 1t mt; do
    echo "| Input ($mode) | default | both steps | CIE pooling | string merging | the steps' share | as maps (probe) | default + maps | both steps over that |"
    echo "| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |"
    for i in synth_o synth_g buster_self synthcpp_o synthcpp_g; do
        f=$i/$mode.tsv; [ -s $f ] || continue
        awk -v i=$i -v d=$(v $f default wall) -v e=$(v $f equal wall) -v u=$(v $f equal dedup-unwind) -v s=$(v $f equal merge-strings) -v p=$(v $f probe probe) \
            'BEGIN { printf "| %s | %.1f | %.1f | %.1f | %.1f | %.0f%% | %.2f | %.1f | %.2fx |\n", i, d, e, u, s, 100 * (u + s) / e, p, d + p, e / (d + p) }'
    done
    echo
    echo "| Probe step ($mode), ms | select | merge | mark | symbols | section fixups | CIEs | CIE pointers |"
    echo "| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |"
    for i in synth_o synth_g buster_self synthcpp_o synthcpp_g; do
        f=$i/$mode.tsv; [ -s $f ] || continue
        printf '| %s' $i; for k in select merge mark symbols fixups cies pointers; do printf ' | %.3f' $(v $f probe probe.$k); done; echo ' |'
    done
    echo
    echo "| #4444's merge ($mode), ms | convert.debug concatenated | merged | difference | write.chunks concatenated | merged |"
    echo "| --- | ---: | ---: | ---: | ---: | ---: |"
    for i in synth_g buster_self synthcpp_g; do
        f=$i/$mode.tsv; [ -s $f ] || continue
        a=$(v $f plain-debug convert.debug); b=$(v $f default convert.debug)
        printf '| %s | %.3f | %.3f | %.3f | %.2f | %.2f |\n' $i $a $b $(echo "$b - $a" | bc -l) $(v $f plain-debug write.chunks) $(v $f default write.chunks)
    done
    echo
done
