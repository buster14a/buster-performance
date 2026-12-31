#!/usr/bin/env bash
# SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
# Run after merged/replay.sh. The single-word build is an independent negative control.
set -euo pipefail
export LC_ALL=C
if [[ $# != 2 ]]; then
    echo "usage: bash check-layers.sh REPLAY_DIRECTORY NEW_DIRECTORY" >&2
    exit 2
fi
w=$(realpath -e -- "$1")
n=$(cd "$(dirname "$0")" && pwd -P)
mkdir -- "$2"
cd -- "$2"
out=$PWD
mapfile -d '' -t host < "$w/host.args"
clang -std=c17 -O2 -Wall -Wextra -Werror "$n/layers-gen.c" -o gen
(
    cd "$w/resolved"
    clang "${host[@]}" -O1 -std=c17 -fsigned-char -ffp-contract=off -fno-strict-aliasing \
        -Wall -Wextra -Werror -Wno-unused-function -Isrc "$n/layers-read.c" -lm -o "$out/read"
)
printf 'group\tform\tloads\tatomic\tclang_broader\tmerge_delta\tmerge_narrow\tsingle_delta\tsingle_narrow\tlayered_delta\tflags_delta\n' > counts.tsv
: > digest
for g in small through6 seven eight; do
(
    mkdir "$g"
    cd "$g"
    case "$g" in
        small) cp "$n/layers.c" cases.c ;;
        through6) ../gen 0 6 > cases.c ;;
        seven) ../gen 7 7 > cases.c ;;
        eight) ../gen 8 8 > cases.c ;;
    esac
    for a in merge single layered early; do
        case "$a" in
            merge) driver=parent/b1 ;;
            single) driver=single/b1 ;;
            layered) driver=resolved/b1 ;;
            early) driver=resolved/eager ;;
        esac
        "$w/$driver" --file cases.c --dump-bin "$a.ir" > "$a.log" 2>&1 || { tail -4 "$a.log"; exit 1; }
        if [[ $g != small ]]; then
            ../read "$a.ir" > "$a.tags" 2>"$a.stats"
        fi
    done
    cmp layered.ir early.ir
    if [[ $g == small ]]; then
        cmp merge.ir layered.ir
        # The reduced reproducer has different names from the generator.
        mv merge.ir parent.ir
        mv single.ir resolved.ir
        mv layered.ir release2.ir
        sha256sum --quiet -c "$n/checks/layers.sha256"
        echo "PASS 16-function reproducer, both modes match the merge"
        exit 0
    fi
    cmp layered.tags early.tags
    clang -std=gnu17 -O2 -S -emit-llvm cases.c -o clang.ll
    awk -f "$n/layers-clang.awk" clang.ll > clang.tags
    # The two readers and Clang use the same function and load order.
    # Compare each to the expected layer before coalescing any counts.
    paste layered.tags merge.tags single.tags clang.tags | awk -v g="$g" '
        BEGIN { OFS="\t" }
        {
            if (NF!=22 || $1!=$7 || $1!=$13 || $1!=$19 || $2!=$8 || $2!=$14 ||
                $3!=$9 || $3!=$15 || $5!=$11 || $5!=$17 || $6!=$12 || $6!=$18) exit 1
            i=substr($1,6,1)
            n[i]++
            atomic[i]+=$5
            base[i]+=($10!=$3)
            narrow[i]+=($10!=$3 && $10!=0)
            single[i]+=($16!=$3)
            single_narrow[i]+=($16!=$3 && $16!=0)
            layered[i]+=($4!=$3)
            flags[i]+=($5!=$22 || $6!=$21)
            if ($20!=$3) {
                if (!$5 || $20!=0 || $10!=$3 || $16!=$3) exit 2
                broader[i]++
            }
        }
        END {
            for(i=0;i<10;i++) {
                if (!n[i] || flags[i] || layered[i]) exit 3
                print g,i,n[i],atomic[i],broader[i]+0,base[i],narrow[i],single[i],single_narrow[i],layered[i],flags[i]
            }
        }' >> ../counts.tsv
    grep -q ' 0 wrong flags$' layered.stats
    echo "$g $(cat layered.stats)"
    sha256sum cases.c {merge,single,layered,early}.ir {merge,single,layered,early,clang}.tags |
        sed "s|  |  $g/|" >> ../digest
)
done
cmp counts.tsv "$n/checks/layer-counts.tsv"
cmp digest "$n/checks/layer-hashes.sha256"
echo "PASS raw dumps, decoded classes, Clang tags and per-form counts"
