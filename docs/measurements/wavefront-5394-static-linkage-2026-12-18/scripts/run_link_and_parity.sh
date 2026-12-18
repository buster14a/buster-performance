#!/usr/bin/env bash
set -euo pipefail
export LC_ALL=C
export TZ=UTC

ROOT="$HOME/buster-fast-bench/5394-agy"
HOST_DIR="$HOME/buster-fast-bench"
CLANG="$HOME/.cache/buster/benchpress-clang/efdd1dbd089b99bfcfcde7b8eb1236163f2e88df5a981cca4f783ec9cb5e0378/bin/clang"
LLD="$HOME/.cache/buster/benchpress-clang/efdd1dbd089b99bfcfcde7b8eb1236163f2e88df5a981cca4f783ec9cb5e0378/bin/ld.lld"
CORP="/var/lib/buster-9700x/corpora/preprocessor-391e729af658"
LUA_SRC="$HOME/buster-fast-bench/census-5321-5287/corpora/lua-5.4.8/src"
RAD_ROOT="$HOME/buster-fast-bench/census-5254-5282-5289/corpora/rad/raddebugger"
BUSTER_LD="$ROOT/head/build/cmake/native/Release/buster-ld"
export EXCLUSIVE_OWNER="agy-5394"
export EXCLUSIVE_LINK="https://github.com/buster14a/buster/issues/5394"
unset BUSTER_9700X_HELD

OUT="/dev/shm/p5394_lr_$$"
trap 'rm -rf "$OUT"' EXIT
mkdir -p "$OUT"/{base,head,links,links/lld,links/bld,links/b3,links/win,links/run}
mkdir -p "$OUT/base/lua33" "$OUT/head/lua33" "$OUT/base/musl1336" "$OUT/head/musl1336"

MUSL="$CORP/libc/musl"
MUSL_FLAGS=(-std=c99 -nostdinc -ffreestanding -D_XOPEN_SOURCE=700
    "-I$MUSL/arch/x86_64" "-I$MUSL/arch/generic"
    "-I$CORP/musl-generated/obj/src/internal" "-I$MUSL/src/include" "-I$MUSL/src/internal"
    "-I$CORP/musl-generated/obj/include" "-I$MUSL/include")
declare -A seen_m=()
MUSL_FILES=()
for f in "$MUSL/src/"*/x86_64/*.c "$MUSL/src/"*/*.c; do
    base=${f##*/}
    if [[ ! -v "seen_m[$base]" ]]; then
        MUSL_FILES+=("$f")
        seen_m[$base]=1
    fi
done
LUA_FLAGS=(-std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX)
LUA_FILES=()
for f in "$LUA_SRC/"*.c; do
    if [[ ${f##*/} != luac.c ]]; then LUA_FILES+=("$f"); fi
done

EXCLUSIVE_TITLE="Link-and-run (buster-ld + lld + clang) & non-RAD SHA-256 parity (#5394)" \
    "$HOST_DIR/exclusive.sh" timeout -k 5 180 bash -ec '
    clang="$1"; lld="$2"; bld="$3"; out="$4"; corp="$5"; rad="$6"; bin="$7"; shift 7
    lua_args=(); while [[ "$1" != "--MUSL--" ]]; do lua_args+=("$1"); shift; done; shift
    musl_args=("$@")

    for arm in base head; do
        cc="$bin/buster-wf-cc-$arm"
        "$cc" -c -w "-I$corp/sqlite" "$corp/sqlite/sqlite3.c" -o "$out/$arm/sqlite3.o"
        "$cc" -c -w "-I$corp/sqlite" "$corp/sqlite/shell.c" -o "$out/$arm/shell.o"
        (cd "$out/$arm/lua33" && "$cc" -c -w "${lua_args[@]}")
        (cd "$out/$arm/musl1336" && "$cc" -c -w "${musl_args[@]}")
    done

    # 0. Exact byte-for-byte parity on sqlite3, shell, lua33 (33), musl1336 (1,336)
    cmp -s "$out/base/sqlite3.o" "$out/head/sqlite3.o"
    cmp -s "$out/base/shell.o" "$out/head/shell.o"
    for f in "$out/base/lua33/"*.o; do cmp -s "$f" "$out/head/lua33/$(basename "$f")"; done
    for f in "$out/base/musl1336/"*.o; do cmp -s "$f" "$out/head/musl1336/$(basename "$f")"; done
    echo "NON_RAD_PARITY_EXACT: sqlite3(1) + shell(1) + lua33(33) + musl1336(1336) = 1371/1371 byte-identical"

    # Compile RAD objects with head
    cc="$bin/buster-wf-cc-head"
    for target in radbin lnk raddbg; do
        case "$target" in
            lnk) unit=linker/lnk ;;
            *) unit="$target/${target}_main" ;;
        esac
        (cd "$rad/build" && "$cc" -c -w -O0 -mcx16 -DBUILD_DEBUG=1 -D_GNU_SOURCE -D_USE_MATH_DEFINES \
            -Dstrdup=_strdup -Dgnu_printf=printf -DLNX_WM_ICON=1 -DBUILD_GIT_HASH=\"5b0d5f6\" \
            -DBUILD_GIT_HASH_FULL=5b0d5f67a46af5fffa52322e95a116dabf393103 \
            -nostdinc -I../src -I../local -I../../headers/gui/freetype2 -I../../headers/gui/libpng16 \
            -isystem ../../headers/gui -isystem ../../headers/clang -isystem ../../headers/system \
            "../src/$unit.c" -o "$out/head/$target.o")
    done

    # 1. sqlite3 + shell linked with lld AND buster-ld
    "$clang" -no-pie --ld-path="$lld" "$out/head/sqlite3.o" "$out/head/shell.o" -lpthread -ldl -lm -o "$out/links/lld/sqlite3"
    "$clang" -no-pie --ld-path="$bld" "$out/head/sqlite3.o" "$out/head/shell.o" -lpthread -ldl -lm -o "$out/links/bld/sqlite3"
    "$out/links/lld/sqlite3" :memory: "select 6*7, typeof(1.5);" > "$out/links/sql_lld.txt"
    "$out/links/bld/sqlite3" :memory: "select 6*7, typeof(1.5);" > "$out/links/sql_bld.txt"
    cmp -s "$out/links/sql_lld.txt" "$out/links/sql_bld.txt"
    echo "sqlite3+shell (lld & buster-ld): $(cat "$out/links/sql_bld.txt")"

    # 2. lua33 linked with lld AND buster-ld
    "$clang" -no-pie --ld-path="$lld" "$out/head/lua33/"*.o -lm -ldl -o "$out/links/lld/lua"
    "$clang" -no-pie --ld-path="$bld" "$out/head/lua33/"*.o -lm -ldl -o "$out/links/bld/lua"
    "$out/links/lld/lua" -e "local s=0; for i=1,100 do s=s+i end; print(s)" > "$out/links/lua_lld.txt"
    "$out/links/bld/lua" -e "local s=0; for i=1,100 do s=s+i end; print(s)" > "$out/links/lua_bld.txt"
    cmp -s "$out/links/lua_lld.txt" "$out/links/lua_bld.txt"
    echo "lua33 (lld & buster-ld): $(cat "$out/links/lua_bld.txt")"

    # 3. RAD radbin, lnk, raddbg linked with lld AND buster-ld
    "$clang" -c -O2 -w -msse2 "$rad/src/third_party/blake3/blake3_sse2_x86-64_unix.S" -o "$out/links/b3/b3_sse2.o"
    "$clang" -c -O2 -w -msse4.1 "$rad/src/third_party/blake3/blake3_sse41_x86-64_unix.S" -o "$out/links/b3/b3_sse41.o"
    "$clang" -c -O2 -w -mavx2 "$rad/src/third_party/blake3/blake3_avx2_x86-64_unix.S" -o "$out/links/b3/b3_avx2.o"
    "$clang" -c -O2 -w -mavx512f -mavx512vl "$rad/src/third_party/blake3/blake3_avx512_x86-64_unix.S" -o "$out/links/b3/b3_avx512.o"
    b3=("$out/links/b3/b3_sse2.o" "$out/links/b3/b3_sse41.o" "$out/links/b3/b3_avx2.o" "$out/links/b3/b3_avx512.o")

    for target in radbin lnk raddbg; do
        libs=(-latomic -lpthread -lm -lrt -ldl)
        if [[ "$target" == "raddbg" ]]; then
            libs+=(-lX11 -lXext -lXfixes -lXrandr -lGL -lEGL -lfreetype)
        fi
        "$clang" -no-pie --ld-path="$lld" "$out/head/$target.o" "${b3[@]}" "${libs[@]}" -o "$out/links/lld/$target"
        "$clang" -no-pie --ld-path="$bld" "$out/head/$target.o" "${b3[@]}" "${libs[@]}" -o "$out/links/bld/$target"
        echo "$target linked OK (lld & buster-ld)"
    done

    # Run radbin --rdi and raddbg --bin --rdi with deterministic --thread_count:1 and identical --out path
    rm -f "$out/links/run/out.rdi"
    HOME="$out/links/run" "$out/links/lld/radbin" --rdi "$out/links/lld/sqlite3" "--out:$out/links/run/out.rdi" --thread_count:1
    cp "$out/links/run/out.rdi" "$out/links/radbin_lld.rdi"
    rm -f "$out/links/run/out.rdi"
    HOME="$out/links/run" "$out/links/bld/radbin" --rdi "$out/links/lld/sqlite3" "--out:$out/links/run/out.rdi" --thread_count:1
    cp "$out/links/run/out.rdi" "$out/links/radbin_bld.rdi"
    cmp -s "$out/links/radbin_lld.rdi" "$out/links/radbin_bld.rdi"
    echo "radbin --rdi (lld == buster-ld): $(stat -c%s "$out/links/radbin_bld.rdi") bytes identical"

    rm -f "$out/links/run/out.rdi"
    HOME="$out/links/run" "$out/links/lld/raddbg" --bin --rdi "$out/links/lld/sqlite3" "--out:$out/links/run/out.rdi" --thread_count:1
    cp "$out/links/run/out.rdi" "$out/links/raddbg_lld.rdi"
    rm -f "$out/links/run/out.rdi"
    HOME="$out/links/run" "$out/links/bld/raddbg" --bin --rdi "$out/links/lld/sqlite3" "--out:$out/links/run/out.rdi" --thread_count:1
    cp "$out/links/run/out.rdi" "$out/links/raddbg_bld.rdi"
    cmp -s "$out/links/raddbg_lld.rdi" "$out/links/raddbg_bld.rdi"
    echo "raddbg --bin --rdi (lld == buster-ld): $(stat -c%s "$out/links/raddbg_bld.rdi") bytes identical"

    # Run lnk /BREPRO on Windows COFF objects comparing lld-linked lnk vs buster-ld-linked lnk
    printf "int add1(int x) { return x + 1; }\n" > "$out/links/win/u0.c"
    printf "int add1(int); int mainCRTStartup(void) { return add1(41); }\nint _fltused = 0;\n" > "$out/links/win/u1.c"
    "$clang" --target=x86_64-pc-windows-msvc -c -O0 -g -gcodeview -fno-builtin -fno-stack-protector -w "$out/links/win/u0.c" -o "$out/links/win/u0.obj"
    "$clang" --target=x86_64-pc-windows-msvc -c -O0 -g -gcodeview -fno-builtin -fno-stack-protector -w "$out/links/win/u1.c" -o "$out/links/win/u1.obj"
    (cd "$out/links/win" && HOME="$out/links/run" "$out/links/lld/lnk" /NOLOGO /MACHINE:X64 /SUBSYSTEM:CONSOLE /ENTRY:mainCRTStartup /BREPRO /DEBUG:FULL /PDB:win.pdb /OUT:win.exe u0.obj u1.obj)
    cp "$out/links/win/win.exe" "$out/links/win_lld.exe"
    rm -f "$out/links/win/win.exe" "$out/links/win/win.pdb" "$out/links/win/win.rdi"
    (cd "$out/links/win" && HOME="$out/links/run" "$out/links/bld/lnk" /NOLOGO /MACHINE:X64 /SUBSYSTEM:CONSOLE /ENTRY:mainCRTStartup /BREPRO /DEBUG:FULL /PDB:win.pdb /OUT:win.exe u0.obj u1.obj)
    cp "$out/links/win/win.exe" "$out/links/win_bld.exe"
    cmp -s "$out/links/win_lld.exe" "$out/links/win_bld.exe"
    echo "lnk /BREPRO PE link (lld == buster-ld): $(stat -c%s "$out/links/win_bld.exe") bytes identical"

    echo "ALL_LINK_RUN_AND_PARITY_OK"
' -- "$CLANG" "$LLD" "$BUSTER_LD" "$OUT" "$CORP" "$RAD_ROOT" "$ROOT/bin" "${LUA_FLAGS[@]}" "${LUA_FILES[@]}" --MUSL-- "${MUSL_FLAGS[@]}" "${MUSL_FILES[@]}" \
    2>&1 | tee "$ROOT/results/crosscheck/link_run.log"
