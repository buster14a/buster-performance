#!/bin/bash
set -e
mapfile -t mf < /home/david/buster-fast-bench/5562-claude/musl.list; mapfile -t lf < /home/david/buster-fast-bench/5562-claude/lua.list
for arm in base head; do
  dir=/dev/shm/wf5562.COviMt/eq/$arm; [ $arm = base ] && dir=/dev/shm/wf5562.COviMt/eq/a || dir=/dev/shm/wf5562.COviMt/eq/b
  cd $dir
  /home/david/buster-fast-bench/5562-claude/bin/buster-wf-cc-$arm -w -c -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION -I/home/david/buster-fast-bench/5562-claude/inputs/corpus/sqlite /home/david/buster-fast-bench/5562-claude/inputs/corpus/sqlite/sqlite3.c -o sqlite3.o
  /home/david/buster-fast-bench/5562-claude/bin/buster-wf-cc-$arm -w -std=c99 -nostdinc -ffreestanding -D_XOPEN_SOURCE=700 -I/home/david/buster-fast-bench/5562-claude/inputs/corpus/libc/musl/arch/x86_64 -I/home/david/buster-fast-bench/5562-claude/inputs/corpus/libc/musl/arch/generic -I/home/david/buster-fast-bench/5562-claude/inputs/corpus/musl-generated/obj/src/internal -I/home/david/buster-fast-bench/5562-claude/inputs/corpus/libc/musl/src/include -I/home/david/buster-fast-bench/5562-claude/inputs/corpus/libc/musl/src/internal -I/home/david/buster-fast-bench/5562-claude/inputs/corpus/musl-generated/obj/include -I/home/david/buster-fast-bench/5562-claude/inputs/corpus/libc/musl/include -c "${mf[@]}"
  /home/david/buster-fast-bench/5562-claude/bin/buster-wf-cc-$arm -w -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX -c "${lf[@]}"
done
