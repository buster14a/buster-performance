#!/bin/bash
# Compare diagnostics in ordinary and unity mode. Preserve all known limitations in the results.
set -euo pipefail
export LC_ALL=C
parent=$(realpath "$1")
candidate=$(realpath "$2")
here=$(cd "$(dirname "$0")" && pwd)
work=$(mktemp -d "${TMPDIR:-/tmp}/6506-diag.XXXXXX")
cd "$work"
trap 'echo "Failed case in $work" >&2' ERR
touch a.c b.c c.c
printf 'name\tunity\tlevel\ttile\tclang\tparent\tcandidate\tobjects\n'
for unity in no yes; do
    while IFS='|' read -r name line; do
        {
            if [[ "$unity" == yes ]]; then printf '#include "%s.c"\n' a b c; fi
            echo 'typedef unsigned Q; typedef double D; typedef signed char S; typedef struct R R; typedef int T;'
            echo 'int j0(Q); char j1(void); double j2(int); R *j3(void); int j4();'
            echo "$line"
            echo 'int next1(int); int next2(int); int next3(int);'
            if [[ "$unity" == yes ]]; then
                for i in {1..58}; do echo "static inline Q a$i(Q a) { return a+$i; }"; done
            fi
        } >"$name.c"
        if clang -std=c17 -w -c "$name.c" -o ref.o >ref.log 2>&1; then ref=ok; else ref=reject; fi
        for mode in cc opt; do
            level=-O0
            if [[ $mode == opt ]]; then level=-O2; fi
            for t in 0 16 256; do
                args=()
                if [[ $t != 0 ]]; then args=(--tile-target "$t"); fi
                for who in parent candidate; do
                    out="$name-$mode-$t-$who"
                    if "${!who}/buster-$mode" -std=c17 -w -c "$level" "${args[@]}" "$name.c" -o "$out.o" >"$out.log" 2>&1; then
                        res=ok
                    else
                        rc=$?
                        [[ $rc == 1 && -s $out.log && ! -e $out.o ]]
                        res=reject
                    fi
                    if [[ $who == parent ]]; then before=$res; else after=$res; fi
                done
                same=-
                if [[ $before$after == okok ]]; then
                    if cmp -s "$name-$mode-$t-"{parent,candidate}.o; then same=yes; else same=no; fi
                fi
                printf '%s\t%s\t%s\t%d\t%s\t%s\t%s\t%s\n' "$name" "$unity" "$level" "$t" "$ref" "$before" "$after" "$same"
                [[ $before != "$ref" || $after == "$ref" ]]
                [[ $ref != ok || $same != no ]]
                find . -maxdepth 1 -name "$name-$mode-$t-*.o" -delete
            done
        done
    done < "$here/constraints.txt"
done
trap - ERR
cd /
rm -rf -- "$work"
