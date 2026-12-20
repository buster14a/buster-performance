#!/usr/bin/env bash
set -euo pipefail
W="$HOME/buster-fast-bench/5523-antigravity"
INP="$HOME/buster-fast-bench/5270-agy/inputs"
CORP="/var/lib/buster-9700x/corpora/preprocessor-391e729af658"
LOG="$W/logs/run2_correctness.log"

{
    echo "=== BEFORE ==="
    cat /proc/loadavg
    ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -n 12
} > "$W/logs/run2_env.log"

{
    echo "=== 1. OP-FAMILIES (5/5) ==="
    taskset -c 2 "$W/bin/arm1_p0" --op-families
    taskset -c 2 "$W/bin/arm2_p0" --op-families

    echo "=== 2. C-TESTSUITE (220/220) ==="
    taskset -c 2 "$W/bin/arm1_p0" --ctest "$W/c-testsuite/single-exec"
    taskset -c 2 "$W/bin/arm2_p0" --ctest "$W/c-testsuite/single-exec"

    echo "=== 3. SQLITE3 (official wf_bench flags: -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION) ==="
    SQL_FLAGS=(-w "-I$CORP/sqlite" -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION)
    taskset -c 2 "$W/bin/arm1_p0" --file "$CORP/sqlite/sqlite3.c" --require-fn sqlite3VdbeExec --require-fn yy_reduce --dump-fn sqlite3VdbeExec "$W/dumps/arm1_sqlite3VdbeExec.ir" "${SQL_FLAGS[@]}"
    taskset -c 2 "$W/bin/arm2_p0" --file "$CORP/sqlite/sqlite3.c" --require-fn sqlite3VdbeExec --require-fn yy_reduce --dump-fn sqlite3VdbeExec "$W/dumps/arm2_sqlite3VdbeExec.ir" --dump-bin "$W/dumps/arm2_sqlite3.wfir" "${SQL_FLAGS[@]}"
    taskset -c 2 "$W/bin/arm1_p0" --file "$CORP/sqlite/sqlite3.c" --dump-fn yy_reduce "$W/dumps/arm1_yy_reduce.ir" "${SQL_FLAGS[@]}"
    taskset -c 2 "$W/bin/arm2_p0" --file "$CORP/sqlite/sqlite3.c" --dump-fn yy_reduce "$W/dumps/arm2_yy_reduce.ir" "${SQL_FLAGS[@]}"

    echo "=== 4. LUA33 + lvm.c (luaV_execute) ==="
    LUA_FLAGS=(-w -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX)
    taskset -c 2 "$W/bin/arm1_p0" --batch "$INP/lua33.list" "${LUA_FLAGS[@]}"
    taskset -c 2 "$W/bin/arm2_p0" --batch "$INP/lua33.list" "${LUA_FLAGS[@]}"
    taskset -c 2 "$W/bin/arm1_p0" --file "$INP/lua/src/lvm.c" --require-fn luaV_execute --dump-fn luaV_execute "$W/dumps/arm1_luaV_execute.ir" "${LUA_FLAGS[@]}"
    taskset -c 2 "$W/bin/arm2_p0" --file "$INP/lua/src/lvm.c" --require-fn luaV_execute --dump-fn luaV_execute "$W/dumps/arm2_luaV_execute.ir" --dump-bin "$W/dumps/arm2_lvm.wfir" "${LUA_FLAGS[@]}"

    echo "=== 5. MUSL 1336 ==="
    MUSL_FLAGS=(-w -std=c99 -nostdinc -ffreestanding -D_XOPEN_SOURCE=700 \
        "-I$CORP/libc/musl/arch/x86_64" "-I$CORP/libc/musl/arch/generic" \
        "-I$CORP/musl-generated/obj/src/internal" "-I$CORP/libc/musl/src/include" \
        "-I$CORP/libc/musl/src/internal" "-I$CORP/musl-generated/obj/include" \
        "-I$CORP/libc/musl/include")
    taskset -c 2 "$W/bin/arm1_p0" --batch "$INP/musl1336.list" "${MUSL_FLAGS[@]}"
    taskset -c 2 "$W/bin/arm2_p0" --batch "$INP/musl1336.list" "${MUSL_FLAGS[@]}"

    echo "=== 6. RADDBG (raddbg_main.c --unity-lazy) ==="
    RAD_FLAGS=(--unity-lazy -w -mcx16 -DBUILD_DEBUG=1 -D_GNU_SOURCE -D_USE_MATH_DEFINES \
        -Dstrdup=_strdup -Dgnu_printf=printf -DLNX_WM_ICON=1 \
        '-DBUILD_GIT_HASH="5b0d5f6"' -DBUILD_GIT_HASH_FULL=5b0d5f67a46af5fffa52322e95a116dabf393103 \
        "-I$INP/raddebugger/src" "-I$INP/raddebugger/build" -I/usr/include/freetype2)
    taskset -c 2 "$W/bin/arm1_p0" --file "$INP/raddebugger/src/raddbg/raddbg_main.c" "${RAD_FLAGS[@]}"
    taskset -c 2 "$W/bin/arm2_p0" --file "$INP/raddebugger/src/raddbg/raddbg_main.c" --dump-bin "$W/dumps/arm2_raddbg.wfir" "${RAD_FLAGS[@]}"

    echo "=== 7. WFIRBIN1 SIZES & SHA256 ==="
    ls -la "$W/dumps/"*.wfir
    sha256sum "$W/dumps/"*.wfir

    echo "=== 8. MANDATORY CANONICAL IR LINE STATS ==="
    wc -l "$W/dumps/"arm*_*.ir
    for fn in sqlite3VdbeExec yy_reduce luaV_execute; do
        echo "--- diff stat $fn ---"
        diff -u "$W/dumps/arm1_${fn}.ir" "$W/dumps/arm2_${fn}.ir" | wc -l || true
    done
} | tee "$LOG"

{
    echo "=== AFTER ==="
    cat /proc/loadavg
    ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -n 12
} >> "$W/logs/run2_env.log"
echo "RUN2_CORRECTNESS_OK"
