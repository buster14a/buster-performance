#!/bin/bash
# hold.sh check|time INPUT HOLD STATE ROUNDS: one hold of the lock.
D=$HOME/buster-fast-bench/auld-claude; cd $D || exit 2; kind=$1; input=$2; hold=$3; state=$4; W=/dev/shm/auld-claude/$input; mkdir -p $W res
if [ $kind = check ]; then
    : > res/check.$input.tsv
    while IFS=$'\t' read -r -a f; do
        for ((i = 0; i < ${#f[@]}; i++)); do [ "${f[i]}" = -o ] && out=${f[i + 1]}; done; rm -f "$out"
        "${f[@]:3}" > $W/link.txt 2>&1; s=$?; [ $s = 0 ] || head -3 $W/link.txt >> res/check.err
        case $input in sqlite*) r=$(echo 'select 6*7, sqlite_version();' | timeout 20 "$out" 2>&1);; auld*) r=$(timeout 20 "$out" --version 2>&1);; *) r=$(timeout 20 "$out" 2>&1);; esac; rs=$?
        printf '%s\t%s\t%s\t%s\t%s\t%s\n' "${f[0]}" $s "$(stat -c %s "$out")" $rs "$(sha256sum <<< "$r" | cut -c1-12)" "$(sha256sum < "$out" | cut -c1-12)" >> res/check.$input.tsv
    done < lists/$input.h$hold.list
else
    o=res/$input.$state.h$hold; { date -u +%FT%TZ; cat /proc/loadavg; ps -eo psr,pcpu,etimes,comm --sort=-pcpu | head -5; grep -E '^(MemFree|MemAvailable)' /proc/meminfo; } > $o.env
    bin/linkbench lists/$input.h$hold.list 2 $5 10 95 $state $((6000 + hold)) > $o.tsv 2> $o.err; echo "linkbench exit $?" >> $o.err
fi
rm -rf /dev/shm/auld-claude
