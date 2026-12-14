#!/bin/bash
# first2.sh TREE COMPILER OUT: first.sh from TREE's root (its sources), each unit's first tape reason with the bootstrap's options.
set -u
L=/home/user/buster/build/selfhost-4252
tree=$1; compiler=$2; out=$3
mkdir -p "$out"; : > "$out/bails.txt"; : > "$out/status.tsv"
cd "$tree" || exit 1
mapfile -d '' -t flags < <(tr '\0' '\n' < $L/flags.argv | grep -v -x -e -O3 -e -Wall -e -Werror | tr '\n' '\0')
[ -n "${EXTRA:-}" ] && flags+=($EXTRA)
./build.sh print-sources > "$out/sources.argv" || exit 1
mapfile -d "" -t sources < "$out/sources.argv"
i=0
for s in "${sources[@]}"; do
    o="$out/unit-$(printf %04d $i).o"; rm -f "$o"
    BUSTER_TEST_TAPE_BAILS="$out/bails.txt" timeout 900 "$compiler" --lanes 1 "${flags[@]}" -c -o "$o" "$s" > "$out/unit-$i.log" 2>&1
    st=$?
    producer=$(readelf -p .comment "$o" 2>/dev/null | grep -c "buster tape")
    printf '%s\t%s\t%s\n' "$s" "$st" "$producer" >> "$out/status.tsv"
    i=$((i+1))
done
echo done >> "$out/status.tsv"
