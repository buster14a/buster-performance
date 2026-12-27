#!/usr/bin/env bash
set -euo pipefail
ulimit -c 0
root=$1
id=$2
unit=$3
bin=$4
inputs=$5
folder=$root/$id
mkdir "$folder/objects" "$folder/gate"
status=0
env C2_OUT="$folder/objects" "$bin/wf_gates" --arch vector --inputs "$inputs" --except objcheck --tmp /tmp/gate --keep-tmp --clang "$bin/capture" > "$folder/gates.log" 2>&1 || status=$?
printf '%s\n' "$status" > "$folder/gates.rc"
if test -d /tmp/gate; then
    find /tmp/gate -maxdepth 1 -type f \( -name '*.log' -o -name buster-wf-cc \) -exec cp -t "$folder/gate/" {} +
fi
printf '%s gate %s\n' "$id" "$status"
tail -2 "$folder/gates.log"
cd "$folder/objects"
shopt -s nullglob
objects=(*-wf.o)
if (( ${#objects[@]} == 0 )); then
    if test "$id" = X3 && grep -q 'BUSTER_C2_UNDECLARED' ../gates.log ../gate/build*.log; then
        echo 'expected build rejection' > ../done
        exit 0
    fi
    echo "$id missing all link inputs"
    exit 1
fi
printf '%s\n' "${objects[@]}" | LC_ALL=C sort > ../objects.list
sha256sum *.o > ../all.sha256
sha256sum *-wf.o > ../input.sha256
status=0
"$bin/wf_objcheck" --jobs 3 --mode O0 --producer ../gate/buster-wf-cc --record ../checker.jsonl @../objects.list > ../checker.log 2>&1 || status=$?
printf '%s\n' "$status" > ../checker.rc
tail -3 ../checker.log
diff -u "$root/base/objects.list" ../objects.list
if test -f ../gate/buster-wf-cc; then
    mkdir ../replay
    cd ../replay
    touch c2.hits
    ../gate/buster-wf-cc -c -w "$bin/../tests/wavefront/values/$unit.c" -o sample.o > cc.log 2>&1
    cmp sample.o ../objects/"$unit-wf.o"
    printf 'hits %s (replay), %s (repo cwd)\n' "$(wc -l < c2.hits)" "$(wc -l < ../c2.hits)"
    cd ../objects
fi
diff "$root/base/input.sha256" ../input.sha256 | head -8 || true
echo checked > ../done
