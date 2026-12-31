#!/usr/bin/env bash
# SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
# Measure actual declaration work separately from the estimated cost of compiling the same inputs.
set -euo pipefail
export LC_ALL=C BUSTER_TOOLCHAIN=path
unset CORPUS QUIET
if [[ $# != 3 ]]; then
    echo "usage: bash ${0##*/} REPLAY_DIRECTORY INPUT_ROOT NEW_DIRECTORY" >&2
    exit 2
fi
w=$(realpath -e -- "$1")
inputs=$(realpath -e -- "$2")
l=$(cd "$(dirname "$0")" && pwd -P)
k=$(dirname "$l")
r=$(dirname "$k")
mkdir -- "$3"
cd -- "$3"
out=$PWD
case "$(cat "$w/refs")" in
    "86a243a033ab9f80aabc2591283a4cf428e7ec7b refs/heads/codex/6546-resolved-types") ;;
    "e1ac7d45ca1ba73c56f0ffa3cfbf064d7848eb41 refs/heads/codex/6546-frontend") l="$r/frontend" ;;
    *) echo "Unexpected prototype revision" >&2; exit 2 ;;
esac
cmp "$w/parent/buster-cc" "$w/resolved/buster-cc"
sys=($(pkg-config --cflags freetype2) -isystem "$(clang -print-resource-dir)/include"
     -isystem /usr/include/x86_64-linux-gnu -isystem /usr/include)
build=(-std=gnu17 -O2 -Wall -Wextra -Werror -I"$w/resolved/src")

clang "${build[@]}" "$r/compare.c" -o compare
# Exercise the production early-order control without changing the compiler.
sed '/args\[n++\] = "-O2";/i\        args[n++] = "--opt-eager-decls";' "$r/compare.c" > force.c
[[ $(grep -c -- '--opt-eager-decls' force.c) == 2 ]]
clang "${build[@]}" force.c -o force
mkdir driver
check_output()
{
    (
        cd "$1"
        sha256sum --quiet -c "$k/hashes/$2.sha256"
        [[ $(find . -name '*.o' | wc -l) == 1594 ]]
    )
}
for arm in parent resolved forced; do
    reader=compare
    source=$arm
    if [[ $arm == forced ]]; then reader=force; source=resolved; fi
    "./$reader" "$inputs" "$w/$source/read" "$out/$arm-read" obj "${sys[@]}" > "$arm.inputs" 2> "$arm.log"
    check_output "$arm-read" objects
    cut -f1 "$arm.inputs" | cmp - <(cut -f1 "$r/inputs.tsv")
    echo "PASS $arm capture counters and 1,594 objects"
done
cmp parent.inputs resolved.inputs
cmp resolved.inputs forced.inputs
for pass in parent.1 resolved.1 forced.1 forced.2 resolved.2 parent.2; do
    arm=${pass%.*}
    reader=compare
    if [[ $arm == forced ]]; then arm=resolved; reader=force; fi
    cp "$w/$arm/counted/buster-opt" driver/buster-opt
    cmp "$w/$arm/counted/buster-opt" driver/buster-opt
    for mode in obj batch; do
        hash=objects
        if [[ $mode == batch ]]; then hash=batched; fi
        env -i PATH="$PATH" LC_ALL=C QUIET=1 "$out/$reader" "$inputs" "$out/driver" "$out/run" "$mode" \
            "${sys[@]}" > "$pass-$mode.inputs" 2> "$pass-$mode.log"
        check_output run "$hash"
        mv run "$pass-$mode"
        echo "PASS $pass $mode, 1,594 objects"
    done
done
for n in 1 2; do
    "$w/summarize" "$r/inputs.tsv" parent-read "parent.$n-obj" "parent.$n-batch" \
        resolved-read "resolved.$n-obj" "resolved.$n-batch" "totals$n.tsv" > "units$n.tsv"
    "$w/summarize" "$r/inputs.tsv" resolved-read "resolved.$n-obj" "resolved.$n-batch" \
        forced-read "forced.$n-obj" "forced.$n-batch" "projection-totals$n.tsv" > "projection-units$n.tsv"
done
cmp projection-units1.tsv projection-units2.tsv
cmp projection-totals1.tsv projection-totals2.tsv
cmp units1.tsv units2.tsv
cmp totals1.tsv totals2.tsv
# Host compilers, absolute paths and system headers can change instruction counts.
# Hold all operation, declaration and capture counters to the full record.
cut -f1,2,4- units1.tsv | cmp - <(cut -f1,2,4- "$l/units.tsv")
cut -f1,2,4,6- totals1.tsv | cmp - <(cut -f1,2,4,6- "$l/totals.tsv")
echo "PASS all declaration and capture counts. Both runs agree for every process."
awk 'NR>1&&$4=="base"{fresh=$5;batch=$3;reads=$22;tokens=$24;members=$8}
     NR>1&&$4=="head"{if ($22 || $24 || $8) exit 1
         printf "%-12s %6d reads %8d tokens %5d record calls removed, fresh %+.3f%%, batch %+.3f%%\n",
             $1,reads,tokens,members,100*($5/fresh-1),100*($3/batch-1)}' totals1.tsv

echo "Changes when requesting all eligible names and fields early"
awk 'NR>1&&$4=="base"{fresh=$5;batch=$3;ids=$18;fields=$19;types=$37;sigs=$38}
     NR>1&&$4=="head"{if ($22 || $24 || $8) exit 1
         printf "%-12s %+6d names %+6d fields %+6d types %+6d signatures, fresh %+.3f%%, batch %+.3f%%\n",
             $1,$18-ids,$19-fields,$37-types,$38-sigs,100*($5/fresh-1),100*($3/batch-1)}' projection-totals1.tsv
