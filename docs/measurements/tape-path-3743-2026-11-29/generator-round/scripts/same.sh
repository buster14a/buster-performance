#!/bin/bash
# same.sh: the working tree's tape path built as tape-new, the corpus compiled, its hashes against base/hashes.txt.
cd /home/user/work/gen2
B=/home/user/buster
clang -O2 -g -march=native -I$B/src -fwrapv -funsigned-char -fno-strict-aliasing -w /home/user/work/int/tape_main.c $B/src/buster/compiler/c_tape.c -o tape-new 2>&1 | grep -E "error" -A4 | head -20
./objs.sh tape-new new > /tmp/claude-0/objs-new.log 2>&1
if cmp -s base/hashes.txt new/hashes.txt; then echo "objects: the same as the first generator's ($(tail -n 1 /tmp/claude-0/objs-new.log))"; else echo "objects DIFFER: $(diff base/hashes.txt new/hashes.txt | grep -c '^>') lines"; diff base/hashes.txt new/hashes.txt | grep '^>' | head -8; fi
