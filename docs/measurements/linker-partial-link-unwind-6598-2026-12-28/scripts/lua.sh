#!/bin/bash
# lua.sh MAIN HEAD BUSTER_CC SOURCES WORK: Lua's objects by three compilers, merged by each buster-ld's -r and linked by three
# linkers; the unwind rows of each program against a direct link's.
set -eu
main=$(realpath "$1"); head=$(realpath "$2"); cc=$(realpath "$3"); sources=$(realpath "$4"); here=$(dirname "$(realpath "$0")")
mkdir -p "$5"; cd "$5"
link() { rm -rf bin; mkdir bin; ln -s "$(command -v "$1")" bin/ld; shift; gcc -Bbin/ -no-pie "$@" -lm -ldl 2>/dev/null; }
for compiler in "$cc -std=c17" "clang -O2 -fasynchronous-unwind-tables" "gcc -O2 -fasynchronous-unwind-tables"; do
    name=$(basename "${compiler%% *}"); mkdir -p "$name"
    for f in "$sources"/*.c; do
        b=$(basename "$f" .c); [ "$b" = luac ] && continue
        $compiler -DLUA_USE_LINUX -DLUA_COMPAT_5_3 -c "$f" -o "$name/$b.o"
    done
    link "$head" "$name"/*.o -o "$name-direct"
    for side in main head; do
        ld=${!side}; "$ld" -r "$name"/*.o -o "$name-$side.o"
        for final in "$head" ld.bfd ld.lld; do
            out="$name-$side-$(basename "$final")"; rm -f "$out"
            if link "$final" "$name-$side.o" -o "$out"; then python3 -I "$here/unwind_rows.py" "$name-direct" "$out"; else echo "$out: not linked"; fi
        done
    done
done
