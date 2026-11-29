#!/bin/bash
# case.sh CASE HARNESS...: cases/CASE.c compiled by clang 23.1 -O0 -fwrapv and by each harness, linked with
# cases/CASE_main.c, run; one line each.
W=$(cd "$(dirname "$0")" && pwd)
case=$1; shift
clang=$(ls -d ~/.cache/buster/benchpress-clang/*/bin | head -1)/clang
mkdir -p "$W/run" && cd "$W/run"
"$clang" -O0 -fwrapv -w -c "$W/cases/${case}_main.c" -o ${case}_main.o
"$clang" -O0 -fwrapv -w -c "$W/cases/$case.c" -o $case.clang.o && "$clang" $case.clang.o ${case}_main.o -o $case.clang.exe && echo "clang -O0 -fwrapv: $(timeout 10 ./$case.clang.exe | tr '\n' ' ')"
for h in "$@"; do
    rm -f $case.$h.o
    "$W/bin/regaudit-$h" --pic-only -o $case.$h.o "$W/cases/$case.c" > $case.$h.log 2>&1 && "$clang" $case.$h.o ${case}_main.o -o $case.$h.exe && echo "tape $h: $(timeout 10 ./$case.$h.exe | tr '\n' ' ')" || echo "tape $h: failed: $(tail -2 $case.$h.log | tr '\n' ' ')"
done
