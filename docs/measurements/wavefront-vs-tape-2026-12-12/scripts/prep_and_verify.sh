#!/usr/bin/env bash
set -euo pipefail
BASE="$HOME/buster-fast-bench/wf-vs-tape-agy"
TAPE="$BASE/bin/compiler-tape"
WF="$BASE/bin/buster-wf"
WF_LLD="$BASE/bin/buster-wf-lld"
CLANG="$HOME/.cache/buster/benchpress-clang/efdd1dbd089b99bfcfcde7b8eb1236163f2e88df5a981cca4f783ec9cb5e0378/bin/clang"
SYN="$BASE/synth"
CORPUS="/var/lib/buster-9700x/corpora/preprocessor-391e729af658"
LUA_SRC="$HOME/buster-fast-bench/wf-m1/corpora/lua-5.4.8/src"
RAD_ROOT="$BASE/rad/raddebugger-tape-5b0d5f6"
CTEST="$HOME/buster-fast-bench/wf-c-testsuite/tests/single-exec"

SHM=$(mktemp -d /dev/shm/agy-verify.XXXXXX)
trap 'rm -rf "$SHM"' EXIT

echo "=== 1. Generating synthetic corpora ==="
"$WF" --gen-corpus "$SYN/wf_9m5.c" 9507037
"$WF" --gen-sqlite-density "$SYN/wf_sqlite_9m5.c" 9507037
"$WF" --gen-sqlite-exact "$SYN/wf_sqlite_exact_9m5.c" 9507037
"$WF" --gen-sqlite-1x "$SYN/wf_sqlite_1x_9m5.c" 9507037
python3 "$BASE/scripts/gen_synth.py" "$SYN"

echo "=== 2. Verifying synthetic single-TU corpora (correctness + buster tape comment) ==="
cat > "$SHM/driver_wf.c" << 'EOF'
#include <stdio.h>
extern int wf_corpus_verify(void);
int main(void) { printf("%d\n", wf_corpus_verify()); return 0; }
EOF
cat > "$SHM/driver_syn.c" << 'EOF'
#include <stdio.h>
extern int syn_verify(void);
int main(void) { printf("%d\n", syn_verify()); return 0; }
EOF
"$CLANG" -O0 -c "$SHM/driver_wf.c" -o "$SHM/driver_wf.o"
"$CLANG" -O0 -c "$SHM/driver_syn.c" -o "$SHM/driver_syn.o"

text_size() {
    readelf -SW "$1" | sed 's/\[ *\([0-9]*\)\]/[\1]/' | awk '$2 == ".text" { printf "%d", strtonum("0x" $6) }'
}

for f in wf_9m5.c wf_sqlite_9m5.c wf_sqlite_exact_9m5.c wf_sqlite_1x_9m5.c \
         syn_dense_arith.c syn_comments_ifdef.c syn_macros_heavy.c syn_tables_init.c syn_fp_struct_abi.c; do
    src="$SYN/$f"
    bn="${f%.c}"
    drv="$SHM/driver_syn.o"
    case "$f" in wf_*) drv="$SHM/driver_wf.o" ;; esac
    rm -f "$SHM/bails.txt"
    BUSTER_TEST_TAPE_BAILS="$SHM/bails.txt" "$TAPE" -w -c "$src" -o "$SHM/$bn.tape.o"
    "$WF" -w -c "$src" -o "$SHM/$bn.wf.o"
    "$CLANG" -O0 -fwrapv -w -c "$src" -o "$SHM/$bn.clang.o"
    cmt=$(readelf -p .comment "$SHM/$bn.tape.o" | grep -o 'buster tape' || echo "NOT_TAPE")
    "$CLANG" -no-pie "$SHM/$bn.clang.o" "$drv" -o "$SHM/$bn.clang.exe"
    "$CLANG" -no-pie "$SHM/$bn.tape.o" "$drv" -o "$SHM/$bn.tape.exe"
    "$CLANG" -no-pie "$SHM/$bn.wf.o" "$drv" -o "$SHM/$bn.wf.exe"
    r_c=$("$SHM/$bn.clang.exe")
    r_t=$("$SHM/$bn.tape.exe")
    r_w=$("$SHM/$bn.wf.exe")
    ok="PASS"
    if [ "$r_c" != "$r_t" ] || [ "$r_c" != "$r_w" ] || [ "$cmt" != "buster tape" ]; then ok="MISMATCH"; fi
    printf "%-24s %s | cmt=%-11s | clang=%-12s tape=%-12s wf=%-12s | .o tape=%7d wf=%7d | .text tape=%7d wf=%7d\n" \
        "$f" "$ok" "$cmt" "$r_c" "$r_t" "$r_w" \
        "$(stat -c%s "$SHM/$bn.tape.o")" "$(stat -c%s "$SHM/$bn.wf.o")" \
        "$(text_size "$SHM/$bn.tape.o")" "$(text_size "$SHM/$bn.wf.o")"
done

echo "=== 3. Verifying syn_empty_500 and syn_headers_200 ==="
mkdir -p "$SHM/e_t" "$SHM/e_w" "$SHM/h_t" "$SHM/h_w"
(cd "$SHM/e_t" && BUSTER_TEST_TAPE_BAILS="$SHM/e_bails.txt" "$TAPE" --lanes 1 -w -c "$SYN"/syn_empty_500/*.c)
(cd "$SHM/e_w" && "$WF" -w -c "$SYN"/syn_empty_500/*.c)
echo "syn_empty_500: tape_objs=$(ls "$SHM/e_t"/*.o | wc -l) tape_bails=$(wc -l < "$SHM/e_bails.txt" 2>/dev/null || echo 0) wf_objs=$(ls "$SHM/e_w"/*.o | wc -l)"

(cd "$SHM/h_t" && BUSTER_TEST_TAPE_BAILS="$SHM/h_bails.txt" "$TAPE" --lanes 1 -w -I"$SYN/syn_headers_200/inc" -c "$SYN"/syn_headers_200/*.c)
(cd "$SHM/h_w" && "$WF" -w -I"$SYN/syn_headers_200/inc" -c "$SYN"/syn_headers_200/*.c)
echo "syn_headers_200: tape_objs=$(ls "$SHM/h_t"/*.o | wc -l) tape_bails=$(wc -l < "$SHM/h_bails.txt" 2>/dev/null || echo 0) wf_objs=$(ls "$SHM/h_w"/*.o | wc -l)"

echo "=== 4. Quick check: buster-wf (GNU ld) vs buster-wf-lld on SQLite ==="
"$WF" -w -c -I"$CORPUS/sqlite" "$CORPUS/sqlite/sqlite3.c" -o "$SHM/wf_gnu.o"
"$WF_LLD" -w -c -I"$CORPUS/sqlite" "$CORPUS/sqlite/sqlite3.c" -o "$SHM/wf_lld.o"
cmp -s "$SHM/wf_gnu.o" "$SHM/wf_lld.o" && echo "wf_gnu vs wf_lld output: BIT-IDENTICAL"
taskset -c 2 "$WF" --bench-warm 5 -I"$CORPUS/sqlite" "$CORPUS/sqlite/sqlite3.c" "$SHM/wf_gnu.o"
taskset -c 2 "$WF_LLD" --bench-warm 5 -I"$CORPUS/sqlite" "$CORPUS/sqlite/sqlite3.c" "$SHM/wf_lld.o"

echo "=== 5. Pre-flight check: SQLite (default, 4-D frozen, 14-D shell, shell.c) ==="
SQL_SYS_FLAGS=(-w -I"$CORPUS/sqlite")
SQL_CI4_FLAGS=(-w -nostdinc -isystem "$CORPUS/headers/usr/lib/clang/23/include" -isystem "$CORPUS/headers/usr/local/include" -isystem "$CORPUS/headers/usr/include" -DSQLITE_OMIT_LOAD_EXTENSION -DSQLITE_THREADSAFE=0 -DSQLITE_ENABLE_MEMSYS5 -DSQLITE_ENABLE_RTREE -I"$CORPUS/sqlite")
SQL_SH14_FLAGS=(-w -DSQLITE_ENABLE_FTS4 -DSQLITE_ENABLE_FTS5 -DSQLITE_ENABLE_GEOPOLY -DSQLITE_ENABLE_MATH_FUNCTIONS -DSQLITE_ENABLE_DBPAGE_VTAB -DSQLITE_ENABLE_DBSTAT_VTAB -DSQLITE_ENABLE_BYTECODE_VTAB -DSQLITE_ENABLE_OFFSET_SQL_FUNC -DSQLITE_ENABLE_STMTVTAB -DSQLITE_ENABLE_EXPLAIN_COMMENTS -DSQLITE_ENABLE_UNKNOWN_SQL_FUNCTION -DSQLITE_ENABLE_RTREE -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION -I"$CORPUS/sqlite")

for mode in sys ci4 sh14; do
    case "$mode" in
        sys) flags=("${SQL_SYS_FLAGS[@]}") ;;
        ci4) flags=("${SQL_CI4_FLAGS[@]}") ;;
        sh14) flags=("${SQL_SH14_FLAGS[@]}") ;;
    esac
    rm -f "$SHM/sql_bails.txt"
    BUSTER_TEST_TAPE_BAILS="$SHM/sql_bails.txt" "$TAPE" -c "${flags[@]}" "$CORPUS/sqlite/sqlite3.c" -o "$SHM/sql_$mode.tape.o"
    "$WF" -c "${flags[@]}" "$CORPUS/sqlite/sqlite3.c" -o "$SHM/sql_$mode.wf.o"
    cmt=$(readelf -p .comment "$SHM/sql_$mode.tape.o" | grep -o 'buster tape' || echo "NOT_TAPE")
    printf "sqlite3.c [%4s]: cmt=%-11s | .o tape=%7d wf=%7d | .text tape=%7d wf=%7d | funcs tape=%4d wf=%4d\n" \
        "$mode" "$cmt" \
        "$(stat -c%s "$SHM/sql_$mode.tape.o")" "$(stat -c%s "$SHM/sql_$mode.wf.o")" \
        "$(text_size "$SHM/sql_$mode.tape.o")" "$(text_size "$SHM/sql_$mode.wf.o")" \
        "$(readelf -sW "$SHM/sql_$mode.tape.o" | awk '$4=="FUNC"{c++}END{print c+0}')" \
        "$(readelf -sW "$SHM/sql_$mode.wf.o" | awk '$4=="FUNC"{c++}END{print c+0}')"
done

rm -f "$SHM/sh_bails.txt"
BUSTER_TEST_TAPE_BAILS="$SHM/sh_bails.txt" "$TAPE" -c "${SQL_SYS_FLAGS[@]}" "$CORPUS/sqlite/shell.c" -o "$SHM/shell.tape.o"
"$WF" -c "${SQL_SYS_FLAGS[@]}" "$CORPUS/sqlite/shell.c" -o "$SHM/shell.wf.o"
cmt=$(readelf -p .comment "$SHM/shell.tape.o" | grep -o 'buster tape' || echo "NOT_TAPE")
printf "shell.c   [ sys]: cmt=%-11s | .o tape=%7d wf=%7d | .text tape=%7d wf=%7d\n" \
    "$cmt" "$(stat -c%s "$SHM/shell.tape.o")" "$(stat -c%s "$SHM/shell.wf.o")" \
    "$(text_size "$SHM/shell.tape.o")" "$(text_size "$SHM/shell.wf.o")"

echo "=== 6. Pre-flight check: RAD Debugger (5 unity builds + assets) ==="
(
    cd "$RAD_ROOT/raddebugger/build"
    RAD_COMMON=(-c -w -O0 -mcx16
        -DBUILD_DEBUG=1 -D_GNU_SOURCE -D_USE_MATH_DEFINES -Dstrdup=_strdup -Dgnu_printf=printf -DLNX_WM_ICON=1
        '-DBUILD_GIT_HASH="5b0d5f6"' -DBUILD_GIT_HASH_FULL=5b0d5f67a46af5fffa52322e95a116dabf393103
        -nostdinc -I../src -I../local
        -I../../headers/gui/freetype2 -I../../headers/gui/libpng16
        -isystem ../../headers/gui -isystem ../../headers/clang -isystem ../../headers/system)
    for u in metagen/metagen_main raddbg_server/raddbg_server_main radbin/radbin_main linker/lnk raddbg/raddbg_main; do
        bn=$(basename "$u")
        rm -f "$SHM/rad_bails.txt"
        BUSTER_TEST_TAPE_BAILS="$SHM/rad_bails.txt" "$TAPE" "${RAD_COMMON[@]}" "../src/${u}.c" -o "$SHM/$bn.tape.o"
        "$WF" "${RAD_COMMON[@]}" "../src/${u}.c" -o "$SHM/$bn.wf.o"
        cmt=$(readelf -p .comment "$SHM/$bn.tape.o" | grep -o 'buster tape' || echo "NOT_TAPE")
        printf "RAD %-18s: cmt=%-11s | .o tape=%8d wf=%8d | .text tape=%7d wf=%7d | funcs tape=%4d wf=%4d\n" \
            "$bn" "$cmt" \
            "$(stat -c%s "$SHM/$bn.tape.o")" "$(stat -c%s "$SHM/$bn.wf.o")" \
            "$(text_size "$SHM/$bn.tape.o")" "$(text_size "$SHM/$bn.wf.o")" \
            "$(readelf -sW "$SHM/$bn.tape.o" | awk '$4=="FUNC"{c++}END{print c+0}')" \
            "$(readelf -sW "$SHM/$bn.wf.o" | awk '$4=="FUNC"{c++}END{print c+0}')"
    done
    # Check what headers each opened on metagen_main (to spot __clang__/__SSE2__ differences!)
    if command -v strace >/dev/null 2>&1; then
        echo "--- RAD metagen_main openat header counts (unique .h files) ---"
        strace -e openat -o "$SHM/t_open.log" "$TAPE" "${RAD_COMMON[@]}" ../src/metagen/metagen_main.c -o "$SHM/m_t.o" >/dev/null 2>&1 || true
        strace -e openat -o "$SHM/w_open.log" "$WF" "${RAD_COMMON[@]}" ../src/metagen/metagen_main.c -o "$SHM/m_w.o" >/dev/null 2>&1 || true
        t_hdrs=$(grep -v ENOENT "$SHM/t_open.log" | grep -oE '"[^"]+\.h"' | sort -u | wc -l)
        w_hdrs=$(grep -v ENOENT "$SHM/w_open.log" | grep -oE '"[^"]+\.h"' | sort -u | wc -l)
        t_imm=$(grep -v ENOENT "$SHM/t_open.log" | grep -c "intrin" || true)
        w_imm=$(grep -v ENOENT "$SHM/w_open.log" | grep -c "intrin" || true)
        echo "metagen_main: tape_unique_h=$t_hdrs (intrin_opens=$t_imm) | wf_unique_h=$w_hdrs (intrin_opens=$w_imm)"
    else
        echo "(strace not installed)"
    fi
)

echo "=== 7. Pre-flight check: Lua 5.4.8 (33 units) ==="
mkdir -p "$SHM/lua_t" "$SHM/lua_w"
LUA_FILES=()
for f in "$LUA_SRC"/*.c; do
    [ "$(basename "$f")" = "luac.c" ] && continue
    LUA_FILES+=("$f")
done
(cd "$SHM/lua_t" && BUSTER_TEST_TAPE_BAILS="$SHM/lua_bails.txt" "$TAPE" --lanes 1 -w -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX -c "${LUA_FILES[@]}")
(cd "$SHM/lua_w" && "$WF" -w -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX -c "${LUA_FILES[@]}")
echo "Lua 5.4.8: units=${#LUA_FILES[@]} tape_bails=$(wc -l < "$SHM/lua_bails.txt" 2>/dev/null || echo 0) wf_objs=$(ls "$SHM/lua_w"/*.o | wc -l)"

echo "=== 8. Pre-flight check: musl 1.2.5 (basename-unique x86-64 C units) ==="
MUSL="$CORPUS/libc/musl"
MUSL_FLAGS=(-w -std=c99 -nostdinc -ffreestanding -D_XOPEN_SOURCE=700 \
    "-I$MUSL/arch/x86_64" "-I$MUSL/arch/generic" \
    "-I$CORPUS/musl-generated/obj/src/internal" \
    "-I$MUSL/src/include" "-I$MUSL/src/internal" \
    "-I$CORPUS/musl-generated/obj/include" "-I$MUSL/include")
mkdir -p "$SHM/musl_t" "$SHM/musl_w"
declare -A SEEN_BASE=()
MUSL_ALL=()
for f in "$MUSL"/src/*/x86_64/*.c "$MUSL"/src/*/*.c; do
    [ -f "$f" ] || continue
    base=$(basename "$f")
    if [ -z "${SEEN_BASE[$base]+x}" ]; then
        SEEN_BASE[$base]=1
        MUSL_ALL+=("$f")
    fi
done
rm -f "$SHM/musl_bails.txt"
(cd "$SHM/musl_t" && BUSTER_TEST_TAPE_BAILS="$SHM/musl_bails.txt" "$TAPE" --lanes 1 "${MUSL_FLAGS[@]}" -c "${MUSL_ALL[@]}" 2>/dev/null)
(cd "$SHM/musl_w" && "$WF" "${MUSL_FLAGS[@]}" -c "${MUSL_ALL[@]}")
echo "musl total basename-unique=${#MUSL_ALL[@]} | tape_bails=$(wc -l < "$SHM/musl_bails.txt" 2>/dev/null || echo 0) | wf_objs=$(ls "$SHM/musl_w"/*.o | wc -l)"
# Save exact file lists (all vs tape-native-only)
printf "%s\n" "${MUSL_ALL[@]}" > "$BASE/results/musl_all.files"
awk '{print $NF}' "$SHM/musl_bails.txt" | sort -u > "$BASE/results/musl_tape_bails.files" || : > "$BASE/results/musl_tape_bails.files"
grep -Fxv -f "$BASE/results/musl_tape_bails.files" "$BASE/results/musl_all.files" > "$BASE/results/musl_tape_native.files"
echo "musl_tape_native count: $(wc -l < "$BASE/results/musl_tape_native.files")"
echo "Top musl tape bail reasons:"
awk '{$NF=""; print}' "$SHM/musl_bails.txt" | sort | uniq -c | sort -nr | head -n 10 || true

echo "=== 9. Pre-flight check: c-testsuite (220 raw single-exec tests) ==="
mkdir -p "$SHM/ct_t" "$SHM/ct_w"
CT_FILES=("$CTEST"/[0-9]*.c)
rm -f "$SHM/ct_bails.txt"
ct_t_ok=0; ct_w_ok=0; ct_t_fail=0; ct_w_fail=0
: > "$BASE/results/ctest_both_native.files"
for f in "${CT_FILES[@]}"; do
    bn=$(basename "$f" .c)
    rm -f "$SHM/one_bail.txt"
    if BUSTER_TEST_TAPE_BAILS="$SHM/one_bail.txt" "$TAPE" -w -c "$f" -o "$SHM/ct_t/$bn.o" 2>/dev/null; then
        ct_t_ok=$((ct_t_ok + 1))
    else
        ct_t_fail=$((ct_t_fail + 1))
    fi
    if "$WF" -w -c "$f" -o "$SHM/ct_w/$bn.o" 2>/dev/null; then
        ct_w_ok=$((ct_w_ok + 1))
    else
        ct_w_fail=$((ct_w_fail + 1))
    fi
    if [ ! -s "$SHM/one_bail.txt" ] && [ -f "$SHM/ct_t/$bn.o" ] && [ -f "$SHM/ct_w/$bn.o" ]; then
        echo "$f" >> "$BASE/results/ctest_both_native.files"
    elif [ -s "$SHM/one_bail.txt" ]; then
        cat "$SHM/one_bail.txt" >> "$SHM/ct_bails.txt"
    fi
done
echo "c-testsuite: total=${#CT_FILES[@]} | tape ok=$ct_t_ok fail=$ct_t_fail bails=$(wc -l < "$SHM/ct_bails.txt" 2>/dev/null || echo 0) | wf ok=$ct_w_ok fail=$ct_w_fail | both_native=$(wc -l < "$BASE/results/ctest_both_native.files")"

echo "=== 10. Pre-flight check: Buster self-host (main.c) ==="
if "$WF" -w -c -I"$BASE/buster-main/src" "$BASE/buster-main/src/buster/compiler/main.c" -o "$SHM/main.wf.o" 2>"$SHM/main_wf.err"; then
    echo "buster main.c on wavefront: PASS"
else
    echo "buster main.c on wavefront: FAIL -> $(head -n 3 "$SHM/main_wf.err")"
fi

echo "PREP_AND_VERIFY_DONE"
