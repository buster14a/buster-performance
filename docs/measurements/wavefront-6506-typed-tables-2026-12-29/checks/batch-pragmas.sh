#!/bin/bash
# Put an ordinary replayable header before a pragma in a deferred function.
# An older --wf-pipe can lose the closing parenthesis. Use serial parent output.
set -euo pipefail
export LC_ALL=C
parent=$(realpath "$1")
candidate=$(realpath "$2")
work=$(mktemp -d "${TMPDIR:-/tmp}/check-carry-6506.XXXXXX")
cd "$work"
trap 'printf "Failed case in %s\n" "$work" >&2' ERR
cat >prefix.h <<'HEADER'
typedef unsigned long M;
typedef struct { char c; M x; } Before;
static inline int first(int n) { return n + sizeof(Before); }
HEADER
cat >cache.h <<'HEADER'
static inline M carried(M n) {
    _Pragma("pack(push, 1)")
    return n;
}
typedef struct { char c; M x; } Packed;
HEADER
printf '#buster-wf-manifest-v1\n' >jobs
for i in $(seq 1 32); do
    {
        echo '#include "prefix.h"'
        echo "int i$i(int n) {return n + $i;}"
        echo '#include "cache.h"'
        echo 'static inline int dead(int n) {'
        for ((j=0; j<i+3; j++));do echo 'n+=3; n+=5; n-=6;';done
        echo '#pragma pack(push, 2)'
        echo 'return n; }'
        echo 'typedef struct { char c; M x; } Two;'
        echo 'static inline int after(int n) { _Pragma("pack(pop)") return n; }'
        echo 'typedef struct { char c; M x; } One;'
        echo '#pragma pack(pop)'
        echo 'typedef struct { char c; M x; } Eight;'
        echo '_Static_assert(sizeof(Packed)==9 && sizeof(Two)==10 && sizeof(One)==9 && sizeof(Eight)==16,"pack");'
        echo "M answer(void){return first($i) + sizeof(Packed)*100 + sizeof(Two)*10 + sizeof(One);}"
    } >"u$i.c"
    printf 'job j%d\nsrc u%d.c\nobj out/%d.o\ndep \ntarget \n' "$i" "$i" "$i" >>jobs
    clang -std=c17 -w -fsyntax-only "u$i.c"
done
for who in parent candidate; do
    cc=${!who}
    mkdir out
    for i in $(seq 1 32); do "$cc" -c -std=c17 -w "u$i.c" -o "out/$i.o"; done
    mv out "$who"
    diff -qr parent "$who"
    for t in 256 511 4096;do
        for mode in pipe pool cache;do
            if [[ "$mode" == pipe && "$who" == parent ]];then continue;fi
            mkdir out
            flags=(-std=c17 -c -w --tile-target "$t")
            case "$mode" in
                pipe) for i in $(seq 1 32);do
                    "$cc" "${flags[@]}" --wf-pipe "u$i.c" -o "out/$i.o"
                done ;;
                pool) "$cc" "${flags[@]}" @jobs ;;
                cache) "$cc" "${flags[@]}" --no-preamble-pool @jobs ;;
            esac
            diff -qr parent out
            mv out "$who-$t-$mode"
            printf '%s %d %s OK\n' "$who" "$t" "$mode"
        done
    done
done
trap - ERR
cd /
rm -rf -- "$work"
