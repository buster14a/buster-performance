#!/usr/bin/env bash
set -euo pipefail

compiler="$PWD/native-entry/build/compiler"
input="$PWD/inputs"
sqlite=(--tier1 --lanes 1 -DSQLITE_OMIT_LOAD_EXTENSION -DSQLITE_THREADSAFE=0
        -DSQLITE_ENABLE_MEMSYS5 -DSQLITE_ENABLE_RTREE -I"$input/sqlite")
source_file="$input/st/speedtest1-unity.c"
out="$PWD/native-check"
case "$1" in
    output)
        mkdir -p "$out"
        "$compiler" "${sqlite[@]}" -fno-asynchronous-unwind-tables -c "$source_file" -o "$out/speedtest.o"
        "$compiler" "${sqlite[@]}" -fno-asynchronous-unwind-tables -S "$source_file" -o "$out/speedtest.s"
        as -o "$out/speedtest-asm.o" "$out/speedtest.s"
        cc -o "$out/direct" "$out/speedtest.o" -lm
        cc -o "$out/assembly" "$out/speedtest-asm.o" -lm
        objcopy --dump-section ".text=$out/direct.text" "$out/direct" "$out/direct.copy"
        objcopy --dump-section ".text=$out/assembly.text" "$out/assembly" "$out/assembly.copy"
        cmp "$out/direct.text" "$out/assembly.text"
        echo 'Native Tier 1 and its reassembled -S output have identical linked .text.'
        size -A "$out/speedtest.o"
        for index in {0..31}; do
            cc -o "$out/padding-$index" "pad/$index.o" "$out/speedtest.o" -lm
            objcopy --dump-section ".text=$out/padded.text" "$out/padding-$index" "$out/padded.copy"
            objcopy --dump-section ".text=$out/experimental.text" "exe/st-entry-$index" "$out/experimental.copy"
            cmp "$out/padded.text" "$out/experimental.text"
        done
        echo 'Native Tier 1 and the measured entry prototype have identical linked .text at all 32 paddings.'
        db=$(mktemp -d /dev/shm/st3909-native.XXXXXX)
        trap 'rm -rf "$db"' EXIT
        mkdir "$db/db" "$db/tmp"
        (cd "$db/db" && SQLITE_TMPDIR="$db/tmp" taskset -c 2 "$out/direct" --shrink-memory --reprepare --stats \
            --journal wal --size 5 --heap 40000000 64 --testset mix1 --verify speedtest1.db) > "$out/verify.txt" 2>&1
        grep -Fx 'Verification Hash: 1248168 a7fa3957840af6d608d53fcdd57a125b35385b9d1e813739' "$out/verify.txt"
        "$compiler" --tier1 --lanes 1 -fno-asynchronous-unwind-tables -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX \
            -c "$input/lua/lua-5.4.8/src/lvm.c" -o "$out/lvm.o"
        objcopy --dump-section ".text=$out/lvm.text" "$out/lvm.o" "$out/lvm.copy"
        objcopy --dump-section ".text=$out/lvm-base.text" "original/lvm.o" "$out/lvm-base.copy"
        cmp "$out/lvm.text" "$out/lvm-base.text"
        echo 'The Lua VM object has identical .text to the pinned baseline.'
        ;;
    metadata)
        mkdir -p "$out"
        "$compiler" "${sqlite[@]}" -g --verify -c "$source_file" -o "$out/verified.o"
        "$compiler" "${sqlite[@]}" -g --verify -S "$source_file" -o "$out/verified.s"
        as -o "$out/verified-asm.o" "$out/verified.s"
        readelf -SW "$out/verified.o" | awk '/\.eh_frame|\.debug_info|\.debug_line/ { print }'
        ;;
    lua)
        lua="$input/lua/lua-5.4.8/src"
        mkdir -p "$out/lua"
        for file in "$lua"/*.c; do
            unit=$(basename "$file" .c)
            [[ $unit == luac ]] && continue
            "$compiler" --tier1 --lanes 1 -fno-asynchronous-unwind-tables -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX \
                -c "$file" -o "$out/lua/$unit.o"
            objcopy -O binary -j .text "$out/lua/$unit.o" "$out/lua/changed.text"
            objcopy -O binary -j .text "original/$unit.o" "$out/lua/base.text"
            cmp "$out/lua/changed.text" "$out/lua/base.text"
        done
        printf 'All Lua translation units match the pinned baseline .text.\n'
        ;;
    tier1) "$compiler" test-tier1-emit ;;
    assembler) cd native-entry; "$compiler" test-assembly-output --cross-check ;;
    *) exit 2 ;;
esac
