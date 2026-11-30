#!/bin/bash
cd ~/buster-fast-bench/2826-claude-f6fq0o
EXCLUSIVE_OWNER=claude-2826-f6fq0o EXCLUSIVE_TITLE="Memory value numbering: bake shipped znver5 build (#2826)" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/2826 ~/buster-fast-bench/exclusive.sh timeout -k 5 300 ./z-exp9.link bake-tables z-exp9 || { echo bake failed; exit 1; }
./z-exp9 --version > /dev/null || { echo bad z-exp9; exit 1; }
./run3.sh
