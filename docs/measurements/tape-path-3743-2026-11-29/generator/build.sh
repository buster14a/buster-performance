#!/bin/bash
# build.sh [debug|release]: the generator's harness from the worktree's sources.
cd "$(dirname "$0")"
mode=${1:-debug}
flags="-march=native -I/home/user/wt-gen/src -fwrapv -funsigned-char -fno-strict-aliasing -Wall -Wno-unused-function"
if [ "$mode" = release ]; then clang -O3 -g $flags gen_main.c -o gen-release; else clang -O1 -g $flags gen_main.c -o gen-debug; fi
