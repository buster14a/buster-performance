#!/usr/bin/env bash
set -euo pipefail
# bench4.sh COMPILER TAG: measures all four testing projects (SQLite, RAD Debugger, Lua, musl)
# single-threaded on CPU 2 under separate short exclusive.sh holds.
BIN="$1"
TAG="$2"
DIR="$HOME/buster-fast-bench/antigravity-perf"
OUT="$DIR/results/$TAG"
mkdir -p "$OUT"

CORPUS="/var/lib/buster-9700x/corpora/preprocessor-391e729af658"
LUA_SRC="$HOME/buster-fast-bench/3479-codex-5Wh69P0d/2818/lua-5.4.8/src"
RAD_DIR="$HOME/buster-fast-bench/tape-9700x-codex-YQxyEjQG/freeze"
RUNLIST="$HOME/buster-fast-bench/3743-claude/small/bin/runlist"

export EXCLUSIVE_OWNER=antigravity-perf
export EXCLUSIVE_TITLE="4-project ST benchmark ($TAG)"
export EXCLUSIVE_LINK="antigravity-session-44b03e8f"

# Generate Lua (33 units, excluding luac.c) and musl (1355 units) command lists
LUA_LIST="$OUT/lua.list"
MUSL_LIST="$OUT/musl.list"
: > "$LUA_LIST"
LUA_FILES=()
for f in "$LUA_SRC"/*.c; do
    base=$(basename "$f")
    [ "$base" = "luac.c" ] && continue
    LUA_FILES+=("$f")
    echo "$BIN -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX -c $f -o ${base%.c}.o" >> "$LUA_LIST"
done

MUSL="$CORPUS/libc/musl"
MUSL_FLAGS=(-std=c99 -nostdinc -ffreestanding -D_XOPEN_SOURCE=700 \
    "-I$MUSL/arch/x86_64" "-I$MUSL/arch/generic" \
    "-I$CORPUS/musl-generated/obj/src/internal" \
    "-I$MUSL/src/include" "-I$MUSL/src/internal" \
    "-I$CORPUS/musl-generated/obj/include" "-I$MUSL/include")
: > "$MUSL_LIST"
MUSL_FILES=()
declare -A SEEN_BASE=()
MUSL_MF_FILES=()
for f in "$MUSL"/src/*/x86_64/*.c "$MUSL"/src/*/*.c; do
    [ -f "$f" ] || continue
    MUSL_FILES+=("$f")
    rel="${f#"$MUSL/"}"
    obj="${rel//\//_}"
    obj="${obj%.c}.o"
    echo "$BIN ${MUSL_FLAGS[*]} -c $f -o $obj" >> "$MUSL_LIST"
    base=$(basename "$f")
    if [ -z "${SEEN_BASE[$base]+x}" ]; then
        SEEN_BASE[$base]=1
        MUSL_MF_FILES+=("$f")
    fi
done

echo "TAG=$TAG BIN=$BIN LUA_UNITS=${#LUA_FILES[@]} MUSL_UNITS=${#MUSL_FILES[@]} MUSL_MF_UNITS=${#MUSL_MF_FILES[@]}" | tee "$OUT/summary.txt"

# Hold 1: SQLite + RAD Debugger (5 unity units)
cat > "$OUT/hold1.sh" <<EOF
#!/usr/bin/env bash
set -euo pipefail
echo "=== LOAD BEFORE ==="
cat /proc/loadavg
ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -6
SHM=\$(mktemp -d /dev/shm/ag-perf-h1.XXXXXX)
trap 'rm -rf "\$SHM"' EXIT
EVENTS="task-clock,cycles:u,instructions:u,branch-misses:u,cycles:k,instructions:k,page-faults"

SQL_FLAGS=(--predefines "$CORPUS/provenance/gnu17-pinned-predefines.txt" --clang-features --target=x86_64-linux-gnu -march=znver5 -std=gnu17 -nostdinc -isystem "$CORPUS/headers/usr/lib/clang/23/include" -isystem "$CORPUS/headers/usr/local/include" -isystem "$CORPUS/headers/usr/include" -DSQLITE_OMIT_LOAD_EXTENSION -DSQLITE_THREADSAFE=0 -DSQLITE_ENABLE_MEMSYS5 -DSQLITE_ENABLE_RTREE "-I$CORPUS/sqlite" "$CORPUS/sqlite/sqlite3.c")
taskset -c 2 "$BIN" -c "\${SQL_FLAGS[@]}" -o "\$SHM/sqlite3.o"
echo "=== SQLITE COMMENT: \$(readelf -p .comment "\$SHM/sqlite3.o" | grep -o 'buster[^ ]* [a-z]*' | head -1) SIZE: \$(stat -c%s "\$SHM/sqlite3.o") ==="
echo "=== SQLITE (9507037 B) ==="
taskset -c 2 perf stat -r 15 -e "\$EVENTS" "$BIN" -c "\${SQL_FLAGS[@]}" -o "\$SHM/sqlite3.o" 2>&1

cd "$RAD_DIR/raddebugger/build"
source ../../options.sh
for u in "\${rad_units[@]}"; do
    base=\$(basename "\$u")
    taskset -c 2 "$BIN" "\${rad_flags[@]}" "../src/\${u}.c" -o "\$SHM/\${base}.o"
    echo "=== RAD \${base} COMMENT: \$(readelf -p .comment "\$SHM/\${base}.o" | grep -o 'buster[^ ]* [a-z]*' | head -1) SIZE: \$(stat -c%s "\$SHM/\${base}.o") ==="
    taskset -c 2 perf stat -r 7 -e "\$EVENTS" "$BIN" "\${rad_flags[@]}" "../src/\${u}.c" -o "\$SHM/\${base}.o" 2>&1
done
echo "=== LOAD AFTER ==="
cat /proc/loadavg
ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -6
EOF
chmod +x "$OUT/hold1.sh"

# Hold 2: Lua (per-proc + multi-file) + musl (per-proc + multi-file) + bailout census
cat > "$OUT/hold2.sh" <<EOF
#!/usr/bin/env bash
set -euo pipefail
echo "=== LOAD BEFORE ==="
cat /proc/loadavg
ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -6
SHM=\$(mktemp -d /dev/shm/ag-perf-h2.XXXXXX)
trap 'rm -rf "\$SHM"' EXIT
EVENTS="task-clock,cycles:u,instructions:u,branch-misses:u,cycles:k,instructions:k,page-faults"

mkdir -p "\$SHM/lua_pp" "\$SHM/lua_mf"
rm -f "$OUT/lua.bails"
BUSTER_TEST_TAPE_BAILS="$OUT/lua.bails" taskset -c 2 "$RUNLIST" -C "\$SHM/lua_pp" "$LUA_LIST"
echo "=== LUA PER-PROC COMMENTS: \$(for f in "\$SHM/lua_pp"/*.o; do readelf -p .comment "\$f" | grep -o 'buster[a-z -]*' | head -1; done | sort | uniq -c | tr '\n' ' ') ==="
echo "=== LUA PER-PROC (33 units) ==="
taskset -c 2 perf stat -r 5 -e "\$EVENTS" "$RUNLIST" -C "\$SHM/lua_pp" "$LUA_LIST" 2>&1

cd "\$SHM/lua_mf"
taskset -c 2 "$BIN" --lanes 1 -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX -c ${LUA_FILES[*]}
echo "=== LUA MULTI-FILE (33 units, 1 proc, 1 thread) ==="
taskset -c 2 perf stat -r 5 -e "\$EVENTS" "$BIN" --lanes 1 -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX -c ${LUA_FILES[*]} 2>&1

mkdir -p "\$SHM/musl_pp" "\$SHM/musl_mf"
rm -f "$OUT/musl.bails"
BUSTER_TEST_TAPE_BAILS="$OUT/musl.bails" taskset -c 2 "$RUNLIST" -C "\$SHM/musl_pp" "$MUSL_LIST"
echo "=== MUSL PER-PROC COMMENTS: \$(for f in "\$SHM/musl_pp"/*.o; do readelf -p .comment "\$f" | grep -o 'buster[a-z -]*' | head -1; done | sort | uniq -c | tr '\n' ' ') ==="
echo "=== MUSL PER-PROC (${#MUSL_FILES[@]} units) ==="
taskset -c 2 perf stat -r 2 -e "\$EVENTS" "$RUNLIST" -C "\$SHM/musl_pp" "$MUSL_LIST" 2>&1

cd "\$SHM/musl_mf"
taskset -c 2 "$BIN" --lanes 1 ${MUSL_FLAGS[*]} -c ${MUSL_MF_FILES[*]}
echo "=== MUSL MULTI-FILE (${#MUSL_MF_FILES[@]} units, 1 proc, 1 thread) ==="
taskset -c 2 perf stat -r 2 -e "\$EVENTS" "$BIN" --lanes 1 ${MUSL_FLAGS[*]} -c ${MUSL_MF_FILES[*]} 2>&1

echo "=== LOAD AFTER ==="
cat /proc/loadavg
ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -6
EOF
chmod +x "$OUT/hold2.sh"

"$HOME/buster-fast-bench/exclusive.sh" timeout -k 5 180 "$OUT/hold1.sh" > "$OUT/hold1.log" 2>&1
"$HOME/buster-fast-bench/exclusive.sh" timeout -k 5 180 "$OUT/hold2.sh" > "$OUT/hold2.log" 2>&1
echo "BENCH4_DONE $TAG"
