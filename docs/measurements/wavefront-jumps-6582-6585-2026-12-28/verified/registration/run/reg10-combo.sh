#!/bin/bash
# SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
# Copyright (c) 2026 David Gonzalez Martin. See LICENSE and LICENSING.md.
set -eu -o pipefail; cd "$J"; export LC_ALL=C; mkdir -p reg10-combo; cd reg10-combo
cp ../reg10-combo.c .
for def in direct direct_vla indirect indirect_vla;do
    f=()
    if [[ $def = *_vla ]]; then f+=(-DVLA);fi
    if [[ $def = indirect* ]]; then f+=(-DINDIRECT);fi
    for cc in clang gcc; do for opt in -O0 -O2; do
        "$cc" -std=gnu17 -w "$opt" "${f[@]}" reg10-combo.c -latomic -o ref
        timeout 10 ./ref || { echo "$def $cc $opt failed" >&2; exit 1; }
    done;done
    for d in cc opt; do
        args=()
        if [[ $d = opt ]]; then args=(-O2 --opt-verify --opt-report);fi
        if [[ $def = indirect_vla ]]; then
            if [[ $d = opt ]]; then args=(-O2 --opt-verify);fi
            echo "reg10-combo.c:30: error: a computed goto that may leave the scope of an array of variable length is not supported" > refusal.log
            for g in reg10-parent reg10-candidate; do
                u="$def-$d-$g"
                rc=0
                "$J/$g/buster-$d" -std=gnu17 -w "${args[@]}" "${f[@]}" -c reg10-combo.c -o "$u.o" > "$u.log" 2>&1 || rc=$?
                test "$rc" = 1 && test ! -f "$u.o" || { echo "unexpected status or object on $u" >&2; exit 1; }
                cmp refusal.log "$u.log" || { cat "$u.log" >&2;exit 1; }
            done
            printf '%s\t%s\trefused\t%s\n' "$def" "$d" "$(sha256sum "$u.log"|cut -c1-64)"
            continue
        fi
        for g in reg10-parent reg10-candidate;do
            u="$def-$d-$g"
            "$J/$g/buster-$d" -std=gnu17 -w "${args[@]}" "${f[@]}" -c reg10-combo.c -o "$u.o" > "$u.log" 2>&1 || { cat "$u.log" >&2;exit 1; }
            clang "$u.o" -latomic -o test; (ulimit -s 256; timeout 12 ./test) || { echo "$u failed" >&2; exit 1; }
        done
        for ext in o log;do cmp "$def-$d-reg10-parent.$ext" "$def-$d-reg10-candidate.$ext";done
        printf '%s\t%s\t%s\t%s\n' "$def" "$d" "$(sha256sum "$u.o"|cut -c1-64)" "$(sha256sum "$u.log"|cut -c1-64)"
    done
done
