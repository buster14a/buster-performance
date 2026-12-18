#!/usr/bin/env bash
# Final 9700X verification suite for buster#5292 (Part of #4961):
#   1. Build base + head 3-placement buster-wf-cc-p{0,1040,2096}, buster-wf, tools, buster-ld
#   2. Full wf_gates (all 9 gates, 1 short lock per gate)
#   3. Relocation census (8 corpora) + 238/238 PT_LOAD/.text byte-identity + 15/15 & 220/220 runtime parity
#   4. 3-placement paired cold compile-only A/B + --perf-stages 5 + buster-ld/lld/bfd paired link A/B + PMC
set -euo pipefail
export LC_ALL=C
PHASE="${1:-all}"

ROOT="$HOME/buster-fast-bench/5292-agy/final"
BASE="$ROOT/base"
HEAD="$ROOT/head"
BIN="$ROOT/bin"
OUT="$ROOT/out"
LOCKS="$ROOT/locks"
WORK="$ROOT/work"

CL="$HOME/.cache/buster/benchpress-clang/efdd1dbd089b99bfcfcde7b8eb1236163f2e88df5a981cca4f783ec9cb5e0378/bin/clang"
LOCK="$HOME/buster-fast-bench/exclusive.sh"
CORPUS="/var/lib/buster-9700x/corpora/preprocessor-391e729af658"
SQL_DIR="$CORPUS/sqlite"
LUA_SRC="$HOME/buster-fast-bench/census-5321-5287/corpora/lua-5.4.8/src"
LUA_SCRIPTS="$HOME/buster-fast-bench/census-5321-5287/corpora/lua_scripts"
MUSL_LIST="$HOME/buster-fast-bench/census-5321-5287/corpora/musl1336.list"
CTEST_DIR="$HOME/buster-fast-bench/4332-claude/build/c-testsuite/tests/single-exec"
RAD_ROOT="$HOME/buster-fast-bench/census-5254-5282-5289/corpora/rad"
RAD_BUILD="$RAD_ROOT/raddebugger/build"
CENSUS_REF="$HOME/buster-fast-bench/census-5253-5255-5292"
FIX="$CENSUS_REF/work/fixtures"

export EXCLUSIVE_OWNER="antigravity-5292"
export EXCLUSIVE_LINK="https://github.com/buster14a/buster/pull/5408"

mkdir -p "$BIN/base" "$BIN/head" "$LOCKS" "$WORK"/{obj_base,obj_head,rsp,exe_base,exe_head,rt} \
         "$OUT"/{gates,parity,nm,ab/{pair_compile,stages,pair_link,pmc,bld_time}}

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
    EXCLUSIVE_TITLE="Wavefront #5292: $tag" "$LOCK" timeout -k 5 "$tsec" "$cmd_script" \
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

if [ "$PHASE" = "1" ] || [ "$PHASE" = "all" ]; then
# 0. Record environment & provenance
{
    echo "date_utc=$(date -u +%FT%TZ)"
    echo "host=$(uname -n)"
    echo "kernel=$(uname -r)"
    echo "clang=$("$CL" --version | head -n 1)"
    echo "base_sha=$(git -C "$BASE" rev-parse HEAD)"
    echo "head_sha=$(git -C "$HEAD" rev-parse HEAD)"
    echo "cpu10_online=$(cat /sys/devices/system/cpu/cpu10/online 2>/dev/null || echo ?)"
    echo "cpu2_governor=$(cat /sys/devices/system/cpu/cpu2/cpufreq/scaling_governor 2>/dev/null || echo ?)"
    lscpu | grep -E "Model name|CPU\(s\):|Thread|Core|MHz" || true
    echo "thp_enabled=$(cat /sys/kernel/mm/transparent_hugepage/enabled)"
    echo "thp_defrag=$(cat /sys/kernel/mm/transparent_hugepage/defrag)"
} > "$OUT/host_env.txt"

# 1. Build tools, buster-wf, and 3-placement buster-wf-cc-p{0,1040,2096} for base & head
run_locked "build_binaries" 240 bash -euo pipefail -c '
    CL="$1"; BASE="$2"; HEAD="$3"; BIN="$4"; OUT="$5"; CENSUS_REF="$6"
    "$CL" -O2 -Wall -Wextra -Werror "$HEAD/tools/wavefront/wf_gates.c" -o "$BIN/wf_gates"
    "$CL" -O2 -Wall -Wextra -Werror "$HEAD/tools/wavefront/wf_bench.c" -o "$BIN/wf_bench" -lm
    "$BIN/wf_bench" --self-test > "$OUT/wf_bench_selftest.txt"
    cp "$CENSUS_REF/bin/wf_elf_load_cmp" "$BIN/wf_elf_load_cmp"
    cp "$CENSUS_REF/bin/wf_5292_census" "$BIN/wf_5292_census"
    for arm in base head; do
        sdir="$BASE"
        [ "$arm" = "head" ] && sdir="$HEAD"
        odir="$BIN/$arm"
        "$CL" -O3 -march=znver5 -fno-strict-aliasing -Wall -Wextra -Werror -I"$sdir/src" \
            -c "$sdir/tools/wavefront/wf_cc.c" -o "$odir/wf_cc.o"
        for pad in 0 1040 2096; do
            "$CL" -O2 -c -DWF_PAD_BYTES="$pad" "$sdir/tools/wavefront/wf_pad.c" -o "$odir/pad_${pad}.o"
            "$CL" -static -Wl,--wrap=__register_frame_info -Wl,--wrap=__deregister_frame_info -Wl,-e,wf_cc_start \
                "$odir/pad_${pad}.o" "$odir/wf_cc.o" -o "$odir/buster-wf-cc-p${pad}"
            nm -nS "$odir/buster-wf-cc-p${pad}" \
                | grep -E " (wf_text_pad|wf_fold_local_text_relocs|wf_build_elf|wf_flush_and_patch_tile|wf_compile_memory|wf_lower_function|wf_encode_flush)\$" \
                > "$OUT/nm/${arm}_p${pad}.txt" || true
        done
        "$CL" -O3 -g -march=znver5 -fno-strict-aliasing -Wall -Wextra -Werror -I"$sdir/src" \
            "$sdir/tools/wavefront/wf_driver.c" -o "$odir/buster-wf" -lm
    done
    sha256sum "$BIN"/base/buster-wf-cc-p* "$BIN"/head/buster-wf-cc-p* \
              "$BIN/base/buster-wf" "$BIN/head/buster-wf" > "$OUT/bin_sha256.txt"
' _ "$CL" "$BASE" "$HEAD" "$BIN" "$OUT" "$CENSUS_REF"

# 2. Full wf_gates on head (all 9 gates, one short lock per gate)
GATE_TMP="/dev/shm/wf_5292_final_gates"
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
    run_locked "gate_${g}" 240 "$BIN/wf_gates" "${GATE_ARGS[@]}" --only "$g" \
        > "$OUT/gates/gate_${g}.log" 2>&1
done
cp "$GATE_TMP/buster-ld" "$BIN/buster-ld"
sha256sum "$BIN/buster-ld" >> "$OUT/bin_sha256.txt"
rm -rf "$GATE_TMP"

# 3. Compile all 8 corpora (base & head p0) + relocation census + 238/238 PT_LOAD/.text + 15/15 & 220/220 runtime parity
run_locked "compile_and_census" 240 bash -euo pipefail -c '
    BIN="$1"; WORK="$2"; OUT="$3"; SQL_DIR="$4"; LUA_SRC="$5"; MUSL_LIST="$6"; CTEST_DIR="$7"; RAD_BUILD="$8"; HEAD="$9"; FIX="${10}"
    CC_B="$BIN/base/buster-wf-cc-p0"
    CC_H="$BIN/head/buster-wf-cc-p0"
    SQL_FLAGS=(-I"$SQL_DIR" -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION)
    LUA_FLAGS=(-std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX -I"$LUA_SRC")
    MUSL_FLAGS=(-w -std=c99 -nostdinc -ffreestanding -D_XOPEN_SOURCE=700
        -I"/var/lib/buster-9700x/corpora/preprocessor-391e729af658/libc/musl/arch/x86_64"
        -I"/var/lib/buster-9700x/corpora/preprocessor-391e729af658/libc/musl/arch/generic"
        -I"/var/lib/buster-9700x/corpora/preprocessor-391e729af658/musl-generated/obj/src/internal"
        -I"/var/lib/buster-9700x/corpora/preprocessor-391e729af658/libc/musl/src/include"
        -I"/var/lib/buster-9700x/corpora/preprocessor-391e729af658/libc/musl/src/internal"
        -I"/var/lib/buster-9700x/corpora/preprocessor-391e729af658/musl-generated/obj/include"
        -I"/var/lib/buster-9700x/corpora/preprocessor-391e729af658/libc/musl/include" -c)
    RAD_FLAGS=(-DBUILD_DEBUG=1 -D_GNU_SOURCE -D_USE_MATH_DEFINES
        -Dstrdup=_strdup -Dgnu_printf=printf -DLNX_WM_ICON=1
        "-DBUILD_GIT_HASH=\"5b0d5f6\""
        -DBUILD_GIT_HASH_FULL=5b0d5f67a46af5fffa52322e95a116dabf393103
        -nostdinc -I../src -I../local
        -I../../headers/gui/freetype2 -I../../headers/gui/libpng16
        -isystem ../../headers/gui -isystem ../../headers/clang -isystem ../../headers/system)

    for arm in base head; do
        mkdir -p "$WORK/obj_${arm}"/{lua,musl,ctest}
    done

    # sqlite3 & shell
    "$CC_B" -c -w "${SQL_FLAGS[@]}" "$SQL_DIR/sqlite3.c" -o "$WORK/obj_base/sqlite3.o"
    "$CC_H" -c -w "${SQL_FLAGS[@]}" "$SQL_DIR/sqlite3.c" -o "$WORK/obj_head/sqlite3.o"
    "$CC_B" -c -w "${SQL_FLAGS[@]}" "$SQL_DIR/shell.c" -o "$WORK/obj_base/shell.o"
    "$CC_H" -c -w "${SQL_FLAGS[@]}" "$SQL_DIR/shell.c" -o "$WORK/obj_head/shell.o"

    # Lua 33
    mapfile -t LF < "$FIX/lua33.list"
    (cd "$WORK/obj_base/lua" && "$CC_B" -c -w "${LUA_FLAGS[@]}" "${LF[@]}")
    (cd "$WORK/obj_head/lua" && "$CC_H" -c -w "${LUA_FLAGS[@]}" "${LF[@]}")

    # RAD unity units (same wall-clock second for identical __TIME__)
    for spec in "radbin:../src/radbin/radbin_main.c" "lnk:../src/linker/lnk.c" "raddbg:../src/raddbg/raddbg_main.c"; do
        IFS=: read -r name src <<< "$spec"
        for try in 1 2 3 4 5; do
            s0=$(date +%s)
            (cd "$RAD_BUILD" && "$CC_B" -c -w "${RAD_FLAGS[@]}" "$src" -o "$WORK/obj_base/${name}.o")
            (cd "$RAD_BUILD" && "$CC_H" -c -w "${RAD_FLAGS[@]}" "$src" -o "$WORK/obj_head/${name}.o")
            s1=$(date +%s)
            if [ "$s0" = "$s1" ]; then break; fi
            sleep 0.1
        done
    done

    # musl 1,336
    mapfile -t MF < "$MUSL_LIST"
    (cd "$WORK/obj_base/musl" && "$CC_B" "${MUSL_FLAGS[@]}" "${MF[@]}")
    (cd "$WORK/obj_head/musl" && "$CC_H" "${MUSL_FLAGS[@]}" "${MF[@]}")

    # c-testsuite 220
    mapfile -t CF < <(ls "$CTEST_DIR"/*.c | sort)
    (cd "$WORK/obj_base/ctest" && "$CC_B" -c -w -I"$CTEST_DIR" "${CF[@]}")
    (cd "$WORK/obj_head/ctest" && "$CC_H" -c -w -I"$CTEST_DIR" "${CF[@]}")

    # fold_reloc readelf -Wr receipt
    "$CC_B" -c -w "$HEAD/tests/wavefront/values/fold_reloc.c" -o "$WORK/obj_base/fold_reloc.o"
    "$CC_H" -c -w "$HEAD/tests/wavefront/values/fold_reloc.c" -o "$WORK/obj_head/fold_reloc.o"
    {
        echo "=== BASE fold_reloc.o ==="
        readelf -Wr "$WORK/obj_base/fold_reloc.o"
        echo "=== HEAD fold_reloc.o ==="
        readelf -Wr "$WORK/obj_head/fold_reloc.o"
    } > "$OUT/parity/fold_reloc_readelf.txt"

    # Relocation census across all 8 corpora
    CENS="$BIN/wf_5292_census"
    for arm in base head; do
        find "$WORK/obj_${arm}/lua" -name '*.o' | sort > "$WORK/lua_${arm}.list"
        find "$WORK/obj_${arm}/musl" -name '*.o' | sort > "$WORK/musl_${arm}.list"
        find "$WORK/obj_${arm}/ctest" -name '*.o' | sort > "$WORK/ctest_${arm}.list"
    done
    {
        "$CENS" --header --label raddbg_base "$WORK/obj_base/raddbg.o"
        "$CENS" --label radbin_base "$WORK/obj_base/radbin.o"
        "$CENS" --label lnk_base "$WORK/obj_base/lnk.o"
        "$CENS" --label sqlite3_base "$WORK/obj_base/sqlite3.o"
        "$CENS" --label shell_base "$WORK/obj_base/shell.o"
        "$CENS" --label lua33_base --list "$WORK/lua_base.list"
        "$CENS" --label musl1336_base --list "$WORK/musl_base.list"
        "$CENS" --label ctest220_base --list "$WORK/ctest_base.list"
        "$CENS" --label raddbg_head "$WORK/obj_head/raddbg.o"
        "$CENS" --label radbin_head "$WORK/obj_head/radbin.o"
        "$CENS" --label lnk_head "$WORK/obj_head/lnk.o"
        "$CENS" --label sqlite3_head "$WORK/obj_head/sqlite3.o"
        "$CENS" --label shell_head "$WORK/obj_head/shell.o"
        "$CENS" --label lua33_head --list "$WORK/lua_head.list"
        "$CENS" --label musl1336_head --list "$WORK/musl_head.list"
        "$CENS" --label ctest220_head --list "$WORK/ctest_head.list"
    } > "$OUT/parity/reloc_census.tsv"
    cat "$OUT/parity/reloc_census.tsv"
' _ "$BIN" "$WORK" "$OUT" "$SQL_DIR" "$LUA_SRC" "$MUSL_LIST" "$CTEST_DIR" "$RAD_BUILD" "$HEAD" "$FIX"
fi

if [ "$PHASE" = "1" ] || [ "$PHASE" = "1b" ] || [ "$PHASE" = "1c" ] || [ "$PHASE" = "all" ]; then
if [ "$PHASE" = "1b" ]; then
run_locked "reloc_census" 60 bash -euo pipefail -c '
    BIN="$1"; WORK="$2"; OUT="$3"
    CENS="$BIN/wf_5292_census"
    for arm in base head; do
        find "$WORK/obj_${arm}/lua" -name "*.o" | sort > "$WORK/lua_${arm}.list"
        find "$WORK/obj_${arm}/musl" -name "*.o" | sort > "$WORK/musl_${arm}.list"
        find "$WORK/obj_${arm}/ctest" -name "*.o" | sort > "$WORK/ctest_${arm}.list"
    done
    {
        "$CENS" --header --label raddbg_base "$WORK/obj_base/raddbg.o"
        "$CENS" --label radbin_base "$WORK/obj_base/radbin.o"
        "$CENS" --label lnk_base "$WORK/obj_base/lnk.o"
        "$CENS" --label sqlite3_base "$WORK/obj_base/sqlite3.o"
        "$CENS" --label shell_base "$WORK/obj_base/shell.o"
        "$CENS" --label lua33_base --list "$WORK/lua_base.list"
        "$CENS" --label musl1336_base --list "$WORK/musl_base.list"
        "$CENS" --label ctest220_base --list "$WORK/ctest_base.list"
        "$CENS" --label raddbg_head "$WORK/obj_head/raddbg.o"
        "$CENS" --label radbin_head "$WORK/obj_head/radbin.o"
        "$CENS" --label lnk_head "$WORK/obj_head/lnk.o"
        "$CENS" --label sqlite3_head "$WORK/obj_head/sqlite3.o"
        "$CENS" --label shell_head "$WORK/obj_head/shell.o"
        "$CENS" --label lua33_head --list "$WORK/lua_head.list"
        "$CENS" --label musl1336_head --list "$WORK/musl_head.list"
        "$CENS" --label ctest220_head --list "$WORK/ctest_head.list"
    } > "$OUT/parity/reloc_census.tsv"
    cat "$OUT/parity/reloc_census.tsv"
' _ "$BIN" "$WORK" "$OUT"
fi

# Generate buster-ld response files (parity outputs in $WORK/exe_{base,head}; bench outputs in /dev/shm)
for w in sqlite3_shell lua33 radbin lnk raddbg musl_run; do
    for arm in base head; do
        sed -e "s|/home/david/buster-fast-bench/census-5253-5255-5292/work/obj_stock|$WORK/obj_${arm}|g" \
            -e "s|/home/david/buster-fast-bench/census-5253-5255-5292/work/exe/bld_stock|$WORK/exe_${arm}/bld|g" \
            "$CENSUS_REF/work/rsp/${w}_stock.rsp" > "$WORK/rsp/${w}_${arm}.rsp"
        sed -e "s|/home/david/buster-fast-bench/census-5253-5255-5292/work/obj_stock|$WORK/obj_${arm}|g" \
            -e "s|/home/david/buster-fast-bench/census-5253-5255-5292/work/exe/bld_stock|/dev/shm/wf5292_final_link/bld_${arm}|g" \
            "$CENSUS_REF/work/rsp/${w}_stock.rsp" > "$WORK/rsp/${w}_${arm}_shm.rsp"
    done
done

# Link & PT_LOAD/.text byte-identity (238/238) + runtime parity (15/15 + 220/220)
run_locked "link_and_runtime_parity" 240 bash -euo pipefail -c '
    BIN="$1"; WORK="$2"; OUT="$3"; CL="$4"; FIX="$5"; LUA_SCRIPTS="$6"; CTEST_DIR="$7"
    BLD="$BIN/buster-ld"
    CMP="$BIN/wf_elf_load_cmp"
    B3=("$FIX/b3_sse2.o" "$FIX/b3_sse41.o" "$FIX/b3_avx2.o" "$FIX/b3_avx512.o")
    RLIBS=(-latomic -Wl,--end-group -lpthread -lm -lrt -ldl -lX11 -lXext -lXfixes -lXrandr -lGL -lEGL -lfreetype)
    BLIBS=(-latomic -Wl,--end-group -lpthread -lm -lrt -ldl)

    for arm in base head; do
        mkdir -p "$WORK/exe_${arm}"/{bld,bfd,lld,ctest}
        for w in sqlite3_shell lua33 radbin lnk raddbg musl_run; do
            "$BLD" @"$WORK/rsp/${w}_${arm}.rsp"
        done
        for ld in bfd lld; do
            ldf=()
            [ "$ld" = "lld" ] && ldf=(-fuse-ld=lld)
            "$CL" -no-pie "${ldf[@]}" "$WORK/obj_${arm}/sqlite3.o" "$WORK/obj_${arm}/shell.o" -lm -lpthread -ldl -o "$WORK/exe_${arm}/${ld}/sqlite3_shell"
            "$CL" -no-pie "${ldf[@]}" "$WORK/obj_${arm}"/lua/*.o -lm -ldl -o "$WORK/exe_${arm}/${ld}/lua33"
            "$CL" -no-pie "${ldf[@]}" -Wl,--start-group "$WORK/obj_${arm}/radbin.o" "${B3[@]}" "${BLIBS[@]}" -o "$WORK/exe_${arm}/${ld}/radbin"
            "$CL" -no-pie "${ldf[@]}" -Wl,--start-group "$WORK/obj_${arm}/lnk.o" "${B3[@]}" "${BLIBS[@]}" -o "$WORK/exe_${arm}/${ld}/lnk"
            "$CL" -no-pie "${ldf[@]}" -Wl,--start-group "$WORK/obj_${arm}/raddbg.o" "${B3[@]}" "${RLIBS[@]}" -o "$WORK/exe_${arm}/${ld}/raddbg"
            "$CL" -no-pie "${ldf[@]}" "$FIX/musl_run.o" "$WORK/obj_${arm}/musl/strverscmp.o" "$WORK/obj_${arm}/musl/crypt_sha256.o" "$WORK/obj_${arm}/musl/bsearch.o" -o "$WORK/exe_${arm}/${ld}/musl_run"
        done
    done

    # c-testsuite 220 links with buster-ld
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

    # Compare all 238 executables (18 main + 220 c-testsuite)
    fail=0
    pass=0
    {
        echo -e "target\tlinker\tresult"
        for ld in bld bfd lld; do
            for w in sqlite3_shell lua33 radbin lnk raddbg musl_run; do
                res=$("$CMP" "$WORK/exe_base/${ld}/${w}" "$WORK/exe_head/${ld}/${w}")
                echo -e "${w}\t${ld}\t${res}"
                if echo "$res" | grep -q "PT_LOAD_EQ=YES.*TEXT_EQ=YES.*diff_bytes=0"; then
                    pass=$((pass + 1))
                else
                    fail=$((fail + 1))
                fi
            done
        done
        ct_pass=0
        ct_fail=0
        for obj in "$WORK/obj_base/ctest"/*.o; do
            bn=$(basename "$obj" .o)
            res=$("$CMP" "$WORK/exe_base/ctest/${bn}" "$WORK/exe_head/ctest/${bn}")
            if echo "$res" | grep -q "PT_LOAD_EQ=YES.*TEXT_EQ=YES.*diff_bytes=0"; then
                ct_pass=$((ct_pass + 1))
                pass=$((pass + 1))
            else
                echo -e "ctest_${bn}\tbld\t${res}"
                ct_fail=$((ct_fail + 1))
                fail=$((fail + 1))
            fi
        done
        echo -e "ctest_220_summary\tbld\tpass=${ct_pass} fail=${ct_fail}"
        echo -e "TOTAL\tall\tpass=${pass} fail=${fail}"
    } > "$OUT/parity/elf_load_cmp.tsv"
    tail -n 22 "$OUT/parity/elf_load_cmp.tsv"
    [ "$fail" -eq 0 ]

    # Runtime parity: 15/15 (lld_base, bld_base, bld_head vs bfd_base) + 220/220 c-testsuite
    RT="$WORK/rt"
    rm -rf "$RT"
    mkdir -p "$RT/win_run"
    cp "$FIX"/win/u*.obj "$RT/win_run/"
    for spec in "bfd_base:$WORK/exe_base/bfd" "lld_base:$WORK/exe_base/lld" "bld_base:$WORK/exe_base/bld" "bld_head:$WORK/exe_head/bld"; do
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
        for arm in lld_base bld_base bld_head; do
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
' _ "$BIN" "$WORK" "$OUT" "$CL" "$FIX" "$LUA_SCRIPTS" "$CTEST_DIR"
echo "PHASE1_GATES_AND_PARITY_COMPLETE"
fi

if [ "$PHASE" = "2" ] || [ "$PHASE" = "all" ]; then
# 4. 3-placement paired cold compile-only A/B on CPU 2 (WF_PAD_BYTES={0,1040,2096})
WFB="$BIN/wf_bench"
mapfile -t LUA_FILES < "$FIX/lua33.list"
mapfile -t MUSL_FILES < "$MUSL_LIST"

for pad in 0 1040 2096; do
    CB="$BIN/base/buster-wf-cc-p${pad}"
    CH="$BIN/head/buster-wf-cc-p${pad}"

    for spec in "raddbg:../src/raddbg/raddbg_main.c" "radbin:../src/radbin/radbin_main.c" "lnk:../src/linker/lnk.c"; do
        IFS=: read -r c src_rel <<< "$spec"
        tmp="/dev/shm/wf5292_p_${c}_${pad}"
        rm -rf "$tmp" && mkdir -p "$tmp/b" "$tmp/h"
        run_locked "pair_compile_${c}_p${pad}" 180 "$WFB" --cpu 2 -C "$RAD_BUILD" --reps 19 --repeat 2 \
            --raw "$OUT/ab/pair_compile/${c}_p${pad}.raw" --pair -- \
            base "$CB" -c -w "${RAD_FLAGS[@]}" "$src_rel" -o "$tmp/b/o.o" ::: \
            head "$CH" -c -w "${RAD_FLAGS[@]}" "$src_rel" -o "$tmp/h/o.o" \
            > "$OUT/ab/pair_compile/${c}_p${pad}.txt"
        rm -rf "$tmp"
    done

    for sc in sqlite3 shell; do
        tmp="/dev/shm/wf5292_p_${sc}_${pad}"
        rm -rf "$tmp" && mkdir -p "$tmp/b" "$tmp/h"
        run_locked "pair_compile_${sc}_p${pad}" 180 "$WFB" --cpu 2 --reps 19 --repeat 2 \
            --raw "$OUT/ab/pair_compile/${sc}_p${pad}.raw" --pair -- \
            base "$CB" -c -w "${SQL_FLAGS[@]}" "$SQL_DIR/${sc}.c" -o "$tmp/b/o.o" ::: \
            head "$CH" -c -w "${SQL_FLAGS[@]}" "$SQL_DIR/${sc}.c" -o "$tmp/h/o.o" \
            > "$OUT/ab/pair_compile/${sc}_p${pad}.txt"
        rm -rf "$tmp"
    done

    tmp="/dev/shm/wf5292_p_lua33_${pad}"
    rm -rf "$tmp" && mkdir -p "$tmp"
    run_locked "pair_compile_lua33_p${pad}" 180 "$WFB" --cpu 2 -C "$tmp" --reps 19 --repeat 2 \
        --raw "$OUT/ab/pair_compile/lua33_p${pad}.raw" --pair -- \
        base "$CB" -c -w "${LUA_FLAGS[@]}" "${LUA_FILES[@]}" ::: \
        head "$CH" -c -w "${LUA_FLAGS[@]}" "${LUA_FILES[@]}" \
        > "$OUT/ab/pair_compile/lua33_p${pad}.txt"
    rm -rf "$tmp"

    tmp="/dev/shm/wf5292_p_musl1336_${pad}"
    rm -rf "$tmp" && mkdir -p "$tmp"
    run_locked "pair_compile_musl1336_p${pad}" 180 "$WFB" --cpu 2 -C "$tmp" --reps 19 --repeat 2 \
        --raw "$OUT/ab/pair_compile/musl1336_p${pad}.raw" --pair -- \
        base "$CB" "${MUSL_FLAGS[@]}" "${MUSL_FILES[@]}" ::: \
        head "$CH" "${MUSL_FLAGS[@]}" "${MUSL_FILES[@]}" \
        > "$OUT/ab/pair_compile/musl1336_p${pad}.txt"
    rm -rf "$tmp"
done

# 5. Hardware-counter --perf-stages 5 (100.00% running share, base vs head)
for arm in base head; do
    WF="$BIN/${arm}/buster-wf"
    tmp="/dev/shm/wf5292_stg_${arm}"
    rm -rf "$tmp" && mkdir -p "$tmp"
    run_locked "perf_stages_${arm}" 180 bash -euo pipefail -c '
        WF="$1"; SQL_DIR="$2"; RAD_BUILD="$3"; TMP="$4"; OUT="$5"; ARM="$6"
        SQL_FLAGS=(-I"$SQL_DIR" -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION)
        RAD_FLAGS=(-DBUILD_DEBUG=1 -D_GNU_SOURCE -D_USE_MATH_DEFINES
            -Dstrdup=_strdup -Dgnu_printf=printf -DLNX_WM_ICON=1
            "-DBUILD_GIT_HASH=\"5b0d5f6\""
            -DBUILD_GIT_HASH_FULL=5b0d5f67a46af5fffa52322e95a116dabf393103
            -nostdinc -I../src -I../local
            -I../../headers/gui/freetype2 -I../../headers/gui/libpng16
            -isystem ../../headers/gui -isystem ../../headers/clang -isystem ../../headers/system)
        taskset -c 2 "$WF" --perf-stages 5 "$SQL_DIR/sqlite3.c" "$TMP/s3.o" "${SQL_FLAGS[@]}" > "$OUT/ab/stages/sqlite3_${ARM}.txt"
        taskset -c 2 "$WF" --perf-stages 5 "$SQL_DIR/shell.c" "$TMP/sh.o" "${SQL_FLAGS[@]}" > "$OUT/ab/stages/shell_${ARM}.txt"
        (cd "$RAD_BUILD" && taskset -c 2 "$WF" --perf-stages 5 ../src/radbin/radbin_main.c "$TMP/rb.o" "${RAD_FLAGS[@]}" > "$OUT/ab/stages/radbin_${ARM}.txt")
        (cd "$RAD_BUILD" && taskset -c 2 "$WF" --perf-stages 5 ../src/linker/lnk.c "$TMP/lnk.o" "${RAD_FLAGS[@]}" > "$OUT/ab/stages/lnk_${ARM}.txt")
        (cd "$RAD_BUILD" && taskset -c 2 "$WF" --perf-stages 5 ../src/raddbg/raddbg_main.c "$TMP/rd.o" "${RAD_FLAGS[@]}" > "$OUT/ab/stages/raddbg_${ARM}.txt")
    ' _ "$WF" "$SQL_DIR" "$RAD_BUILD" "$tmp" "$OUT" "$arm"
    rm -rf "$tmp"
done

# 6. Paired buster-ld link A/B + PMC (4 events -> 100.00% running) + --time + lld/bfd link A/B
BLD="$BIN/buster-ld"
SHM_LINK="/dev/shm/wf5292_final_link"
rm -rf "$SHM_LINK" && mkdir -p "$SHM_LINK"/{bld_base,bld_head,ext}

for w in sqlite3_shell lua33 radbin lnk raddbg; do
    run_locked "pair_link_bld_${w}" 180 "$WFB" --cpu 2 --reps 25 --repeat 2 \
        --raw "$OUT/ab/pair_link/bld_${w}.raw" --pair -- \
        base "$BLD" @"$WORK/rsp/${w}_base_shm.rsp" ::: \
        head "$BLD" @"$WORK/rsp/${w}_head_shm.rsp" \
        > "$OUT/ab/pair_link/bld_${w}.txt"

    run_locked "pmc_bld_${w}" 180 bash -euo pipefail -c '
        BLD="$1"; WORK="$2"; OUT="$3"; W="$4"
        ev="cycles:u,cycles:k,instructions:u,branches:u"
        for arm in base head; do
            taskset -c 2 perf stat -j -r 9 -e "$ev" -o "$OUT/ab/pmc/bld_${W}_${arm}.json" \
                -- "$BLD" @"$WORK/rsp/${W}_${arm}_shm.rsp"
            : > "$OUT/ab/bld_time/${W}_${arm}.txt"
            for i in $(seq 1 11); do
                taskset -c 2 "$BLD" --time @"$WORK/rsp/${W}_${arm}_shm.rsp" 2>> "$OUT/ab/bld_time/${W}_${arm}.txt"
            done
        done
    ' _ "$BLD" "$WORK" "$OUT" "$w"
done

run_locked "pair_link_bfd_sqlite3_shell" 180 "$WFB" --cpu 2 --reps 15 --repeat 2 \
    --raw "$OUT/ab/pair_link/bfd_sqlite3_shell.raw" --pair -- \
    base "$CL" -no-pie "$WORK/obj_base/sqlite3.o" "$WORK/obj_base/shell.o" -lm -lpthread -ldl -o "$SHM_LINK/ext/sq_bfd_b" ::: \
    head "$CL" -no-pie "$WORK/obj_head/sqlite3.o" "$WORK/obj_head/shell.o" -lm -lpthread -ldl -o "$SHM_LINK/ext/sq_bfd_h" \
    > "$OUT/ab/pair_link/bfd_sqlite3_shell.txt"

run_locked "pair_link_lld_sqlite3_shell" 180 "$WFB" --cpu 2 --reps 15 --repeat 2 \
    --raw "$OUT/ab/pair_link/lld_sqlite3_shell.raw" --pair -- \
    base "$CL" -no-pie -fuse-ld=lld "$WORK/obj_base/sqlite3.o" "$WORK/obj_base/shell.o" -lm -lpthread -ldl -o "$SHM_LINK/ext/sq_lld_b" ::: \
    head "$CL" -no-pie -fuse-ld=lld "$WORK/obj_head/sqlite3.o" "$WORK/obj_head/shell.o" -lm -lpthread -ldl -o "$SHM_LINK/ext/sq_lld_h" \
    > "$OUT/ab/pair_link/lld_sqlite3_shell.txt"

run_locked "pair_link_bfd_raddbg" 180 "$WFB" --cpu 2 --reps 15 --repeat 2 \
    --raw "$OUT/ab/pair_link/bfd_raddbg.raw" --pair -- \
    base "$CL" -no-pie -Wl,--start-group "$WORK/obj_base/raddbg.o" "${B3_OBJS[@]}" "${RADDBG_LIBS[@]}" -o "$SHM_LINK/ext/rd_bfd_b" ::: \
    head "$CL" -no-pie -Wl,--start-group "$WORK/obj_head/raddbg.o" "${B3_OBJS[@]}" "${RADDBG_LIBS[@]}" -o "$SHM_LINK/ext/rd_bfd_h" \
    > "$OUT/ab/pair_link/bfd_raddbg.txt"

run_locked "pair_link_lld_raddbg" 180 "$WFB" --cpu 2 --reps 15 --repeat 2 \
    --raw "$OUT/ab/pair_link/lld_raddbg.raw" --pair -- \
    base "$CL" -no-pie -fuse-ld=lld -Wl,--start-group "$WORK/obj_base/raddbg.o" "${B3_OBJS[@]}" "${RADDBG_LIBS[@]}" -o "$SHM_LINK/ext/rd_lld_b" ::: \
    head "$CL" -no-pie -fuse-ld=lld -Wl,--start-group "$WORK/obj_head/raddbg.o" "${B3_OBJS[@]}" "${RADDBG_LIBS[@]}" -o "$SHM_LINK/ext/rd_lld_h" \
    > "$OUT/ab/pair_link/lld_raddbg.txt"

rm -rf "$SHM_LINK"
echo "PHASE2_AB_COMPLETE"
fi
echo "FINAL_5292_9700X_COMPLETE"
