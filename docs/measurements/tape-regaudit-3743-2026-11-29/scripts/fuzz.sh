#!/bin/bash
# fuzz.sh PLAIN AUDIT FIRST COUNT [FUNCTIONS]: COUNT seeds from FIRST of regfuzz, each compiled by the plain harness
# PLAIN (the product's generator) and by clang -O0 -fwrapv, run and compared; the audit harness AUDIT's findings for
# the same unit are kept. A seed whose outputs differ keeps its files in fuzz/; the summary goes to stdout.
W=$(cd "$(dirname "$0")" && pwd)
plain=$1; audit=$2; first=$3; count=$4; functions=${5:-40}
clang=$(ls -d ~/.cache/buster/benchpress-clang/*/bin | head -1)/clang
mkdir -p "$W/fuzz" && cd "$W/fuzz"
same=0; different=0; bails=0; errors=0
for ((seed = first; seed < first + count; seed += 1)); do
    c=fz$seed
    "$W/bin/regfuzz" $seed $functions $c || { errors=$((errors + 1)); continue; }
    if ! "$W/bin/regaudit-$plain" --pic-only -o $c.tape.o $c.c > $c.plain.log 2>&1; then bails=$((bails + 1)); echo "seed $seed: plain harness: $(tail -3 $c.plain.log | tr '\n' ' ')"; continue; fi
    "$W/bin/regaudit-$audit" --pic-only -o /dev/null $c.c > $c.audit.log 2>&1
    "$clang" -O0 -fwrapv -w -c $c.c -o $c.clang.o && "$clang" -O0 -fwrapv -w -c ${c}_main.c -o ${c}_main.o || { errors=$((errors + 1)); continue; }
    "$clang" $c.tape.o ${c}_main.o -o $c.tape.exe && "$clang" $c.clang.o ${c}_main.o -o $c.clang.exe || { errors=$((errors + 1)); continue; }
    timeout -k 2 10 ./$c.tape.exe > $c.tape.out 2>&1; timeout -k 2 10 ./$c.clang.exe > $c.clang.out 2>&1
    grep -h "^regcheck" $c.audit.log | cut -d: -f2 | sort | uniq -c | sed "s/^/seed $seed check /" >> checks.txt
    grep -h "^regcheck" $c.audit.log | grep -v "handed out" | sed "s/^/seed $seed /" >> findings.txt
    if cmp -s $c.tape.out $c.clang.out; then
        same=$((same + 1)); rm -f $c.* ${c}_main.*
    else
        different=$((different + 1)); echo "seed $seed: DIFFERENT: $(diff $c.tape.out $c.clang.out | head -4 | tr '\n' ' ')"
    fi
done
echo "fuzz: seeds $first..$((first + count - 1)): $same same, $different different, $bails bailed, $errors errors"
