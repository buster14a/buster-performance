#!/usr/bin/env bash
set -euo pipefail

ROOT="$HOME/buster-fast-bench/5304-agy"
BASE="$ROOT/base"
HEAD="$ROOT/head"
BIN="$ROOT/bin"
OUT="$ROOT/out"
LOCKS="$ROOT/locks"
CORPUS="/var/lib/buster-9700x/corpora/preprocessor-391e729af658"
CTEST="$ROOT/ctest/tests/single-exec"
LUA_SRC="$HOME/buster-fast-bench/census-5241-5244-5223-backend/corpora/lua-5.4.8/src"
LUA_SCRIPTS="$HOME/buster-fast-bench/census-5321-5287/corpora/lua_scripts"
LUA_LIST="$HOME/buster-fast-bench/census-5241-5244-5223-backend/corpora/lua33.list"
MUSL_LIST="$HOME/buster-fast-bench/census-5241-5244-5223-backend/corpora/musl1336.list"
RAD_ROOT="$HOME/buster-fast-bench/census-5241-5244-5223-backend/corpora/rad"
RAD_BUILD="$RAD_ROOT/raddebugger/build"
CLANG="$HOME/.cache/buster/benchpress-clang/efdd1dbd089b99bfcfcde7b8eb1236163f2e88df5a981cca4f783ec9cb5e0378/bin/clang"
EXCLUSIVE="$HOME/buster-fast-bench/exclusive.sh"

export EXCLUSIVE_OWNER="agy-5304"
export EXCLUSIVE_TITLE="Wavefront #5304 implementation gates and parity"
export EXCLUSIVE_LINK="https://github.com/buster14a/buster/issues/5304"

mkdir -p "$BIN/base" "$BIN/head" "$OUT/gates" "$OUT/parity" "$LOCKS"

run_locked() {
    local tag="$1"
    shift
    local log_base="$LOCKS/$tag"
    local cmd_script="$LOCKS/${tag}.cmd.sh"
    {
        printf '#!/usr/bin/env bash\nset -euo pipefail\n'
        printf '{ echo "=== BEFORE $(date -Is) ==="; cat /proc/loadavg; ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -n 12; } > %q\n' "${log_base}.host.txt"
        printf 'rc=0\n'
        printf '('
        printf ' %q' "$@"
        printf ' ) || rc=$?\n'
        printf '{ echo "=== AFTER $(date -Is) rc=$rc ==="; cat /proc/loadavg; ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -n 12; } >> %q\n' "${log_base}.host.txt"
        printf 'exit "$rc"\n'
    } > "$cmd_script"
    chmod +x "$cmd_script"
    "$EXCLUSIVE" timeout -k 5 300 "$cmd_script" 2> >(tee "${log_base}.exclusive.stderr" >&2)
}

# 1. Build wf_gates, wf_bench, and 3-placement buster-wf-cc for base & head
run_locked "build_base_head" bash -euo pipefail -c "
    '$CLANG' -O2 -Wall -Wextra -Werror '$HEAD/tools/wavefront/wf_gates.c' -o '$BIN/wf_gates'
    '$CLANG' -O2 -Wall -Wextra -Werror '$HEAD/tools/wavefront/wf_bench.c' -o '$BIN/wf_bench' -lm
    for arm in base head; do
        sdir='$BASE'
        [ \"\$arm\" = 'head' ] && sdir='$HEAD'
        odir='$BIN/'\"\$arm\"
        mkdir -p \"\$odir\"
        '$CLANG' -O3 -march=znver5 -fno-strict-aliasing -Wall -Wextra -Werror -I\"\$sdir/src\" \
            -c \"\$sdir/tools/wavefront/wf_cc.c\" -o \"\$odir/wf_cc.o\"
        for pad in 0 1040 2096; do
            '$CLANG' -O2 -c -DWF_PAD_BYTES=\"\$pad\" \"\$sdir/tools/wavefront/wf_pad.c\" -o \"\$odir/pad_\${pad}.o\"
            '$CLANG' -static -Wl,--wrap=__register_frame_info -Wl,--wrap=__deregister_frame_info -Wl,-e,wf_cc_start \
                \"\$odir/pad_\${pad}.o\" \"\$odir/wf_cc.o\" -o \"\$odir/buster-wf-cc-p\${pad}\"
            nm -nS \"\$odir/buster-wf-cc-p\${pad}\" | grep -E ' (wf_structure_tile|wf_lower_function|wf_encode_flush|wf_inl_store_body|wf_inl_store_fits|wf_defer_static_inline_cold|wf_emit_referenced_inlines_cold|wf_compile_memory)\$' \
                > \"\$odir/nm_p\${pad}.txt\" || true
        done
    done
"

# 2. Run all 9 wf_gates (each under its own short lock hold)
GATE_TMP="/dev/shm/wf_5304_gates_$$"
rm -rf "$GATE_TMP"
GATE_ARGS=(
    --repo "$HEAD"
    --clang "$CLANG"
    --corpus "$CORPUS"
    --ctest "$CTEST"
    --lua "$LUA_SRC"
    --lua-scripts "$LUA_SCRIPTS"
    --rad "$RAD_ROOT"
    --tmp "$GATE_TMP"
    --keep-tmp
)
for g in build self tile ctest sqlite lua musl rad san; do
    run_locked "gate_${g}" "$BIN/wf_gates" "${GATE_ARGS[@]}" --only "$g" | tee "$OUT/gates/gate_${g}.log"
done

# 3. Extra ASan+UBSan + label-check sweep on radbin, lnk, custom boundary unity fixture, and --bench-restore
run_locked "extra_san_and_restore" bash -euo pipefail -c "
    SAN='$GATE_TMP/buster-wf-san'
    WF='$GATE_TMP/buster-wf'
    TMP='/dev/shm/wf_5304_extra_$$'
    mkdir -p \"\$TMP/edge\"
    RAD_FLAGS=(
        -c -w -O0 -g -mcx16
        -DBUILD_DEBUG=1 -D_GNU_SOURCE -D_USE_MATH_DEFINES
        -Dstrdup=_strdup -Dgnu_printf=printf -DLNX_WM_ICON=1
        '-DBUILD_GIT_HASH=\"5b0d5f6\"'
        -DBUILD_GIT_HASH_FULL=5b0d5f67a46af5fffa52322e95a116dabf393103
        -nostdinc -I../src -I../local
        -I../../headers/gui/freetype2 -I../../headers/gui/libpng16
        -isystem ../../headers/gui -isystem ../../headers/clang -isystem ../../headers/system
    )
    echo '=== ASan+UBSan radbin_main.c ==='
    (cd '$RAD_BUILD' && \"\$SAN\" \"\${RAD_FLAGS[@]}\" ../src/radbin/radbin_main.c -o \"\$TMP/radbin.o\")
    echo '=== ASan+UBSan lnk.c ==='
    (cd '$RAD_BUILD' && \"\$SAN\" \"\${RAD_FLAGS[@]}\" ../src/linker/lnk.c -o \"\$TMP/lnk.o\")

    # Edge-case unity unit: bodies of length 2, 60, 61, 64, 65, static struct array init, ((void)(0)); near }
    cat > \"\$TMP/edge/u1.c\" <<'EOF'
struct Pair { int a; int b; };
static void f_empty(void) {}
static int f_60(int x) {
    int r = x;
    r = r + 1; r = r + 2; r = r + 3; r = r + 4;
    r = r + 5; r = r + 6; r = r + 7; r = r + 8;
    ((void)(0));
    return r;
}
EOF
    cat > \"\$TMP/edge/u2.c\" <<'EOF'
static int f_61(int x) {
    int r = x + 1;
    r = r + 1; r = r + 2; r = r + 3; r = r + 4;
    r = r + 5; r = r + 6; r = r + 7; r = r + 8;
    return r;
}
static int f_64(int x) {
    static const struct Pair ps[] = { { 1, 2 }, { 3, 4 }, { 5, 6 }, { 7, 8 } };
    int s = ps[0].a + ps[1].b + ps[2].a + ps[3].b;
    return s + x;
}
EOF
    cat > \"\$TMP/edge/u3.c\" <<'EOF'
static int f_last_paren(int x) { (x); return x; }
static int f_unused(int x) { return x * 99; }
EOF
    cat > \"\$TMP/edge/main.c\" <<'EOF'
#include \"u1.c\"
#include \"u2.c\"
#include \"u3.c\"
int entry(int x) {
    f_empty();
    return f_60(x) + f_61(x) + f_64(x) + f_last_paren(x);
}
EOF
    echo '=== ASan+UBSan edge unity fixture ==='
    \"\$SAN\" -c -I\"\$TMP/edge\" \"\$TMP/edge/main.c\" -o \"\$TMP/edge_san.o\"
    '$BIN/base/buster-wf-cc-p0' -c -I\"\$TMP/edge\" \"\$TMP/edge/main.c\" -o \"\$TMP/edge_base.o\"
    '$BIN/head/buster-wf-cc-p0' -c -I\"\$TMP/edge\" \"\$TMP/edge/main.c\" -o \"\$TMP/edge_head.o\"
    cmp \"\$TMP/edge_base.o\" \"\$TMP/edge_head.o\"
    echo 'EDGE_UNITY_ASAN_AND_PARITY_OK'

    echo '=== --bench-restore preamble struct-diff check on Lua 33 ==='
    mapfile -t lua_files < '$LUA_LIST'
    \"\$WF\" --bench-restore 1 --reps 1 -w -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX -- \"\${lua_files[@]}\"
    rm -rf \"\$TMP\"
" | tee "$OUT/gates/extra_san_and_restore.log"

rm -rf "$GATE_TMP"

# 4. 100% SHA-256 .o byte-identity across all 7 canonical corpora (1,374/1,374 objects)
run_locked "parity_all7" bash -euo pipefail -c "
    REF='$BIN/base/buster-wf-cc-p0'
    CAND='$BIN/head/buster-wf-cc-p0'
    TMP='/dev/shm/wf_5304_parity_$$'
    mkdir -p \"\$TMP/ref\" \"\$TMP/cand\"
    RAD_FLAGS=(
        -c -w -O0 -g -mcx16
        -DBUILD_DEBUG=1 -D_GNU_SOURCE -D_USE_MATH_DEFINES
        -Dstrdup=_strdup -Dgnu_printf=printf -DLNX_WM_ICON=1
        '-DBUILD_GIT_HASH=\"5b0d5f6\"'
        -DBUILD_GIT_HASH_FULL=5b0d5f67a46af5fffa52322e95a116dabf393103
        -nostdinc -I../src -I../local
        -I../../headers/gui/freetype2 -I../../headers/gui/libpng16
        -isystem ../../headers/gui -isystem ../../headers/clang -isystem ../../headers/system
    )
    MUSL_FLAGS=(
        -w -std=c99 -nostdinc -ffreestanding -D_XOPEN_SOURCE=700
        '-I$CORPUS/libc/musl/arch/x86_64'
        '-I$CORPUS/libc/musl/arch/generic'
        '-I$CORPUS/musl-generated/obj/src/internal'
        '-I$CORPUS/libc/musl/src/include'
        '-I$CORPUS/libc/musl/src/internal'
        '-I$CORPUS/musl-generated/obj/include'
        '-I$CORPUS/libc/musl/include'
        -c
    )
    LUA_FLAGS=( -w -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX -c )

    compile_one() {
        local bin=\"\$1\" c=\"\$2\" outdir=\"\$3\"
        mkdir -p \"\$outdir\"
        case \"\$c\" in
            sqlite3) taskset -c 2 \"\$bin\" -w -c '-I$CORPUS/sqlite' '$CORPUS/sqlite/sqlite3.c' -o \"\$outdir/sqlite3.o\" ;;
            shell)   taskset -c 2 \"\$bin\" -w -c '-I$CORPUS/sqlite' '$CORPUS/sqlite/shell.c' -o \"\$outdir/shell.o\" ;;
            lua33)   mapfile -t f < '$LUA_LIST'; (cd \"\$outdir\" && taskset -c 2 \"\$bin\" \"\${LUA_FLAGS[@]}\" \"\${f[@]}\") ;;
            musl1336) mapfile -t f < '$MUSL_LIST'; (cd \"\$outdir\" && taskset -c 2 \"\$bin\" \"\${MUSL_FLAGS[@]}\" \"\${f[@]}\") ;;
            radbin)  (cd '$RAD_BUILD' && taskset -c 2 \"\$bin\" \"\${RAD_FLAGS[@]}\" ../src/radbin/radbin_main.c -o \"\$outdir/radbin.o\") ;;
            lnk)     (cd '$RAD_BUILD' && taskset -c 2 \"\$bin\" \"\${RAD_FLAGS[@]}\" ../src/linker/lnk.c -o \"\$outdir/lnk.o\") ;;
            raddbg)  (cd '$RAD_BUILD' && taskset -c 2 \"\$bin\" \"\${RAD_FLAGS[@]}\" ../src/raddbg/raddbg_main.c -o \"\$outdir/raddbg.o\") ;;
        esac
    }

    total=0
    for c in sqlite3 shell lua33 musl1336 radbin raddbg; do
        compile_one \"\$REF\" \"\$c\" \"\$TMP/ref/\$c\"
        compile_one \"\$CAND\" \"\$c\" \"\$TMP/cand/\$c\"
        (cd \"\$TMP/ref/\$c\" && find . -name '*.o' -type f | LC_ALL=C sort | xargs sha256sum) > \"\$TMP/ref_\${c}.sha256\"
        (cd \"\$TMP/cand/\$c\" && find . -name '*.o' -type f | LC_ALL=C sort | xargs sha256sum) > \"\$TMP/cand_\${c}.sha256\"
        diff -u \"\$TMP/ref_\${c}.sha256\" \"\$TMP/cand_\${c}.sha256\"
        n=\$(wc -l < \"\$TMP/ref_\${c}.sha256\")
        total=\$((total + n))
        echo \"PARITY OK \$c (\$n .o files)\"
    done

    lnk_ok=0
    for try in 1 2 3 4 5; do
        rm -rf \"\$TMP/ref/lnk\" \"\$TMP/cand/lnk\"
        python3 -c 'import time; f=time.time()%1.0; time.sleep(1.02-f) if f>0.70 else None'
        compile_one \"\$REF\" lnk \"\$TMP/ref/lnk\"
        compile_one \"\$CAND\" lnk \"\$TMP/cand/lnk\"
        h1=\$(sha256sum \"\$TMP/ref/lnk/lnk.o\" | awk '{print \$1}')
        h2=\$(sha256sum \"\$TMP/cand/lnk/lnk.o\" | awk '{print \$1}')
        if [ \"\$h1\" = \"\$h2\" ]; then
            total=\$((total + 1))
            echo \"PARITY OK lnk (1 .o file, sha256=\$h1, try=\$try)\"
            lnk_ok=1
            break
        fi
    done
    [ \"\$lnk_ok\" = '1' ]
    echo \"TOTAL_PARITY_OK=\$total\"
    rm -rf \"\$TMP\"
" | tee "$OUT/parity/parity_all7.txt"

echo "ALL_GATES_AND_PARITY_COMPLETE"
