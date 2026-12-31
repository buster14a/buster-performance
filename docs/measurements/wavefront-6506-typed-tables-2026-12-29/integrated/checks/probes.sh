#!/bin/bash
# Keep the fault injection builds separate from the drivers compared by objcheck.
set -euo pipefail
export LC_ALL=C
here=$(cd "$(dirname "$0")" && pwd)
d=$(realpath -m "$1")
mkdir "$d"
mapfile -d '' -t zen < <(BUSTER_HOST_ARCH=vector ./build.sh print-host-flags)
for a in ttrack tclock; do
    bash "$here/../variants/reconstruct.sh" "$a" "$d/$a" >"$d/$a.sha"
    flags="$d/$a/src/buster/app/drivers.flags"
    read -r -a opts < <(sed -n 's/^buster-cc compile //p' "$flags")
    read -r -a link < <(sed -n 's/^buster-cc link //p' "$flags")
    level=-O1
    if test "$a" = tclock; then level=-O0; fi
    clang "${zen[@]}" "${opts[@]}" "$level" -I"$d/$a/src" "$d/$a/src/buster/app/cc.c" "${link[@]}" -o "$d/$a/buster-cc"
done
cd "$d/tclock"
bash "$here/late.sh" >late.log
diff -u "$here/late.log" late.log
cd "$d/ttrack"
fixture=src/samples/compiler/values
clang -std=c17 -w -c "$fixture/unity_main.c" -o main.o
clang -std=c17 -w -c "$fixture/unity.c" -o ref.o
clang -no-pie main.o ref.o -o ref
./ref >reference
for t in 256 511; do
    args=(-isystem "$(clang -print-resource-dir)/include" -std=c17 -c -w -O0 --tile-target "$t" "$fixture/unity.c")
    ./buster-cc "${args[@]}" -o "$t.o" 2>"$t-marks"
    grep -q ' 63 31 1$' "$t-marks"
    grep -q ' 64 32 1$' "$t-marks"
    grep -q ' 64 33 0$' "$t-marks"
    clang -no-pie main.o "$t.o" -o normal
    ./normal >"$t.out"
    cmp reference "$t.out"
    BAD_LAST=1 ./buster-cc "${args[@]}" -o "bad$t.o" 2>"$t-bad"
    if cmp -s "$t.o" "bad$t.o"; then exit 1; fi
    clang -no-pie main.o "bad$t.o" -o bad
    ./bad >"bad$t.out"
    if cmp -s reference "bad$t.out"; then exit 1; fi
    tail -n1 "bad$t.out"
done
