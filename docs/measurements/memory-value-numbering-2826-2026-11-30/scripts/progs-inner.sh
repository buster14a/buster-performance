#!/bin/bash
# Build speedtest1 and Lua by each mode as objects, link each at 8 pads, check outputs. Runs under the lock.
set -euo pipefail
D=$HOME/buster-fast-bench/2826-claude-qnjokv
C=$D/${COMPILER_DIR:-src}/build/compiler
OUT=$D/${OUT:-progs}
clang=$HOME/.cache/buster/benchpress-clang/efdd1dbd089b99bfcfcde7b8eb1236163f2e88df5a981cca4f783ec9cb5e0378/bin/clang
sqlite=/var/lib/buster-9700x/corpora/preprocessor-391e729af658/sqlite
L=$D/inputs/lua-5.4.8/src
mkdir -p $OUT && cd $OUT
printf '#include "sqlite3.c"\n#define randomFunc speedtest1_randomFunc\n#include "speedtest1.c"\n' > speedtest1-unity.c
units=(lapi lcode lctype ldebug ldo ldump lfunc lgc llex lmem lobject lopcodes lparser lstate lstring ltable ltm lundump lvm lzio lauxlib lbaselib lcorolib ldblib liolib lmathlib loadlib loslib lstrlib ltablib lutf8lib linit lua)
"$C" --version > /dev/null
for spec in $MODES; do
    mode=${spec%%:*}
    policy=${spec#*:}
    args=(--tier1 -fno-asynchronous-unwind-tables)
    if [[ $policy != none ]]; then args+=(--tier1-passes=+memory); fi
    BUSTER_MEMORY_POLICY=${policy/none/0} taskset -c 2 "$C" "${args[@]}" -DSQLITE_OMIT_LOAD_EXTENSION -DSQLITE_THREADSAFE=0 -DSQLITE_ENABLE_MEMSYS5 -DSQLITE_ENABLE_RTREE -I"$sqlite" -I"$D/inputs" -c speedtest1-unity.c -o "speedtest1-$mode.o"
    objects=()
    for unit in "${units[@]}"; do
        BUSTER_MEMORY_POLICY=${policy/none/0} taskset -c 2 "$C" "${args[@]}" -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX -c "$L/$unit.c" -o "lua-$unit-$mode.o"
        objects+=("lua-$unit-$mode.o")
    done
    for pad in 0 16 32 48 64 80 96 112; do
        printf '.text\n.p2align 4\n.fill %d,1,0x90\n.section .note.GNU-stack,"",@progbits\n' "$pad" > "pad-$pad.s"
        "$clang" -c "pad-$pad.s" -o "pad-$pad.o"
        "$clang" -no-pie "pad-$pad.o" "speedtest1-$mode.o" -lm -o "sqlite-$mode-$pad"
        "$clang" -no-pie "pad-$pad.o" "${objects[@]}" -lm -ldl -o "lua-$mode-$pad"
    done
    # Outputs: speedtest1's verification hash and each script's output, at pad 0 and pad 112.
    for pad in 0 112; do
        rm -f verify.db*
        taskset -c 2 ./sqlite-$mode-$pad --verify --shrink-memory --reprepare --stats --journal wal --size 5 --heap 40000000 64 --testset mix1 verify.db | grep -i "verification hash" | sed "s/^/$mode $pad /" >> verify.txt
        for s in arithmetic calls tables strings closures; do
            printf '%s %s %s %s\n' "$mode" "$pad" "$s" "$(taskset -c 2 ./lua-$mode-$pad $D/inputs/lua/$s.lua | sha256sum | cut -c1-16)" >> verify.txt
        done
    done
done
sha256sum *.o > objects.sha256
nm -n sqlite-*-* lua-*-* 2>/dev/null | grep -c " T main$"
echo progs done
