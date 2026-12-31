#!/usr/bin/env bash
# SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
# Check the observable behavior on main without assuming the old optimizer's type table exists.
set -euo pipefail
export LC_ALL=C
if [[ $# != 2 ]]; then
    echo "usage: bash loads.sh MAIN_SOURCE NEW_DIRECTORY" >&2
    exit 2
fi
root=$(realpath -e -- "$1")
q=$(cd "$(dirname "$0")" && pwd -P)
n=$(dirname "$q")
l=$(cd "$n/../merged/final" && pwd -P)
mkdir -- "$2"
cd -- "$2"
b="$root/buster-opt"
clang -std=c17 -O2 -Wall -Wextra -Werror "$n/layers-gen.c" -o cases
clang -std=c17 -O2 -Wall -Wextra -Werror "$n/layers-call.c" -o callers
printf 'group\tlevel\ttile\tsha256\tgcc_calls\tclang_calls\n' > results.tsv
for group in alias auto through6 seven eight; do
(
    mkdir "$group"
    cd "$group"
    case $group in
        through6) range=(0 6); count=650240 ;;
        seven) range=(7 7); count=655360 ;;
        eight) range=(8 8); count=1310720 ;;
        alias) count=$((87 * 4096)); result='PASS 87 functions x 4096 cases, 4096 callbacks' ;;
        auto) count=$((16 * 4096)); result='PASS 14 initializers and 16 functions x 4096 cases' ;;
    esac
    if [[ $group == alias || $group == auto ]]; then
        cp "$l/$group.c" cases.c
        cp "$l/run-$group.c" run.c
        if [[ $group == alias ]]; then
            awk '/^int f[0-9][0-9]\(/{sub(/ \{ .*$/, ";")} {print}' cases.c > alias.h
            awk -f "$l/calls.awk" > calls.inc
        fi
    else
        ../cases "${range[@]}" > cases.c
        ../callers "${range[@]}" > run.c
        awk '/^int f[0-9]/{sub(/ \{ .*$/, ";")}{print}' cases.c > cases.h
        result="PASS $count calls"
    fi
    for cc in gcc clang; do
        "$cc" -std=gnu17 -O0 -Werror -I. -c run.c -o "$cc.o"
        "$cc" -std=gnu17 -O1 -Werror -I. -c cases.c -o "$cc-ref.o"
        "$cc" "$cc.o" "$cc-ref.o" -o "$cc-ref"
        test "$(./"$cc-ref")" == "$result"
    done
    for level in 1 2 3; do
        for tile in 0 64; do
            key=o$level-$tile
            "$b" -O"$level" -w --opt-verify --opt-strict --tile-target "$tile" \
                -c cases.c -o "$key.o" > "$key.log" 2>&1 || { tail -5 "$key.log"; exit 1; }
            if [[ $tile == 64 ]]; then cmp "$key.o" "o$level-0.o"; fi
            for cc in gcc clang; do
                "$cc" "$cc.o" "$key.o" -o "$cc-$key"
                test "$(./"$cc-$key")" == "$result"
            done
            printf '%s\t%d\t%d\t%s\t%d\t%d\n' "$group" "$level" "$tile" \
                "$(sha256sum "$key.o" | cut -c1-64)" "$count" "$count" >> ../results.tsv
        done
    done
    echo "PASS $group at O1 to O3, two tile sizes, GCC and Clang callers"
)
done
awk 'NR>1 {s+=$5+$6} END {if(NR!=31||s!=36458496)exit 1; print "PASS",s,"calls"}' results.tsv
