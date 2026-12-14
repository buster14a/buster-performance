#!/usr/bin/env bash
# Objects of RAD's five units, Zydis alone and sqlite3.c (plain and -g) by two compilers, and whether each stayed on the
# tape path. Usage: obj-local.sh BASE HEAD OUT
set -uo pipefail
base=$(realpath -- "$1"); head=$(realpath -- "$2"); out=$(realpath -m -- "$3")
S=/tmp/claude-0/-home-user/75fdd35f-9cce-50af-b37b-f3fce6670259/scratchpad
kit=$S/radkit/raddebugger-tape-5b0d5f6
mkdir -p "$out"
cp $S/zyd/zydis_only.c "$out/zydis_only.c"
source "$kit/options.sh"
cd "$kit/raddebugger/build"
same=0; differ=0
for g in "" "-g"; do
    for unit in "${rad_units[@]}" ZYDIS SQLITE; do
        case $unit in
            ZYDIS) src="$out/zydis_only.c"; name=zydis_only; flags=("${rad_flags[@]}");;
            SQLITE) src=/home/user/buster/build/corpus/sqlite/sqlite3.c; name=sqlite3; flags=(--tape -c -w);;
            *) src="../src/$unit.c"; name=$(basename "$unit"); flags=("${rad_flags[@]}");;
        esac
        BUSTER_TEST_TAPE_BAILS="$out/base-$name$g.bails" "$base" "${flags[@]}" $g "$src" -o "$out/base-$name$g.o" > "$out/base-$name$g.log" 2>&1
        BUSTER_TEST_TAPE_BAILS="$out/head-$name$g.bails" "$head" "${flags[@]}" $g "$src" -o "$out/head-$name$g.o" > "$out/head-$name$g.log" 2>&1
        a=$(sha256sum < "$out/base-$name$g.o" | cut -c1-16); b=$(sha256sum < "$out/head-$name$g.o" | cut -c1-16)
        bails="$(cat "$out/base-$name$g.bails" 2>/dev/null | head -c 80)|$(cat "$out/head-$name$g.bails" 2>/dev/null | head -c 80)"
        if [ "$a" = "$b" ]; then same=$((same+1)); r=same; else differ=$((differ+1)); r=DIFFER; fi
        echo "$name$g $r $a $b bails:$bails"
        rm -f "$out/base-$name$g.o" "$out/head-$name$g.o"
    done
done
echo "same $same differ $differ"
