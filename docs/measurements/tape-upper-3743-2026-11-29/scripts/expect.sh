#!/bin/bash
# expect.sh CASE HARNESS...: cases/CASE.c's run() (cases/CASE_main.c) from clang 23.1 at -O0 and -O2 -fwrapv, each
# also under UBSan, and from each plain harness.
W=$(cd "$(dirname "$0")" && pwd)
case=$1; shift
clang=$(ls -d ~/.cache/buster/benchpress-clang/*/bin | head -1)/clang
mkdir -p "$W/run" && cd "$W/run"
for opts in "-O0" "-O2 -fwrapv" "-O0 -fsanitize=undefined -fno-sanitize-recover=all" "-O2 -fwrapv -fsanitize=undefined -fno-sanitize-recover=all"; do
    "$clang" $opts "$W/cases/$case.c" "$W/cases/${case}_main.c" -o $case.exe && echo "clang $opts: $(./$case.exe 2>&1)"
done
"$clang" --version | head -1
"$clang" -O0 -c "$W/cases/${case}_main.c" -o ${case}_main.o
for h in "$@"; do
    rm -f $case.$h.o
    "$W/bin/regaudit-$h" --pic-only -o $case.$h.o "$W/cases/$case.c" > /dev/null 2>&1 && "$clang" $case.$h.o ${case}_main.o -o $case.$h.exe && echo "tape $h: $(./$case.$h.exe 2>&1)"
done
