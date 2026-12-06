#!/bin/sh
# rerun.sh TREE N...: mutants N... of mutants.py alone, as run.sh runs each; results in rerun.txt.
tree=$1; shift
here=$(cd "$(dirname "$0")" && pwd)
cd "$tree" || exit 1
cp src/buster/compiler/ir_optimize_inline.c "$here/original.c"
: > "$here/rerun.txt"
for n in "$@"; do
    name=$(python3 "$here/mutants.py" . "$n")
    status=$?
    if [ "$status" != 0 ]; then
        echo "$name: NOT APPLIED" >> "$here/rerun.txt"
    elif ! ./build.sh > "$here/build-$n.log" 2>&1; then
        echo "$name: killed (does not build)" >> "$here/rerun.txt"
    else
        out=$(timeout 300 ./build/compiler test-ir-inline 2>&1 | tail -1)
        case "$out" in
            *"failures=0"*) echo "$name: SURVIVED ($out)" >> "$here/rerun.txt" ;;
            *) echo "$name: killed ($out)" >> "$here/rerun.txt" ;;
        esac
    fi
    cp "$here/original.c" src/buster/compiler/ir_optimize_inline.c
done
./build.sh > "$here/build-final.log" 2>&1
echo done >> "$here/rerun.txt"
