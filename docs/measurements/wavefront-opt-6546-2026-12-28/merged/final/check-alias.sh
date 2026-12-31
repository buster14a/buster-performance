#!/usr/bin/env bash
# SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
# Exercise the two endpoints built by ../replay.sh. Keep the measurements read-only.
set -euo pipefail
export LC_ALL=C
if [[ $# != 2 ]]; then
    echo "usage: bash check-alias.sh REPLAY_DIRECTORY NEW_DIRECTORY" >&2
    exit 2
fi
w=$(realpath -e -- "$1")
l=$(cd "$(dirname "$0")" && pwd -P)
mkdir -- "$2"
cd -- "$2"
out=$PWD
mapfile -d '' -t host < "$w/host.args"
(
    cd "$w/resolved"
    clang "${host[@]}" -O2 -Wall -Wextra -Werror -Wno-unused-function -Isrc \
        -fsigned-char -fno-strict-aliasing -ffp-contract=off "$l/load-tags.c" -o "$out/read-tags" -lm
)
for kind in alias auto; do
(
    mkdir "$kind"
    cd "$kind"
    inferred=0
    extra=()
    outcome='PASS 87 functions x 4096 cases, 4096 callbacks'
    if [[ $kind == auto ]]; then
        inferred=1
        extra=(auto)
        outcome='PASS 14 initializers and 16 functions x 4096 cases'
    fi
    clang -std=gnu17 -O2 -S -emit-llvm "$l/$kind.c" -o clang.ll
    awk -v inferred="$inferred" -f "$l/clang-tags.awk" clang.ll > clang.tags
    for arm in parent latest early; do
        case "$arm" in
            parent) driver=parent/b1 ;;
            latest) driver=resolved/b1 ;;
            early) driver=resolved/eager ;;
        esac
        "$w/$driver" --file "$l/$kind.c" --dump-bin "$arm.ir" > "$arm.log" 2>&1
        "$out/read-tags" "$arm.ir" "${extra[@]}" > "$arm.tags"
    done
    cmp latest.ir early.ir
    cmp latest.tags early.tags
    grep -E '  (latest|parent)\.ir$' "$l/$kind-ir.sha256" | sha256sum --quiet -c -
    paste clang.tags parent.tags latest.tags | awk -v inferred="$inferred" '
BEGIN { OFS="\t" }
    {
        if (NF!=14 || $1!=$5 || $1!=$10 || $9!=$14 || $11!=$14 ||
            (inferred ? $7!=0 : $3!=$7) || $3!=$12 || $4!=$8 || $4!=$13) exit 1
        if ($2!=$14 && (inferred || $2!=3 || $14!=0 || $1!~/^f(37|38|45|46|65|66)$/)) exit 2
        if (inferred) print $1,++seen[$1],$14,$2,$6,$11,$3,$4,$7
        else print $1,++seen[$1],$14,$2,$6,$11,$3,$4
    }
    END { if (NR!=(inferred ? 17 : 95)) exit 3 }
    ' > loads.tsv
    if [[ $kind == auto ]]; then
        tail -n +2 "$l/auto-loads.tsv" | cut -f1-5,7-10 | cmp - loads.tsv
        echo "PASS 17 loads from inferred bindings"
    else
        echo "PASS 95 load checks including the six mixed conditional expressions"
        awk '/^int f[0-9][0-9]\(/{sub(/ \{ .*$/, ";")} {print}' "$l/$kind.c" > alias.h
        awk -f "$l/calls.awk" > calls.inc
        [[ $(grep -c '^VERIFY' calls.inc) == 87 ]]
    fi
    for hostcc in gcc clang; do
        "$hostcc" -std=gnu17 -O2 -Werror -I. "$l/$kind.c" "$l/run-$kind.c" -o "$hostcc-test"
        ./"$hostcc-test"
        "$hostcc" -std=gnu17 -O2 -Werror -I. -c "$l/run-$kind.c" -o "$hostcc-run.o"
    done
    printf 'revision\tlevel\ttile\tsha256\tgcc\tclang\n' > run-alias.tsv
    for arm in parent latest early; do
        opts=()
        case "$arm" in
            parent) driver=parent/buster-opt ;;
            latest) driver=resolved/buster-opt ;;
            early) driver=resolved/buster-opt; opts=(--opt-eager-decls) ;;
        esac
        for level in 1 2 3; do
            for tile in 0 64; do
                key=$arm-O$level-$tile
                "$w/$driver" -O"$level" -w --opt-verify --opt-strict --tile-target "$tile" \
                    "${opts[@]}" -c "$l/$kind.c" -o "$key.o" > "$key.log" 2>&1
                cmp "parent-O$level-0.o" "$key.o"
                for hostcc in gcc clang; do
                    "$hostcc" "$hostcc-run.o" "$key.o" -o "$key-$hostcc"
                    ./"$key-$hostcc" > "$key-$hostcc.log"
                    grep -Fxq "$outcome" "$key-$hostcc.log"
                done
                printf '%s\t%d\t%d\t%s\t4096\t4096\n' "$arm" "$level" "$tile" \
                    "$(sha256sum "$key.o" | cut -c1-64)" >> run-alias.tsv
            done
        done
    done
    awk '$1!="resolved"' "$l/run-$kind.tsv" | cmp - run-alias.tsv
    echo "PASS $kind, 18 object hashes and 36 executions with GCC and Clang callers"
)
done
