#!/bin/sh
# run.sh TREE: each mutant of mutants.py applied to TREE in turn, built (Develop) and run through test-ir-inline;
# results.txt gets one line a mutant: killed (the suite fails) or SURVIVED.
tree=$1
here=$(cd "$(dirname "$0")" && pwd)
cd "$tree" || exit 1
cp src/buster/compiler/ir_optimize_inline.c "$here/original.c"
: > "$here/results.txt"
n=0
while :; do
    name=$(python3 "$here/mutants.py" . "$n")
    status=$?
    [ "$status" = 2 ] && break
    if [ "$status" != 0 ]; then
        echo "$name: NOT APPLIED" >> "$here/results.txt"
    elif ! ./build.sh > "$here/build-$n.log" 2>&1; then
        echo "$name: killed (does not build)" >> "$here/results.txt"
    else
        out=$(timeout 300 ./build/compiler test-ir-inline 2>&1 | tail -1)
        case "$out" in
            *"failures=0"*) echo "$name: SURVIVED ($out)" >> "$here/results.txt" ;;
            *) echo "$name: killed ($out)" >> "$here/results.txt" ;;
        esac
    fi
    cp "$here/original.c" src/buster/compiler/ir_optimize_inline.c
    n=$((n + 1))
done
./build.sh > "$here/build-final.log" 2>&1
echo done >> "$here/results.txt"
