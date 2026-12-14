#!/bin/bash
# ubsan.sh SEED...: each seed's program built by clang -O0 -fwrapv with the undefined-behaviour sanitizer, run, and
# compared with the plain clang build's output.
W=$(cd "$(dirname "$0")" && pwd)
clang=$(ls -d ~/.cache/buster/benchpress-clang/*/bin | head -1)/clang
cd "$W/var"
for s in "$@"; do
    "$clang" -O0 -fwrapv -w -fsanitize=undefined -fno-sanitize-recover=all fz$s.c fz${s}_main.c -o ub$s.exe || continue
    timeout -k 2 10 ./ub$s.exe > ub$s.out 2> ub$s.err; rc=$?
    echo "seed $s: rc $rc $(head -c 300 ub$s.err | tr '\n' ' ') same-as-clang: $(cmp -s ub$s.out fz$s.clang.out && echo yes || echo no)"
done
