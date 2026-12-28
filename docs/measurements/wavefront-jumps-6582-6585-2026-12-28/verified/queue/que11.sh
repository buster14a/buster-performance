#!/bin/bash
# SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
# Copyright (c) 2026 David Gonzalez Martin. See LICENSE and LICENSING.md.
# Use the same header in adjacent units. The same macro spelling alternates
# between a genuine back edge and a forward edge. Include a literal array address.
set -eu -o pipefail; export LC_ALL=C; cd "$J"
out=$(mktemp -d "$J/queue11-XXXXXXXX"); echo "$out" >&2;cd "$out"
mkdir -p src a/inc b/inc
: >src/many.h
for n in {1..8}; do
    : >"b/inc/h$n.h"
    echo "#include <h$n.h>" >>src/many.h
done
: >a/only.h
printf '#define DEST_K top\n' >a/top.h
printf '#define DEST_K end\n' >a/end.h
printf '#define DEST_K entry\n' >a/entry.h
printf '#define DEST_K end\n' >b/top.h
printf '#define DEST_K top\n' >b/end.h
printf '#define DEST_K no_label\n' >b/entry.h
cat >src/edge.h <<'EOF'
#ifndef EDGE_H
#define EDGE_H
#define EDGE_RAW(a,b) a##b
#define EDGE_JOIN(a,b) EDGE_RAW(a,b)
#define SELECT_JUMP(x) EDGE_JOIN(DEST_##x, _here)
#endif
EOF
: >proto;: >test
pad=""
for ((i=0;i<64;i++)); do
    for target in top end; do
        id=$(printf '%s%02d' "$target" "$i")
        if [[ $target == top ]]; then expect=409;else expect=4;fi
        echo "int f_$id(int n);" >> proto
        echo "    if (f_$id(2) != $expect) return $((1+2*i+(expect==4)));" >>test
        case $((i%3)) in
            0) first='int start = sizeof *&"abc";'; jump='goto SELECT_JUMP(K);';;
            1) first='int start = sizeof *&("a" "bc"); void* ptr = &&SELECT_JUMP(K);'; jump='goto *ptr;';;
            2) first='int v[n]; v[0] = sizeof *&("abc"); int start = v[0];'; jump='goto SELECT_JUMP(K);';;
        esac
        cat > "src/u$id.c" <<EOF
#include "edge.h"
#include "many.h"
#if !__has_include(<../only.h>)
#error missed the first directory
#endif
#include <../$target.h>
int f_$id(int n)
{
    $pad
    int trips = 0, total = 0, *p = 0;
    $first
top_here:;
    int a[2] = { p ? p[1] + n : start, 7 };
    p = a;
    total = 100 * total + p[0];
    if (++trips < 2) $jump
end_here:
    return total;
}
EOF
    done
    cat >"src/bad$i.c" <<EOF
#include "edge.h"
#include "many.h"
#include <../entry.h>
int cross(int n) { $pad goto SELECT_JUMP(K); int v[n]; entry_here: return sizeof v; }
EOF
    pad="$pad;"
done
{ cat proto; echo 'int main(void) {';cat test;echo '    return 0; }'; } > main.c
clang -std=gnu17 -O0 -c main.c -o main.o
for c in clang gcc; do
    "$c" -std=gnu17 -O0 -Ia/inc -Ib/inc -w src/u*.c main.o -o ref
    timeout 12 ./ref
done
printf 'driver\tcase\tcount\tsha256\n'
for d in cc opt;do
    args=(-std=gnu17 -I../a/inc -I../b/inc -c -w)
    if [[ $d == opt ]];then args+=(--wf-opt -O2 --opt-verify --opt-report);fi
    for mode in forward reverse tiny; do
        files=()
        for ((i=0;i<64;i++)); do
            if [[ "$mode" == reverse ]]; then
                files+=("$(printf '../src/uend%02d.c' "$((63-i))")" "$(printf '../src/utop%02d.c' "$((63-i))")")
            else
                files+=("$(printf '../src/utop%02d.c' "$i")" "$(printf '../src/uend%02d.c' "$i")")
            fi
        done
        extra=()
        if [[ "$mode" == tiny ]];then extra+=(--tile-target 16);fi
        for arm in parent candidate; do
            folder="$d-$mode-$arm";mkdir "$folder"
            (
              cd "$folder"
              timeout 45 "$J/que11-$arm/buster-$d" "${args[@]}" -MD "${extra[@]}" "${files[@]}" > reports 2>&1 || { tail -5 reports >&2;exit 1; }
              test "$(find . -name '*.o' |wc -l)" = 128
              test "$(grep -Fl 'a/inc/../top.h' utop*.d | wc -l)" = 64
              test "$(grep -Fl 'a/inc/../end.h' uend*.d | wc -l)" = 64
              sha256sum u*.d >deps
              sha256sum u*.o >objects
              clang ../main.o u*.o -o check;timeout 10 ./check
            )
        done
        cmp "$d-$mode-"{parent,candidate}/deps
        cmp "$d-$mode-"{parent,candidate}/reports
        cmp "$d-$mode-"{parent,candidate}/objects
        cmp "$d-forward-parent/objects" "$d-$mode-parent/objects"
        printf '%s\t%s\t128\t%s\n' "$d" "$mode" "$(sha256sum "$d-$mode-parent/objects"|cut -c1-64)"
    done
    for arm in parent candidate;do
        mkdir "$d-bad-$arm"
        (
          cd "$d-bad-$arm"
          for src in ../src/bad*.c;do
            id=${src##*/};rc=0
            timeout 12 "$J/que11-$arm/buster-$d" "${args[@]}" "$src" -o "$id.o" > "$id.log" 2>&1 || rc=$?
            test "$rc" = 1;test ! -f "$id.o";grep -q 'a jump into the scope of a variably modified declaration' "$id.log"
          done
          sha256sum *.log >refusals
        )
    done
    cmp "$d-bad-"{parent,candidate}/refusals
    printf '%s\trefused\t64\t%s\n' "$d" "$(sha256sum "$d-bad-parent/refusals"|cut -c1-64)"
done
