#!/bin/bash
# usage: coarse.sh LD DIR: rewrites an ordering file of one size right after each daemon link, 200 times; counts stale outputs.
LD=$1; D=$(mktemp -d -p $2); cd $D; S=/tmp/coarse-$$.s
echo 'int a(void){return 1;} int b(void){return 2;}' > so.c; clang -fPIC -ffunction-sections -c so.c
printf 'b\na\n' > r; $LD -shared so.o --symbol-ordering-file=r -o f0; printf 'a\nb\n' > r; $LD -shared so.o --symbol-ordering-file=r -o f1
$LD --daemon --socket $S & sleep 0.3; n=0
for i in $(seq 200); do if [ $((i&1)) = 0 ]; then printf 'b\na\n' > r; else printf 'a\nb\n' > r; fi; BUSTER_LD_SOCKET=$S $LD -shared so.o --symbol-ordering-file=r -o o; cmp -s o f$((i&1)) || n=$((n+1)); done
echo "$(basename $LD) on $(stat -f -c %T .): $n of 200 stale"; $LD --stop --socket $S; cd /; rm -rf $D
