#!/bin/bash
# Keep the producer, capture and replay of packing directives inside unused
# inline definitions separate. Every unit checks both layouts at translation.
set -euo pipefail
export LC_ALL=C
parent=$(realpath "$1")
candidate=$(realpath "$2")
work=$(mktemp -d "${TMPDIR:-/tmp}/6506-replay.XXXXXX")
cd "$work"
trap 'echo "Failed case in $work" >&2' ERR
mkdir serial
cat >preamble.h <<'HEADER'
typedef unsigned long M;
static inline M before(M n) { return n + 1; }
#define USE(x) _Pragma(#x)
HEADER
for kind in directive operator macro; do
    case $kind in
        directive) push='#pragma pack(push,1)' pop='#pragma pack(pop)' ;;
        operator) push='_Pragma("pack(push,1)")' pop='_Pragma("pack(pop)")' ;;
        macro) push='USE(pack(push,1))' pop='USE(pack(pop))' ;;
    esac
    cat >pack.h <<HEADER
static inline M dead(M n) {
$push
  return n;
}
typedef struct { char c; M x; } Packed;
static inline M tail(M n) {
$pop
  return n;
}
typedef struct { char c; M x; } Plain;
HEADER
    for nest in direct nested; do
        if test "$nest" = nested;then
            echo '#include "preamble.h"' >replay.h
            echo '#include "pack.h"' >>replay.h
        else
            cat preamble.h pack.h >replay.h
        fi
        for n in {1..8};do
            cat >"u$n.c" <<EOF
#include "replay.h"
_Static_assert(sizeof(Packed)==9 && sizeof(Plain)==16, "replay");
M f$n(M n) { return before(n) + sizeof(Packed) * $n + sizeof(Plain); }
EOF
            clang -std=c17 -w -fsyntax-only "u$n.c"
            "$parent" -c -std=c17 -w "u$n.c" -o "serial/u$n.o"
            "$candidate" -c -std=c17 -w "u$n.c" -o "u$n.o"
            cmp "serial/u$n.o" "u$n.o"
        done
        for tile in 0 16 31 64 256 511;do
            for mode in demand full;do
                dir=$kind-$nest-$tile-$mode
                mkdir "$dir"
                flags=(-c -std=c17 -w --demand-stats)
                if [[ $mode == full ]];then flags+=(--no-demand);fi
                if [[ $tile != 0 ]];then flags+=(--tile-target "$tile");fi
                (cd "$dir"; "$candidate" "${flags[@]}" ../u*.c >stats 2>&1 || { tail -n5 stats;exit 1; }
                for i in ../serial/u*.o;do cmp "$i" "${i##*/}";done
                echo "$dir $(tail -n1 stats)")
            done
        done
    done
done
trap - ERR
cd /
rm -rf -- "$work"
