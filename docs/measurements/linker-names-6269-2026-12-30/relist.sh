#!/bin/bash
# relist.sh SOURCE: makes the list of names anew from SOURCE's tree, tries the move, compiles each new file alone and accounts for every definition
M=/work; A=$1; cd $A || exit 1
python3 -I $M/table.py $A $M && build/modules --table $M/table.txt raw > $M/raw.txt || exit 1
$M/make.sh $A > $M/make.log 2>&1 || { tail -5 $M/make.log; exit 1; }
python3 -I $M/sizes.py $M/tree $M && $M/make.sh $A > $M/make.log 2>&1 && python3 -I $M/system.py $M/tree $M $M/su/sysuse && $M/make.sh $A || exit 1
grep "a circle\|without a count" $M/names.out
for r in "" "--sysroot=/glibc/r2.43-2ubuntu2.9" "--sysroot=$M/arch"; do $M/alone.sh "$r"; done; $M/account.sh $A; head -20 $M/account.out | cut -c1-220
cmp -s $M/linker.names src/buster/tools/ci/restructure.linker.names && echo "the list is the committed one" || echo "the list is another one: $(diff $M/linker.names src/buster/tools/ci/restructure.linker.names | grep -c '^[<>]') lines"
