#!/bin/bash
set -euo pipefail
out=$1
shift
mkdir -p "$out"
clang --version | head -1
clang -O2 -Wall -Wextra -Werror -c src/bench.c -o "$out/bench.o"
for arch in "$@"; do
    target="$out/$arch"
    mkdir -p "$target"
    clang -O3 -march="$arch" -falign-functions=16 -DPREFIX=cc_ -c src/loops.c -o "$target/cc.o"
    for arm in one two auto; do
        case "$arm" in
            one) opt=--spmd-lanes=16 ;;
            two) opt=--spmd-lanes=32 ;;
            auto) opt= ;;
        esac
        "$BUSTER" -O2 -march="$arch" --opt-strict --opt-report --opt-verify $opt -DPREFIX="$arm"_ \
            -I"$(clang -print-resource-dir)/include" -c src/loops.c -o "$target/$arm.o" 2>"$target/$arm.report" || { cat "$target/$arm.report"; exit 1; }
    done
    for pad in 0 16 32 48; do
        clang -DPAD=$pad -c src/pad.S -o "$out/pad.o"
        clang -no-pie "$out/bench.o" "$out/pad.o" "$target"/{cc,one,two,auto}.o -o "$target/t$pad"
        "$target/t$pad"
        nm -n "$target/t$pad" | grep -E ' (cc|one|two|auto)_(axpy|clamp|dot|dot2|sum)$' >"$target/p$pad"
    done
done
