#!/bin/bash
# variants.sh FIRST COUNT [FUNCTIONS]: regfuzz seeds compiled by clang -O0 -fwrapv and by four plain harnesses: the
# product (plain-main), the audit's leak release (fix-leak), the stale value cleared (fix-stale) and both (fix-both).
# A seed where any differs from clang prints one row: S same, D different, X crashed or timed out.
W=$(cd "$(dirname "$0")" && pwd)
first=$1; count=$2; functions=${3:-40}
clang=$(ls -d ~/.cache/buster/benchpress-clang/*/bin | head -1)/clang
mkdir -p "$W/var" && cd "$W/var"
declare -A total
for ((seed = first; seed < first + count; seed += 1)); do
    c=fz$seed
    "$W/bin/regfuzz" $seed $functions $c
    "$clang" -O0 -fwrapv -w -c $c.c -o $c.clang.o && "$clang" -O0 -fwrapv -w -c ${c}_main.c -o ${c}_main.o && "$clang" $c.clang.o ${c}_main.o -o $c.clang.exe || continue
    timeout -k 2 10 ./$c.clang.exe > $c.clang.out 2>&1
    REGAUDIT_NO_RESET=1 "$W/bin/regaudit-audit-both" --pic-only -o /dev/null $c.c 2>&1 | grep "^regcheck" | grep -v "handed out" | sed "s/^/seed $seed /" >> findings-both.txt
    row=""; any=0
    for v in plain-main fix-leak fix-stale fix-both; do
        "$W/bin/regaudit-$v" --pic-only -o $c.$v.o $c.c > /dev/null 2>&1 && "$clang" $c.$v.o ${c}_main.o -o $c.$v.exe || { row="$row $v=B"; continue; }
        timeout -k 2 10 ./$c.$v.exe > $c.$v.out 2>/dev/null; rc=$?
        if [ $rc -ne 0 ]; then r=X; elif cmp -s $c.$v.out $c.clang.out; then r=S; else r=D; fi
        [ $r != S ] && any=1
        total[$v$r]=$(( ${total[$v$r]:-0} + 1 ))
        row="$row $v=$r"
    done
    if [ $any = 1 ]; then echo "seed $seed:$row"; else rm -f $c.* ${c}_main.*; fi
done
for v in plain-main fix-leak fix-stale fix-both; do echo "total $v: same ${total[${v}S]:-0} different ${total[${v}D]:-0} crashed ${total[${v}X]:-0}"; done
