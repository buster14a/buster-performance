#!/bin/bash
# diff.sh NAME CASE: CASE.c compiled by the audit harness NAME (PIC) and by clang -O0, each linked with CASE_main.c and
# run; the outputs compared. The harness's findings go to CASE.NAME.log.
W=$(cd "$(dirname "$0")" && pwd)
name=$1; case=$2
clang=$(ls -d ~/.cache/buster/benchpress-clang/*/bin | head -1)/clang
cd "$W/cases"
"$W/bin/regaudit-$name" --pic-only -o "$case.tape.o" "$case.c" > "$case.$name.log" 2>&1
"$clang" -O0 -fwrapv -c "$case.c" -o "$case.clang.o"
"$clang" -O0 -fwrapv -c "${case}_main.c" -o "${case}_main.o"
"$clang" "$case.tape.o" "${case}_main.o" -o "$case.tape.exe" && "$clang" "$case.clang.o" "${case}_main.o" -o "$case.clang.exe" || exit 2
tape=$(timeout -k 2 10 "./$case.tape.exe" 2>&1); clang_out=$(timeout -k 2 10 "./$case.clang.exe" 2>&1)
echo "tape:  $tape"; echo "clang: $clang_out"
if [ "$tape" = "$clang_out" ]; then echo "SAME"; else echo "DIFFERENT"; fi
grep -c regcheck "$case.$name.log"
