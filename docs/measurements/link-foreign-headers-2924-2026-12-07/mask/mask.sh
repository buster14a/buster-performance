#!/bin/bash
cd ~/buster-fast-bench/3453-index-claude-fable/mask || exit 1
export EXCLUSIVE_OWNER=claude-fable-2924 EXCLUSIVE_TITLE='link-foreign twins census' EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/2924
clang -O2 -march=native -o maskload chase.c || exit 1
for mb in 16 2048; do ~/buster-fast-bench/exclusive.sh taskset -c 2 ./maskload $mb > out-$mb.txt 2>&1; done
echo done > done
