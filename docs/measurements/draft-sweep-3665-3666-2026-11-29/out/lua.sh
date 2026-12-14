#!/bin/bash
for f in /home/david/buster-fast-bench/3309-claude/inputs/lua-5.4.8/src/*.c; do "$1" -c $f -o /tmp/claude13zbaj-lua.o; done
