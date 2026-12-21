#!/bin/bash
# check.sh: outputs of both arms (speedtest1 --verify hash, Lua script output, radbin's .rdi) and both compilers'
# objects; call it through exclusive.sh with a timeout.
set -u
D=$HOME/buster-fast-bench/5744-claude
W=/dev/shm/5744-claude
mkdir -p "$W/home" "$D/out"
cp "$D/raddbg_c0g" "$W/raddbg_c0g"
for cfg in base head
do
    B=$D/bin/$cfg
    rm -f "$W/v.db"*
    echo "$cfg st $(taskset -c 2 "$B/speedtest1" --shrink-memory --reprepare --journal wal --size 5 --heap 40000000 64 --testset mix1 --verify "$W/v.db" 2>&1 | grep 'Verification Hash')"
    for s in arithmetic calls closures strings tables
    do
        echo "$cfg lua_$s $(taskset -c 2 "$B/lua" "$D/lua/$s.lua" 2>&1 | sha256sum | cut -c1-16)"
    done
    rm -f "$W/out.rdi"
    HOME=$W/home taskset -c 2 "$B/radbin" --rdi "$W/raddbg_c0g" "--out:$W/out.rdi" --thread_count:1 > /dev/null 2>&1
    echo "$cfg rad $? $(sha256sum < "$W/out.rdi" | cut -c1-16)"
    "$D/cc/$cfg" --version > /dev/null 2>&1; echo "$cfg cc_version_exit $?"
    taskset -c 2 "$D/cc/$cfg" -c -w -DSQLITE_OMIT_LOAD_EXTENSION -DSQLITE_THREADSAFE=0 -DSQLITE_ENABLE_MEMSYS5 -DSQLITE_ENABLE_RTREE -I"$D/inputs/sqlite" "$D/inputs/sqlite/sqlite3.c" -o "$W/sq_$cfg.o"
    echo "$cfg cc_sqlite $? $(sha256sum < "$W/sq_$cfg.o" | cut -c1-16)"
    (cd "$D/inputs/raddebugger/build" && taskset -c 2 "$D/cc/$cfg" -c -w -mcx16 -DBUILD_DEBUG=1 -D_GNU_SOURCE -D_USE_MATH_DEFINES -Dstrdup=_strdup -Dgnu_printf=printf -DLNX_WM_ICON=1 -DBUILD_GIT_HASH=\"5b0d5f6\" -DBUILD_GIT_HASH_FULL=5b0d5f67a46af5fffa52322e95a116dabf393103 -I../src -I../local $(pkg-config --cflags freetype2) ../src/raddbg/raddbg_main.c -o "$W/rd_$cfg.o" 2>&1 | tail -2)
    echo "$cfg cc_raddbg $? $(sha256sum < "$W/rd_$cfg.o" | cut -c1-16)"
done
