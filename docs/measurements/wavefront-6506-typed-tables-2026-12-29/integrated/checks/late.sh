#!/bin/bash
set -euo pipefail
export LC_ALL=C
touch a.c b.c c.c
cat >pre <<'EOF'
#include "a.c"
#include "b.c"
#include "c.c"
int earlier(int *);
extern int items[3]; typedef int Later;
struct Foo;
static int mid(int);
static int side(int);
static int mid(int x) { extern int earlier(int *); extern int after(int *); return x + 1; }
static int side(int x) { return x * 2; }
EOF
for c in items alias scalar fn;do
    cp pre "$c.c"
    case $c in
        items) echo 'int after(int p[sizeof items]);';;
        tag) echo 'int after(int p[sizeof(struct Foo)]);';;
        alias) echo 'int after(Later*);';;
        scalar) echo 'int after(int*);';;
        fn) echo 'int after(int p[3]);';;
    esac >>"$c.c"
    echo 'int f(int x){ return mid(side(x)); }' >>"$c.c"
    clang -std=c17 -w -c "$c.c" -o ref.o
    for t in 0 16 256;do
        a=()
        if [[ "$t" != 0 ]];then a+=(--tile-target "$t");fi
        for mode in good bad;do
            unset DROP_KNOWN
            if [[ "$mode" == bad ]];then export DROP_KNOWN=1;fi
            name="$c-$mode-$t"
            rc=0
            ./buster-cc -std=c17 -c -O0 -w "${a[@]}" "$c.c" -o "$name.o" 2>"$name.log" || rc=$?
            echo "$name rc=$rc $(paste -sd ' ' "$name.log" |cut -c1-300)"
        done
    done
done
