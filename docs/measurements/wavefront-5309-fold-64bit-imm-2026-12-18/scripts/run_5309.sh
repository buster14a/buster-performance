#!/usr/bin/env bash
# 9700X verification suite for buster#5309 (Part of #4961):
#   Phase 0: Build base+head 3-placement buster-wf-cc-p{0,1040,2096}, buster-wf, tools; verify .text.wf_hot_be byte-identity
#   Phase 1: Full wf_gates (9/9 gates, 1 short lock per gate)
#   Phase 2: Corpus compile, .text/size & --census-json comparison, link & runtime parity (buster-ld, ld.bfd, lld)
#   Phase 3: --perf-stages 5 (sqlite3, shell, radbin, lnk, raddbg)
#   Phase 4: 3-placement paired cold compile-only A/B across all 7 corpora
#   Phase 5: Runtime speed A/B (SQLite speedtest1 + Lua 5-script suite)
set -euo pipefail
export LC_ALL=C
PHASE="${1:-all}"

ROOT="$HOME/buster-fast-bench/5309-agy"
BASE="$ROOT/base"
HEAD="$ROOT/head"
BIN="$ROOT/bin"
OUT="$ROOT/res"
LOCKS="$ROOT/locks"
WORK="$ROOT/work"

CL="$HOME/.cache/buster/benchpress-clang/efdd1dbd089b99bfcfcde7b8eb1236163f2e88df5a981cca4f783ec9cb5e0378/bin/clang"
LOCK="$HOME/buster-fast-bench/exclusive.sh"
CORPUS="/var/lib/buster-9700x/corpora/preprocessor-391e729af658"
SQL_DIR="$CORPUS/sqlite"
SPEEDTEST_C="$HOME/buster-fast-bench/census-5321-5287/corpora/speedtest1.c"
LUA_SRC="$HOME/buster-fast-bench/census-5321-5287/corpora/lua-5.4.8/src"
LUA_SCRIPTS="$HOME/buster-fast-bench/census-5321-5287/corpora/lua_scripts"
LUA_LIST="$HOME/buster-fast-bench/census-5321-5287/corpora/lua33.list"
MUSL_LIST="$HOME/buster-fast-bench/census-5321-5287/corpora/musl1336.list"
CTEST_DIR="$HOME/buster-fast-bench/4332-claude/build/c-testsuite/tests/single-exec"
RAD_ROOT="$HOME/buster-fast-bench/census-5254-5282-5289/corpora/rad"
RAD_BUILD="$RAD_ROOT/raddebugger/build"
CENSUS_REF="$HOME/buster-fast-bench/census-5253-5255-5292"
FIX="$CENSUS_REF/work/fixtures"
GATE_TMP="/dev/shm/wf_5309_gates"

export EXCLUSIVE_OWNER="agy-5309"
export EXCLUSIVE_LINK="https://github.com/buster14a/buster/issues/5309"

mkdir -p "$BIN/base" "$BIN/head" "$LOCKS" \
         "$WORK"/{obj_base,obj_head,rsp,exe_base,exe_head,rt,st} \
         "$OUT"/{gates,parity,census,nm,ab/{pair_compile,stages,pair_runtime}}

run_locked() {
    local tag="$1"
    local tsec="$2"
    shift 2
    local log_base="$LOCKS/$tag"
    local cmd_script="$LOCKS/${tag}.cmd.sh"
    {
        printf '#!/usr/bin/env bash\nset -euo pipefail\n'
        printf '{ echo "=== BEFORE $(date -u +%%FT%%TZ) cpu10=$(cat /sys/devices/system/cpu/cpu10/online 2>/dev/null || echo ?) gov=$(cat /sys/devices/system/cpu/cpu2/cpufreq/scaling_governor 2>/dev/null || echo ?) ==="; cat /proc/loadavg; ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -n 10; } > %q\n' "${log_base}.host.txt"
        printf 'rc=0\n'
        printf '('
        printf ' %q' "$@"
        printf ' ) || rc=$?\n'
        printf '{ echo "=== AFTER $(date -u +%%FT%%TZ) rc=$rc ==="; cat /proc/loadavg; ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -n 10; } >> %q\n' "${log_base}.host.txt"
        printf 'exit "$rc"\n'
    } > "$cmd_script"
    chmod +x "$cmd_script"
    EXCLUSIVE_TITLE="Wavefront #5309: $tag" "$LOCK" timeout -k 5 "$tsec" "$cmd_script" \
        2> >(tee "${log_base}.exclusive.stderr" >&2)
    echo "[$(date -u +%H:%M:%S)] DONE: $tag"
}

SQL_FLAGS=(-I"$SQL_DIR" -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION)
LUA_FLAGS=(-std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX -I"$LUA_SRC")
MUSL_FLAGS=(
    -w -std=c99 -nostdinc -ffreestanding -D_XOPEN_SOURCE=700
    "-I$CORPUS/libc/musl/arch/x86_64"
    "-I$CORPUS/libc/musl/arch/generic"
    "-I$CORPUS/musl-generated/obj/src/internal"
    "-I$CORPUS/libc/musl/src/include"
    "-I$CORPUS/libc/musl/src/internal"
    "-I$CORPUS/musl-generated/obj/include"
    "-I$CORPUS/libc/musl/include"
    -c
)
RAD_FLAGS=(
    -DBUILD_DEBUG=1 -D_GNU_SOURCE -D_USE_MATH_DEFINES
    -Dstrdup=_strdup -Dgnu_printf=printf -DLNX_WM_ICON=1
    '-DBUILD_GIT_HASH="5b0d5f6"'
    -DBUILD_GIT_HASH_FULL=5b0d5f67a46af5fffa52322e95a116dabf393103
    -nostdinc -I../src -I../local
    -I../../headers/gui/freetype2 -I../../headers/gui/libpng16
    -isystem ../../headers/gui -isystem ../../headers/clang -isystem ../../headers/system
)
B3_OBJS=("$FIX/b3_sse2.o" "$FIX/b3_sse41.o" "$FIX/b3_avx2.o" "$FIX/b3_avx512.o")
RADDBG_LIBS=(-latomic -Wl,--end-group -lpthread -lm -lrt -ldl -lX11 -lXext -lXfixes -lXrandr -lGL -lEGL -lfreetype)
RADBIN_LIBS=(-latomic -Wl,--end-group -lpthread -lm -lrt -ldl)

# ============================================================================
# PHASE 0: Build binaries & verify .text.wf_hot_be byte-identity
# ============================================================================
if [ "$PHASE" = "0" ] || [ "$PHASE" = "all" ]; then
{
    echo "date_utc=$(date -u +%FT%TZ)"
    echo "hostname=$(hostname)"
    echo "uname=$(uname -a)"
    echo "clang=$("$CL" --version | head -n 1)"
    echo "cpu10_online=$(cat /sys/devices/system/cpu/cpu10/online 2>/dev/null || echo ?)"
    echo "cpu2_governor=$(cat /sys/devices/system/cpu/cpu2/cpufreq/scaling_governor 2>/dev/null || echo ?)"
    lscpu | grep -E "Model name|CPU\(s\):|Thread|Core|MHz" || true
    echo "thp_enabled=$(cat /sys/kernel/mm/transparent_hugepage/enabled)"
    echo "thp_defrag=$(cat /sys/kernel/mm/transparent_hugepage/defrag)"
} > "$OUT/host_env.txt"

run_locked "build_binaries" 240 bash -euo pipefail -c '
    CL="$1"; BASE="$2"; HEAD="$3"; BIN="$4"; OUT="$5"
    "$CL" -O2 -Wall -Wextra -Werror "$HEAD/tools/wavefront/wf_gates.c" -o "$BIN/wf_gates"
    "$CL" -O2 -Wall -Wextra -Werror "$HEAD/tools/wavefront/wf_bench.c" -o "$BIN/wf_bench" -lm
    "$BIN/wf_bench" --self-test > "$OUT/wf_bench_selftest.txt"
    for arm in base head; do
        sdir="$BASE"
        [ "$arm" = "head" ] && sdir="$HEAD"
        odir="$BIN/$arm"
        "$CL" -O3 -march=znver5 -fno-strict-aliasing -Wall -Wextra -Werror -I"$sdir/src" \
            -c "$sdir/tools/wavefront/wf_cc.c" -o "$odir/wf_cc.o"
        objcopy -O binary --only-section=.text.wf_hot_be "$odir/wf_cc.o" "$odir/wf_hot_be.bin"
        for pad in 0 1040 2096; do
            "$CL" -O2 -c -DWF_PAD_BYTES="$pad" "$sdir/tools/wavefront/wf_pad.c" -o "$odir/pad_${pad}.o"
            "$CL" -static -Wl,--wrap=__register_frame_info -Wl,--wrap=__deregister_frame_info -Wl,-e,wf_cc_start \
                "$odir/pad_${pad}.o" "$odir/wf_cc.o" -o "$odir/buster-wf-cc-p${pad}"
            nm -nS "$odir/buster-wf-cc-p${pad}" \
                | grep -E " (wf_text_pad|wf_eval_expr|wf_eval_direct_call_hot|wf_lower_function_body_fast|wf_lower_function|wf_expr_binop_io_cold|wf_fold_const_binop_cold|wf_expr_rare_atom_warm|wf_expr_postfix_slow_io_cold|wf_emit_bitfield_store_imm_cold|wf_encode_flush)\$" \
                > "$OUT/nm/${arm}_p${pad}.txt" || true
        done
        "$CL" -O3 -g -march=znver5 -fno-strict-aliasing -Wall -Wextra -Werror -I"$sdir/src" \
            "$sdir/tools/wavefront/wf_driver.c" -o "$odir/buster-wf" -lm
    done
    {
        echo "base_wf_hot_be_bytes=$(stat -c%s "$BIN/base/wf_hot_be.bin")"
        echo "head_wf_hot_be_bytes=$(stat -c%s "$BIN/head/wf_hot_be.bin")"
        sha256sum "$BIN/base/wf_hot_be.bin" "$BIN/head/wf_hot_be.bin"
        if cmp -s "$BIN/base/wf_hot_be.bin" "$BIN/head/wf_hot_be.bin"; then
            echo "wf_hot_be_byte_identical=YES"
        else
            echo "wf_hot_be_byte_identical=NO"
            exit 1
        fi
        echo "=== nm -u head/wf_cc.o ==="
        nm -u "$BIN/head/wf_cc.o"
    } > "$OUT/wf_hot_be_check.txt"
    cat "$OUT/wf_hot_be_check.txt"
    sha256sum "$BIN"/base/buster-wf-cc-p* "$BIN"/head/buster-wf-cc-p* \
              "$BIN/base/buster-wf" "$BIN/head/buster-wf" > "$OUT/bin_sha256.txt"
' _ "$CL" "$BASE" "$HEAD" "$BIN" "$OUT"
echo "PHASE0_BUILD_COMPLETE"
fi

# ============================================================================
# PHASE 1: Full wf_gates (9/9 gates, 1 short lock per gate)
# ============================================================================
if [ "$PHASE" = "1" ] || [ "$PHASE" = "all" ]; then
rm -rf "$GATE_TMP"
GATE_ARGS=(
    --repo "$HEAD"
    --clang "$CL"
    --corpus "$CORPUS"
    --lua "$LUA_SRC"
    --lua-scripts "$LUA_SCRIPTS"
    --ctest "$CTEST_DIR"
    --rad "$RAD_ROOT"
    --tmp "$GATE_TMP"
    --keep-tmp
)
for g in build self tile ctest sqlite lua musl rad san; do
    run_locked "gate_${g}" 180 bash -euo pipefail -c '
        "$1" "${@:4}" --only "$2" > "$3" 2>&1
    ' _ "$BIN/wf_gates" "$g" "$OUT/gates/${g}.txt" "${GATE_ARGS[@]}" \
        || { echo "GATE FAILED: $g"; cat "$OUT/gates/${g}.txt" 2>/dev/null || true; exit 1; }
    tail -n 3 "$OUT/gates/${g}.txt"
done
echo "PHASE1_GATES_COMPLETE"
fi

# ============================================================================
# PHASE 2: Corpus compile, .text/size + --census-json, link & runtime parity
# ============================================================================
if [ "$PHASE" = "2" ] || [ "$PHASE" = "all" ]; then
run_locked "compile_and_census" 240 bash -euo pipefail -c '
    BIN="$1"; WORK="$2"; OUT="$3"; SQL_DIR="$4"; LUA_SRC="$5"; LUA_LIST="$6"; MUSL_LIST="$7"; CTEST_DIR="$8"; RAD_BUILD="$9"; HEAD="${10}"; CORPUS="${11}"
    CC_B="$BIN/base/buster-wf-cc-p0"
    CC_H="$BIN/head/buster-wf-cc-p0"
    WF_B="$BIN/base/buster-wf"
    WF_H="$BIN/head/buster-wf"
    SQL_FLAGS=(-I"$SQL_DIR" -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION)
    LUA_FLAGS=(-std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX -I"$LUA_SRC")
    MUSL_FLAGS=(-w -std=c99 -nostdinc -ffreestanding -D_XOPEN_SOURCE=700
        -I"$CORPUS/libc/musl/arch/x86_64"
        -I"$CORPUS/libc/musl/arch/generic"
        -I"$CORPUS/musl-generated/obj/src/internal"
        -I"$CORPUS/libc/musl/src/include"
        -I"$CORPUS/libc/musl/src/internal"
        -I"$CORPUS/musl-generated/obj/include"
        -I"$CORPUS/libc/musl/include" -c)
    RAD_FLAGS=(-DBUILD_DEBUG=1 -D_GNU_SOURCE -D_USE_MATH_DEFINES
        -Dstrdup=_strdup -Dgnu_printf=printf -DLNX_WM_ICON=1
        "-DBUILD_GIT_HASH=\"5b0d5f6\""
        -DBUILD_GIT_HASH_FULL=5b0d5f67a46af5fffa52322e95a116dabf393103
        -nostdinc -I../src -I../local
        -I../../headers/gui/freetype2 -I../../headers/gui/libpng16
        -isystem ../../headers/gui -isystem ../../headers/clang -isystem ../../headers/system)

    for arm in base head; do
        rm -rf "$WORK/obj_${arm}"
        mkdir -p "$WORK/obj_${arm}"/{lua,musl,ctest}
    done

    # Compile all 8 corpora (base & head)
    "$CC_B" -c -w "${SQL_FLAGS[@]}" "$SQL_DIR/sqlite3.c" -o "$WORK/obj_base/sqlite3.o"
    "$CC_H" -c -w "${SQL_FLAGS[@]}" "$SQL_DIR/sqlite3.c" -o "$WORK/obj_head/sqlite3.o"
    "$CC_B" -c -w "${SQL_FLAGS[@]}" "$SQL_DIR/shell.c" -o "$WORK/obj_base/shell.o"
    "$CC_H" -c -w "${SQL_FLAGS[@]}" "$SQL_DIR/shell.c" -o "$WORK/obj_head/shell.o"

    mapfile -t LF < "$LUA_LIST"
    (cd "$WORK/obj_base/lua" && "$CC_B" -c -w "${LUA_FLAGS[@]}" "${LF[@]}")
    (cd "$WORK/obj_head/lua" && "$CC_H" -c -w "${LUA_FLAGS[@]}" "${LF[@]}")

    for spec in "radbin:../src/radbin/radbin_main.c" "lnk:../src/linker/lnk.c" "raddbg:../src/raddbg/raddbg_main.c"; do
        IFS=: read -r name src <<< "$spec"
        (cd "$RAD_BUILD" && "$CC_B" -c -w "${RAD_FLAGS[@]}" "$src" -o "$WORK/obj_base/${name}.o")
        (cd "$RAD_BUILD" && "$CC_H" -c -w "${RAD_FLAGS[@]}" "$src" -o "$WORK/obj_head/${name}.o")
    done

    mapfile -t MF < "$MUSL_LIST"
    (cd "$WORK/obj_base/musl" && "$CC_B" "${MUSL_FLAGS[@]}" "${MF[@]}")
    (cd "$WORK/obj_head/musl" && "$CC_H" "${MUSL_FLAGS[@]}" "${MF[@]}")

    mapfile -t CF < <(ls "$CTEST_DIR"/*.c | sort)
    (cd "$WORK/obj_base/ctest" && "$CC_B" -c -w -I"$CTEST_DIR" "${CF[@]}")
    (cd "$WORK/obj_head/ctest" && "$CC_H" -c -w -I"$CTEST_DIR" "${CF[@]}")

    # fold64.o disassembly receipt
    "$CC_B" -c -w "$HEAD/tests/wavefront/values/fold64.c" -o "$WORK/obj_base/fold64.o"
    "$CC_H" -c -w "$HEAD/tests/wavefront/values/fold64.c" -o "$WORK/obj_head/fold64.o"
    {
        echo "=== BASE fold64.o size ==="
        size "$WORK/obj_base/fold64.o"
        echo "=== HEAD fold64.o size ==="
        size "$WORK/obj_head/fold64.o"
        echo "=== HEAD fold64.o objdump -d ==="
        objdump -d --no-show-raw-insn "$WORK/obj_head/fold64.o"
    } > "$OUT/parity/fold64_disasm.txt"

    # Measure .text bytes & .o file bytes across all 8 corpora
    python3 - "$WORK" "$OUT/census/text_sizes.tsv" << "PYEOF"
import os, subprocess, sys
work, out_tsv = sys.argv[1], sys.argv[2]
def measure_objs(paths):
    tot_o = sum(os.path.getsize(p) for p in paths)
    tot_text = 0
    # Use GNU size -B in chunks
    for i in range(0, len(paths), 200):
        out = subprocess.check_output(["size", "-B"] + paths[i:i+200], text=True)
        for line in out.splitlines()[1:]:
            parts = line.split()
            if parts:
                tot_text += int(parts[0])
    return tot_text, tot_o

def get_paths(arm, corpus):
    d = f"{work}/obj_{arm}"
    if corpus in ("raddbg", "radbin", "lnk", "sqlite3", "shell", "fold64"):
        return [f"{d}/{corpus}.o"]
    sub = f"{d}/{corpus}"
    return sorted(os.path.join(sub, f) for f in os.listdir(sub) if f.endswith(".o"))

rows = ["raddbg", "radbin", "lnk", "sqlite3", "shell", "lua", "musl", "ctest", "fold64"]
with open(out_tsv, "w") as f:
    f.write("corpus\tobjs\tbase_text_B\thead_text_B\tdelta_text_B\tdelta_text_pct\tbase_obj_B\thead_obj_B\tdelta_obj_B\n")
    for c in rows:
        pb = get_paths("base", c)
        ph = get_paths("head", c)
        tb, ob = measure_objs(pb)
        th, oh = measure_objs(ph)
        dt = th - tb
        pct = (dt / tb * 100.0) if tb else 0.0
        do = oh - ob
        f.write(f"{c}\t{len(pb)}\t{tb}\t{th}\t{dt:+d}\t{pct:+.3f}%\t{ob}\t{oh}\t{do:+d}\n")
PYEOF
    cat "$OUT/census/text_sizes.tsv"

    # --census-json for base vs head across all 7 corpora
    for arm in base head; do
        WF="$WF_B"; [ "$arm" = "head" ] && WF="$WF_H"
        "$WF" --census-json "$OUT/census/sqlite3_${arm}.json" --no-write "${SQL_FLAGS[@]}" -c "$SQL_DIR/sqlite3.c" > "$OUT/census/sqlite3_${arm}.txt"
        "$WF" --census-json "$OUT/census/shell_${arm}.json" --no-write "${SQL_FLAGS[@]}" -c "$SQL_DIR/shell.c" > "$OUT/census/shell_${arm}.txt"
        (cd "$RAD_BUILD" && "$WF" --census-json "$OUT/census/radbin_${arm}.json" --no-write "${RAD_FLAGS[@]}" -c ../src/radbin/radbin_main.c) > "$OUT/census/radbin_${arm}.txt"
        (cd "$RAD_BUILD" && "$WF" --census-json "$OUT/census/lnk_${arm}.json" --no-write "${RAD_FLAGS[@]}" -c ../src/linker/lnk.c) > "$OUT/census/lnk_${arm}.txt"
        (cd "$RAD_BUILD" && "$WF" --census-json "$OUT/census/raddbg_${arm}.json" --no-write "${RAD_FLAGS[@]}" -c ../src/raddbg/raddbg_main.c) > "$OUT/census/raddbg_${arm}.txt"
        "$WF" --census-json "$OUT/census/lua33_${arm}.json" --no-write "${LUA_FLAGS[@]}" -c "${LF[@]}" > "$OUT/census/lua33_${arm}.txt"
        "$WF" --census-json "$OUT/census/musl1336_${arm}.json" --no-write "${MUSL_FLAGS[@]}" "${MF[@]}" > "$OUT/census/musl1336_${arm}.txt"
    done
' _ "$BIN" "$WORK" "$OUT" "$SQL_DIR" "$LUA_SRC" "$LUA_LIST" "$MUSL_LIST" "$CTEST_DIR" "$RAD_BUILD" "$HEAD" "$CORPUS"

# Generate buster-ld response files
for w in sqlite3_shell lua33 radbin lnk raddbg musl_run; do
    for arm in base head; do
        sed -e "s|/home/david/buster-fast-bench/census-5253-5255-5292/work/obj_stock|$WORK/obj_${arm}|g" \
            -e "s|/home/david/buster-fast-bench/census-5253-5255-5292/work/exe/bld_stock|$WORK/exe_${arm}/bld|g" \
            "$CENSUS_REF/work/rsp/${w}_stock.rsp" > "$WORK/rsp/${w}_${arm}.rsp"
    done
done

run_locked "link_and_runtime_parity" 240 bash -euo pipefail -c '
    WORK="$1"; OUT="$2"; CL="$3"; FIX="$4"; LUA_SCRIPTS="$5"; CTEST_DIR="$6"; GATE_TMP="$7"
    BLD="$GATE_TMP/buster-ld"
    B3=("$FIX/b3_sse2.o" "$FIX/b3_sse41.o" "$FIX/b3_avx2.o" "$FIX/b3_avx512.o")
    RLIBS=(-latomic -Wl,--end-group -lpthread -lm -lrt -ldl -lX11 -lXext -lXfixes -lXrandr -lGL -lEGL -lfreetype)
    BLIBS=(-latomic -Wl,--end-group -lpthread -lm -lrt -ldl)

    for arm in base head; do
        rm -rf "$WORK/exe_${arm}"
        mkdir -p "$WORK/exe_${arm}"/{bld,bfd,lld,ctest}
        # Link with buster-ld
        for w in sqlite3_shell lua33 radbin lnk raddbg musl_run; do
            "$BLD" @"$WORK/rsp/${w}_${arm}.rsp"
        done
        # Link with clang (ld.bfd) and clang -fuse-ld=lld
        for ld in bfd lld; do
            ldf=()
            [ "$ld" = "lld" ] && ldf=(-fuse-ld=lld)
            ED="$WORK/exe_${arm}/${ld}"
            OD="$WORK/obj_${arm}"
            "$CL" -no-pie "${ldf[@]}" "$OD/sqlite3.o" "$OD/shell.o" -lm -ldl -lpthread -o "$ED/sqlite3_shell"
            "$CL" -no-pie "${ldf[@]}" "$OD"/lua/*.o -lm -ldl -o "$ED/lua33"
            "$CL" -no-pie "${ldf[@]}" -Wl,--start-group "$OD/radbin.o" "${B3[@]}" "${BLIBS[@]}" -o "$ED/radbin"
            "$CL" -no-pie "${ldf[@]}" -Wl,--start-group "$OD/lnk.o" "${B3[@]}" "${BLIBS[@]}" -o "$ED/lnk"
            "$CL" -no-pie "${ldf[@]}" -Wl,--start-group "$OD/raddbg.o" "${B3[@]}" "${RLIBS[@]}" -o "$ED/raddbg"
            "$CL" -no-pie "${ldf[@]}" "$FIX/musl_run.o" "$OD/musl/strverscmp.o" "$OD/musl/crypt_sha256.o" "$OD/musl/bsearch.o" -o "$ED/musl_run"
        done
    done

    # c-testsuite 220 with buster-ld
    CT_PRE=$(sed -n "1,20p" "$WORK/rsp/musl_run_base.rsp")
    CT_POST=$(sed -n "25,\$p" "$WORK/rsp/musl_run_base.rsp")
    for obj in "$WORK/obj_base/ctest"/*.o; do
        bn=$(basename "$obj" .o)
        for arm in base head; do
            rsp="$WORK/rsp/ct_${bn}_${arm}.rsp"
            {
                echo "$CT_PRE" | sed "s|$WORK/exe_base/bld/musl_run|$WORK/exe_${arm}/ctest/${bn}|"
                echo "$WORK/obj_${arm}/ctest/${bn}.o"
                echo "-lm"
                echo "$CT_POST"
            } > "$rsp"
            "$BLD" @"$rsp"
        done
    done

    # Runtime parity across all 6 link/arm combos (bfd/lld/bld x base/head)
    RT="$WORK/rt"
    rm -rf "$RT"
    mkdir -p "$RT/win_run"
    cp "$FIX"/win/u*.obj "$RT/win_run/"
    for spec in \
        "bfd_base:$WORK/exe_base/bfd" "lld_base:$WORK/exe_base/lld" "bld_base:$WORK/exe_base/bld" \
        "bfd_head:$WORK/exe_head/bfd" "lld_head:$WORK/exe_head/lld" "bld_head:$WORK/exe_head/bld"; do
        IFS=: read -r arm ED <<< "$spec"
        OD="$RT/$arm"
        mkdir -p "$OD/win"
        "$ED/sqlite3_shell" :memory: < "$FIX/smoke_min.sql" > "$OD/sql_smoke_min.out"
        "$ED/sqlite3_shell" :memory: < "$FIX/smoke_claude.sql" > "$OD/sql_smoke_claude.out"
        "$ED/sqlite3_shell" :memory: < "$FIX/bench.sql" > "$OD/sql_bench.out"
        "$ED/lua33" "$FIX/unit_min.lua" > "$OD/lua_unit_min.out"
        for sc in arithmetic calls closures strings tables; do
            "$ED/lua33" "$LUA_SCRIPTS/${sc}.lua" > "$OD/lua_${sc}.out"
        done
        "$ED/musl_run" > "$OD/musl_run.out"
        HOME="$OD" "$ED/radbin" --rdi "$FIX/rad_server_c0" --out:"$OD/rb.rdi" --thread_count:1 >/dev/null 2>&1
        HOME="$OD" "$ED/radbin" --breakpad "$FIX/rad_server_c0" --out:"$OD/rb.sym" --thread_count:1 >/dev/null 2>&1
        (
            cd "$RT/win_run"
            rm -f windows.exe windows.pdb windows.rdi
            HOME="$OD" "$ED/lnk" /BREPRO /NODEFAULTLIB /ENTRY:mainCRTStartup /SUBSYSTEM:CONSOLE /DEBUG:FULL /RAD_DEBUG /RAD_WORKERS:1 /OUT:windows.exe u0.obj u1.obj u2.obj u3.obj u4.obj u5.obj u6.obj >/dev/null 2>&1
            cp windows.exe windows.rdi "$OD/win/"
        )
        HOME="$OD" "$ED/raddbg" --bin --rdi "$FIX/rad_server_c0" --out:"$OD/rdbg.rdi" --thread_count:1 >/dev/null 2>&1
    done

    {
        for arm in lld_base bld_base bfd_head lld_head bld_head; do
            for f in sql_smoke_min.out sql_smoke_claude.out sql_bench.out lua_unit_min.out lua_arithmetic.out lua_calls.out lua_closures.out lua_strings.out lua_tables.out musl_run.out rb.rdi rb.sym win/windows.exe win/windows.rdi rdbg.rdi; do
                cmp -s "$RT/bfd_base/$f" "$RT/$arm/$f" || { echo "MISMATCH $arm $f" >&2; exit 1; }
            done
            printf "RUNTIME_PARITY\t%s\tvs_bfd_base=15/15_BYTE_EQUAL\n" "$arm"
        done
        for arm in base head; do
            ok=0
            tot=0
            for obj in "$WORK/obj_base/ctest"/*.o; do
                bn=$(basename "$obj" .o)
                tot=$((tot + 1))
                "$WORK/exe_${arm}/ctest/${bn}" > "$RT/ct.out"
                cmp -s "$RT/ct.out" "$CTEST_DIR/${bn}.c.expected" || { echo "CTEST MISMATCH $arm $bn" >&2; exit 1; }
                ok=$((ok + 1))
            done
            printf "RUNTIME_PARITY\tctest_bld_%s\tvs_expected=%d/%d\n" "$arm" "$ok" "$tot"
        done
    } > "$OUT/parity/runtime_parity.tsv"
    cat "$OUT/parity/runtime_parity.tsv"
' _ "$WORK" "$OUT" "$CL" "$FIX" "$LUA_SCRIPTS" "$CTEST_DIR" "$GATE_TMP"
echo "PHASE2_CENSUS_AND_PARITY_COMPLETE"
fi

# ============================================================================
# PHASE 3: --perf-stages 5 (sqlite3, shell, radbin, lnk, raddbg)
# ============================================================================
if [ "$PHASE" = "3" ] || [ "$PHASE" = "all" ]; then
for c in sqlite3 shell radbin lnk raddbg; do
    run_locked "stages_${c}" 120 bash -euo pipefail -c '
        c="$1"; BIN="$2"; OUT="$3"; SQL_DIR="$4"; RAD_BUILD="$5"
        SQL_FLAGS=(-I"$SQL_DIR" -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION)
        RAD_FLAGS=(-DBUILD_DEBUG=1 -D_GNU_SOURCE -D_USE_MATH_DEFINES
            -Dstrdup=_strdup -Dgnu_printf=printf -DLNX_WM_ICON=1
            "-DBUILD_GIT_HASH=\"5b0d5f6\""
            -DBUILD_GIT_HASH_FULL=5b0d5f67a46af5fffa52322e95a116dabf393103
            -nostdinc -I../src -I../local
            -I../../headers/gui/freetype2 -I../../headers/gui/libpng16
            -isystem ../../headers/gui -isystem ../../headers/clang -isystem ../../headers/system)
        tmp="/dev/shm/wf5309_stg_${c}"
        rm -rf "$tmp" && mkdir -p "$tmp"
        for arm in base head; do
            WF="$BIN/${arm}/buster-wf"
            case "$c" in
                sqlite3) taskset -c 2 "$WF" --perf-stages 5 "$SQL_DIR/sqlite3.c" "$tmp/${arm}.o" "${SQL_FLAGS[@]}" > "$OUT/ab/stages/${c}_${arm}.txt" ;;
                shell)   taskset -c 2 "$WF" --perf-stages 5 "$SQL_DIR/shell.c" "$tmp/${arm}.o" "${SQL_FLAGS[@]}" > "$OUT/ab/stages/${c}_${arm}.txt" ;;
                radbin)  (cd "$RAD_BUILD" && taskset -c 2 "$WF" --perf-stages 5 ../src/radbin/radbin_main.c "$tmp/${arm}.o" "${RAD_FLAGS[@]}") > "$OUT/ab/stages/${c}_${arm}.txt" ;;
                lnk)     (cd "$RAD_BUILD" && taskset -c 2 "$WF" --perf-stages 5 ../src/linker/lnk.c "$tmp/${arm}.o" "${RAD_FLAGS[@]}") > "$OUT/ab/stages/${c}_${arm}.txt" ;;
                raddbg)  (cd "$RAD_BUILD" && taskset -c 2 "$WF" --perf-stages 5 ../src/raddbg/raddbg_main.c "$tmp/${arm}.o" "${RAD_FLAGS[@]}") > "$OUT/ab/stages/${c}_${arm}.txt" ;;
            esac
        done
        rm -rf "$tmp"
    ' _ "$c" "$BIN" "$OUT" "$SQL_DIR" "$RAD_BUILD"
done
echo "PHASE3_STAGES_COMPLETE"
fi

# ============================================================================
# PHASE 4: 3-placement paired cold compile-only A/B across all 7 corpora
# ============================================================================
if [ "$PHASE" = "4" ] || [ "$PHASE" = "all" ]; then
WFB="$BIN/wf_bench"
mapfile -t LUA_FILES < "$LUA_LIST"
mapfile -t MUSL_FILES < "$MUSL_LIST"

for pad in 0 1040 2096; do
    CB="$BIN/base/buster-wf-cc-p${pad}"
    CH="$BIN/head/buster-wf-cc-p${pad}"

    for spec in "raddbg:../src/raddbg/raddbg_main.c" "radbin:../src/radbin/radbin_main.c" "lnk:../src/linker/lnk.c"; do
        IFS=: read -r c src_rel <<< "$spec"
        tmp="/dev/shm/wf5309_p_${c}_${pad}"
        rm -rf "$tmp" && mkdir -p "$tmp/b" "$tmp/h"
        run_locked "pair_compile_${c}_p${pad}" 180 "$WFB" --cpu 2 -C "$RAD_BUILD" --reps 15 --repeat 2 \
            --raw "$OUT/ab/pair_compile/${c}_p${pad}.raw" --pair -- \
            base "$CB" -c -w "${RAD_FLAGS[@]}" "$src_rel" -o "$tmp/b/out.o" ::: \
            head "$CH" -c -w "${RAD_FLAGS[@]}" "$src_rel" -o "$tmp/h/out.o" \
            > "$OUT/ab/pair_compile/${c}_p${pad}.txt"
        rm -rf "$tmp"
    done

    for spec in "sqlite3:$SQL_DIR/sqlite3.c" "shell:$SQL_DIR/shell.c"; do
        IFS=: read -r c src <<< "$spec"
        tmp="/dev/shm/wf5309_p_${c}_${pad}"
        rm -rf "$tmp" && mkdir -p "$tmp/b" "$tmp/h"
        run_locked "pair_compile_${c}_p${pad}" 120 "$WFB" --cpu 2 --reps 15 --repeat 2 \
            --raw "$OUT/ab/pair_compile/${c}_p${pad}.raw" --pair -- \
            base "$CB" -c -w "${SQL_FLAGS[@]}" "$src" -o "$tmp/b/out.o" ::: \
            head "$CH" -c -w "${SQL_FLAGS[@]}" "$src" -o "$tmp/h/out.o" \
            > "$OUT/ab/pair_compile/${c}_p${pad}.txt"
        rm -rf "$tmp"
    done

    tmp="/dev/shm/wf5309_p_lua33_${pad}"
    rm -rf "$tmp" && mkdir -p "$tmp"
    run_locked "pair_compile_lua33_p${pad}" 120 "$WFB" --cpu 2 -C "$tmp" --reps 15 --repeat 2 \
        --raw "$OUT/ab/pair_compile/lua33_p${pad}.raw" --pair -- \
        base "$CB" -c -w "${LUA_FLAGS[@]}" "${LUA_FILES[@]}" ::: \
        head "$CH" -c -w "${LUA_FLAGS[@]}" "${LUA_FILES[@]}" \
        > "$OUT/ab/pair_compile/lua33_p${pad}.txt"
    rm -rf "$tmp"

    tmp="/dev/shm/wf5309_p_musl1336_${pad}"
    rm -rf "$tmp" && mkdir -p "$tmp"
    run_locked "pair_compile_musl1336_p${pad}" 180 "$WFB" --cpu 2 -C "$tmp" --reps 15 --repeat 2 \
        --raw "$OUT/ab/pair_compile/musl1336_p${pad}.raw" --pair -- \
        base "$CB" "${MUSL_FLAGS[@]}" "${MUSL_FILES[@]}" ::: \
        head "$CH" "${MUSL_FLAGS[@]}" "${MUSL_FILES[@]}" \
        > "$OUT/ab/pair_compile/musl1336_p${pad}.txt"
    rm -rf "$tmp"
done
echo "PHASE4_AB_COMPILE_COMPLETE"
fi

# ============================================================================
# PHASE 5: Runtime speed A/B (SQLite speedtest1 + Lua 5-script suite)
# ============================================================================
if [ "$PHASE" = "5" ] || [ "$PHASE" = "all" ]; then
WFB="$BIN/wf_bench"
run_locked "build_rt_speedtest1" 120 bash -euo pipefail -c '
    BIN="$1"; WORK="$2"; OUT="$3"; CL="$4"; SQL_DIR="$5"; SPEEDTEST_C="$6"
    ST_DIR="$WORK/st"
    mkdir -p "$ST_DIR"
    printf "#include \"sqlite3.c\"\n#define randomFunc speedtest1_randomFunc\n#include \"%s\"\n" "$SPEEDTEST_C" > "$ST_DIR/speedtest1-unity.c"
    ST_FLAGS=(-DSQLITE_OMIT_LOAD_EXTENSION -DSQLITE_THREADSAFE=0 -DSQLITE_ENABLE_MEMSYS5 -DSQLITE_ENABLE_RTREE -I"$SQL_DIR" -I"$(dirname "$SPEEDTEST_C")")
    for arm in base head; do
        "$BIN/${arm}/buster-wf-cc-p0" -c -w "${ST_FLAGS[@]}" "$ST_DIR/speedtest1-unity.c" -o "$ST_DIR/st_${arm}.o"
        "$CL" -no-pie "$ST_DIR/st_${arm}.o" -lm -ldl -lpthread -o "$ST_DIR/speedtest1_${arm}"
    done
    # Verify identical hashes with --verify on /dev/shm tmpfs db
    mkdir -p /dev/shm/wf5309_st
    export SQLITE_TMPDIR=/dev/shm/wf5309_st
    ST_OPTS=(--shrink-memory --reprepare --stats --journal wal --size 5 --heap 40000000 64 --testset mix1)
    "$ST_DIR/speedtest1_base" "${ST_OPTS[@]}" --verify /dev/shm/wf5309_st/v_base.db > "$OUT/parity/speedtest1_verify_base.txt" 2>&1
    "$ST_DIR/speedtest1_head" "${ST_OPTS[@]}" --verify /dev/shm/wf5309_st/v_head.db > "$OUT/parity/speedtest1_verify_head.txt" 2>&1
    grep -E "verify|TOTAL|checksum|hash|Hash" "$OUT/parity/speedtest1_verify_base.txt" || true
    grep -E "verify|TOTAL|checksum|hash|Hash" "$OUT/parity/speedtest1_verify_head.txt" || true
    size "$ST_DIR/st_base.o" "$ST_DIR/st_head.o" > "$OUT/census/speedtest1_size.txt"
    cat "$OUT/census/speedtest1_size.txt"
' _ "$BIN" "$WORK" "$OUT" "$CL" "$SQL_DIR" "$SPEEDTEST_C"

mkdir -p /dev/shm/wf5309_st
export SQLITE_TMPDIR=/dev/shm/wf5309_st
ST_OPTS=(--shrink-memory --reprepare --stats --journal wal --size 5 --heap 40000000 64 --testset mix1)
run_locked "pair_rt_speedtest1" 180 "$WFB" --cpu 2 --reps 11 --repeat 2 \
    --raw "$OUT/ab/pair_runtime/speedtest1.raw" --pair -- \
    base "$WORK/st/speedtest1_base" "${ST_OPTS[@]}" /dev/shm/wf5309_st/run_base.db ::: \
    head "$WORK/st/speedtest1_head" "${ST_OPTS[@]}" /dev/shm/wf5309_st/run_head.db \
    > "$OUT/ab/pair_runtime/speedtest1.txt"
rm -rf /dev/shm/wf5309_st

for sc in arithmetic calls closures strings tables; do
    run_locked "pair_rt_lua_${sc}" 120 "$WFB" --cpu 2 --reps 15 --repeat 2 \
        --raw "$OUT/ab/pair_runtime/lua_${sc}.raw" --pair -- \
        base "$WORK/exe_base/bfd/lua33" "$LUA_SCRIPTS/${sc}.lua" ::: \
        head "$WORK/exe_head/bfd/lua33" "$LUA_SCRIPTS/${sc}.lua" \
        > "$OUT/ab/pair_runtime/lua_${sc}.txt"
done
echo "PHASE5_AB_RUNTIME_COMPLETE"
fi

echo "RUN_5309_DONE phase=$PHASE"
