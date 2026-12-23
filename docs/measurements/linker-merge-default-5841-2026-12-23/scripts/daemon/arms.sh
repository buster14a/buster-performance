#!/bin/bash
# arms.sh DIR INPUT EDIT: main's daemon and this change's, by default. "grown" links with --incremental, whose slack it needs
d=$1; i=$2; e=$3; D=$HOME/buster-fast-bench/6108-claude; mapfile -t line < $D/lines/line-$i; v=$D/v/$i/$e; object=$(cat $v/object)
opts=(); [ $e = grown ] && opts=(--incremental)
for arm in main head; do o=$d/$arm.o; cp $v/a.o $o; printf '%s\t%s\t%s\t%s\t%s\t%s' $i-$e-$arm $d/$arm.sock $o $v/a.o $v/b.o $D/$arm
    for a in "${opts[@]}" "${line[@]}"; do [ "$a" = "$object" ] && a=$o; printf '\t%s' "$a"; done; printf '\t-o\t%s\n' $d/$arm.out; done
