#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")"
work=/tmp/buster-2546-6b13fa4b/resident
out=$PWD/results/resident
mkdir -p "$work" "$out"
export LC_ALL=C
unset BUSTER_ARENA_POOL BUSTER_HUGE_PAGES BUSTER_EXIT_HELPER
printf 'compiler\trun\tmark\tsnapshot\tanonymous\tstack\tcompiler_image\tother_file\tspecial\n' > "$out/rss-kib.tsv"
for tag in base columns; do
    if [[ $tag == base ]]; then
        bin=$PWD/base
    else
        bin=$PWD/columns-bin
    fi
    export XDG_CACHE_HOME=$work/cache-$tag
    mkdir -p "$XDG_CACHE_HOME"
    taskset -c 2 "$bin" -static hello.c -o "$work/reference-$tag"
    for i in 1 2 3 4 5; do
        taskset -c 2 gdb -nx -q --batch -x resident.gdb --args "$bin" --time-stages -static hello.c -o "$work/sample-$tag" > "$out/$tag-$i.log" 2>&1
        cmp "$work/reference-$tag" "$work/sample-$tag"
        [[ $("$work/sample-$tag") == hello ]]
        awk -F'\t' -v tag="$tag" -v run="$i" '$1=="smaps-kib" {print tag "\t" run substr($0,length($1)+1)}' "$out/$tag-$i.log" >> "$out/rss-kib.tsv"
    done
done
cmp "$work/reference-base" "$work/reference-columns"
