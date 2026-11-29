#!/bin/bash
# expect.sh CASE ARG...: CASE.c's run(9) from clang 23.1 at -O0 and -O2 -fwrapv, each also under UBSan, and from the
# tape harnesses named after it.
W=$(cd "$(dirname "$0")/.." && pwd)
case=$1; shift
clang=$(ls -d ~/.cache/buster/benchpress-clang/*/bin | head -1)/clang
cd "$W/tcase"
for opts in "-O0" "-O2 -fwrapv" "-O0 -fsanitize=undefined -fno-sanitize-recover=all" "-O2 -fwrapv -fsanitize=undefined -fno-sanitize-recover=all"; do
    "$clang" $opts $case.c ${case}_main.c -o $case.exe && echo "clang $opts: $(./$case.exe 2>&1)"
done
"$clang" --version | head -1
"$clang" -O0 -c ${case}_main.c -o ${case}_main.o
for h in "$@"; do
    "$W/bin/regaudit-$h" --pic-only -o $case.$h.o $case.c > /dev/null 2>&1 && "$clang" $case.$h.o ${case}_main.o -o $case.$h.exe && echo "tape $h: $(./$case.$h.exe 2>&1)"
done
