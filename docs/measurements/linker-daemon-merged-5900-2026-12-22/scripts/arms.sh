#!/bin/bash
# arms.sh DIR INPUT EDIT BASE HEAD LINE VARIANTS: the arms of one edit of an input, for edits3: by main's daemon with the
# default options, and by this branch's with those and with both that merge. Each arm has its own object and output.
d=$1; i=$2; e=$3; base=$4; head=$5; mapfile -t line < <(tr ' ' '\n' < $6 | grep .); v=$7/$e; object=$(cat $v/object)
arm() { # NAME LINKER SOCKET OPTION...
    local name=$1 ld=$2 s=$3 a; shift 3; local o=$d/$i-$e-$name.o; cp $v/a.o $o
    printf '%s\t%s\t%s\t%s\t%s\t%s' $e-$name $d/$s.sock $o $v/a.o $v/b.o $ld
    for a in "$@" "${line[@]}"; do [ "$a" = "$object" ] && a=$o; printf '\t%s' "$a"; done; printf '\t-o\t%s\n' $d/$i-$e-$name.out
}
arm base-default $base b
arm head-default $head h
arm head-both $head h --merge-strings --dedup-unwind
