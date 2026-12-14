#!/bin/bash
# variants.sh FIRST COUNT HARNESS...: regfuzz seeds (40 functions each, the record's generator) compiled by clang
# 23.1 -O0 -fwrapv and by each plain harness, linked with the same driver, run and compared. A seed where any
# harness differs prints one row: S same, D different, X crashed or timed out, B no object. The files of such a seed
# stay in var/.
W=$(cd "$(dirname "$0")" && pwd)
first=$1; count=$2; shift 2
clang=$(ls -d ~/.cache/buster/benchpress-clang/*/bin | head -1)/clang
mkdir -p "$W/var" && cd "$W/var"
declare -A total
for ((seed = first; seed < first + count; seed += 1)); do
    c=fz$seed
    "$W/bin/regfuzz" $seed 40 $c
    "$clang" -O0 -fwrapv -w -c $c.c -o $c.clang.o && "$clang" -O0 -fwrapv -w -c ${c}_main.c -o ${c}_main.o && "$clang" $c.clang.o ${c}_main.o -o $c.clang.exe || { echo "seed $seed: clang failed"; continue; }
    timeout -k 2 10 ./$c.clang.exe > $c.clang.out 2>&1
    row=""; any=0
    for v in "$@"; do
        if "$W/bin/regaudit-$v" --pic-only -o $c.$v.o $c.c > /dev/null 2>&1 && "$clang" $c.$v.o ${c}_main.o -o $c.$v.exe; then
            timeout -k 2 10 ./$c.$v.exe > $c.$v.out 2>/dev/null; rc=$?
            if [ $rc -ne 0 ]; then r=X; elif cmp -s $c.$v.out $c.clang.out; then r=S; else r=D; fi
        else
            r=B
        fi
        [ $r != S ] && any=1
        total[$v$r]=$(( ${total[$v$r]:-0} + 1 ))
        row="$row $v=$r"
    done
    if [ $any = 1 ]; then echo "seed $seed:$row"; else rm -f $c.* ${c}_main.*; fi
done
for v in "$@"; do echo "total $first..$((first + count - 1)) $v: same ${total[${v}S]:-0} different ${total[${v}D]:-0} crashed ${total[${v}X]:-0} no-object ${total[${v}B]:-0}"; done
