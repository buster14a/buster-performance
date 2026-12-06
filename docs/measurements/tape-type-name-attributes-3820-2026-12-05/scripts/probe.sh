#!/bin/bash
# probe.sh TREE NAME FLAGS: the construct NAME after 0 to 600 empty statements (or, for main, after a function of them), compiled
# by TREE's compiler with a plain -c: the tape path's answer at every place a small unit's window of 512 tokens can end.
set -uo pipefail
. "$(dirname "$0")/common.sh"
C=$W/$1/build/compiler
D=$W/probe-$1
mkdir -p $D
run()
{
    local name=$1 flags=$2
    : > $D/$name.tsv
    for k in $(seq 0 600); do
        pad=$(head -c $k /dev/zero | tr '\0' ';')
        f=$D/$name-$k.c
        case $name in
            spec) printf 'long run(long x)\n{\n%s\n    return x + (long)sizeof(__attribute__((aligned(16))) long);\n}\n' "$pad" > $f ;;
            star) printf 'long run(long x)\n{\n%s\n    return x + (long)sizeof(long (* __attribute__((aligned(8))))(long));\n}\n' "$pad" > $f ;;
            cast) printf 'static long g(void)\n{\n    return 4;\n}\nlong run(long x)\n{\n    void* p = (void*)g;\n%s\n    return x + ((__attribute__((noinline)) long (*)(void))p)();\n}\n' "$pad" > $f ;;
            decl) printf 'long run(long x)\n{\n    void *p = (void *)0;\n%s\n    return x + (p != (void *)0 ? ((long (__attribute__((noinline)) *)(long))p)(x) : 0);\n}\n' "$pad" > $f ;;
            comma) printf 'long run(long x)\n{\n%s\n    void accept(void (*cb)(int,));\n    return x;\n}\n' "$pad" > $f ;;
            dots) printf 'long run(long x)\n{\n%s\n    long (*f)(const char* ...) = 0;\n    return x + (f != 0);\n}\n' "$pad" > $f ;;
            main) printf 'static void pad(void)\n{\n%s\n}\nint main(int argc, char **argv)\n{\n    pad();\n    return argc + (argv != 0);\n}\n' "$pad" > $f ;;
        esac
        rm -f $D/bails.txt $D/o.o
        BUSTER_TEST_TAPE_BAILS=$D/bails.txt $C -c $flags $f -o $D/o.o > /dev/null 2>&1
        status=$?
        reason=$(cut -f1 $D/bails.txt 2>/dev/null | head -1)
        by=$( [ -f $D/o.o ] && readelf -p .comment $D/o.o 2>/dev/null | grep -q 'buster tape' && echo tape || echo full)
        printf '%s\t%s\t%s\t%s\n' $k $status "$by" "${reason:-none}" >> $D/$name.tsv
        rm -f $f
    done
    echo "== $name"; cut -f2- $D/$name.tsv | sort | uniq -c
}
run "$2" "${3:-}"
