#!/usr/bin/env bash
set -euo pipefail
export LC_ALL=C

ROOT="$HOME/buster-fast-bench/5274-agy"
BASE="$ROOT/base"
HEAD="$ROOT/head"
BIN="$ROOT/bin"
OUT="$ROOT/out"
LOCKS="$ROOT/locks"
WORK="$ROOT/work"

CL="$HOME/.cache/buster/benchpress-clang/efdd1dbd089b99bfcfcde7b8eb1236163f2e88df5a981cca4f783ec9cb5e0378/bin/clang"
OBJCOPY="$(dirname "$CL")/llvm-objcopy"
LOCK="$HOME/buster-fast-bench/exclusive.sh"
CORPUS="/var/lib/buster-9700x/corpora/preprocessor-391e729af658"
SQL_DIR="$CORPUS/sqlite"
SPEEDTEST_C="$HOME/buster-fast-bench/census-5321-5287/corpora/speedtest1.c"
LUA_SRC="$HOME/buster-fast-bench/census-5321-5287/corpora/lua-5.4.8/src"
LUA_SCRIPTS="$HOME/buster-fast-bench/census-5321-5287/corpora/lua_scripts"
MUSL_LIST="$HOME/buster-fast-bench/census-5321-5287/corpora/musl1336.list"
CTEST_DIR="$HOME/buster-fast-bench/4332-claude/build/c-testsuite/tests/single-exec"
RAD_ROOT="$HOME/buster-fast-bench/census-5254-5282-5289/corpora/rad"
RAD_BUILD="$RAD_ROOT/raddebugger/build"
CENSUS_REF="$HOME/buster-fast-bench/census-5253-5255-5292"
FIX="$CENSUS_REF/work/fixtures"

export EXCLUSIVE_OWNER="antigravity-5274"
export EXCLUSIVE_LINK="https://github.com/buster14a/buster/issues/5274"

mkdir -p "$BIN/base" "$BIN/head" "$BIN/obs" "$LOCKS" \
         "$WORK"/{obj_base,obj_head,obj_obs,rsp,exe_base,exe_head,rt,bench_rt} \
         "$OUT"/{parity,nm,obs,ab/{pair_compile,stages,perf_stat,perf_sym,pair_runtime,pmc_runtime}}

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
    EXCLUSIVE_TITLE="Wavefront #5274: $tag" "$LOCK" timeout -k 5 "$tsec" "$cmd_script" \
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

# 0. Provenance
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

# 1. Prepare disposable passive counter sources (unlocked)
python3 "$ROOT/make_5274_obs.py" "$ROOT"

# 2. Build 3-placement base & head binaries + wf_bench + passive observer binaries + verify .text.wf_hot_be
run_locked "build_ab_binaries" 240 bash -euo pipefail -c '
    CL="$1"; OBJCOPY="$2"; BASE="$3"; HEAD="$4"; BIN="$5"; OUT="$6"; ROOT="$7"
    "$CL" -O2 -Wall -Wextra -Werror "$HEAD/tools/wavefront/wf_bench.c" -o "$BIN/wf_bench" -lm
    "$BIN/wf_bench" --self-test > "$OUT/wf_bench_selftest.txt"
    for arm in base head; do
        sdir="$BASE"
        [ "$arm" = "head" ] && sdir="$HEAD"
        odir="$BIN/$arm"
        "$CL" -O3 -march=znver5 -fno-strict-aliasing -Wall -Wextra -Werror -I"$sdir/src" \
            -c "$sdir/tools/wavefront/wf_cc.c" -o "$odir/wf_cc.o"
        "$OBJCOPY" --dump-section=.text.wf_hot_be="$odir/hot_be.bin" "$odir/wf_cc.o"
        for pad in 0 1040 2096; do
            "$CL" -O2 -c -DWF_PAD_BYTES="$pad" "$sdir/tools/wavefront/wf_pad.c" -o "$odir/pad_${pad}.o"
            "$CL" -static -Wl,--wrap=__register_frame_info -Wl,--wrap=__deregister_frame_info -Wl,-e,wf_cc_start \
                "$odir/pad_${pad}.o" "$odir/wf_cc.o" -o "$odir/buster-wf-cc-p${pad}"
            nm -nS "$odir/buster-wf-cc-p${pad}" \
                | grep -E " (wf_text_pad|wf_eval_direct_call_hot|wf_expr_call_slow_cold|wf_eval_call_reg_warm|wf_emit_call_full_cold|wf_call_scan_args_slow_cold|wf_sysv_classify_struct_cold)\$" \
                > "$OUT/nm/${arm}_p${pad}.txt" || true
        done
        "$CL" -O3 -g -march=znver5 -fno-strict-aliasing -Wall -Wextra -Werror -I"$sdir/src" \
            "$sdir/tools/wavefront/wf_driver.c" -o "$odir/buster-wf" -lm
        # Passive observer binary (standard glibc entry)
        obs_dir="$ROOT/obs_src/$arm"
        "$CL" -O3 -march=znver5 -fno-strict-aliasing -Wall -Wextra -Werror -I"$obs_dir/src" \
            "$obs_dir/tools/wavefront/wf_cc.c" -o "$BIN/obs/cc_${arm}"
    done
    sha256sum "$BIN/base/hot_be.bin" "$BIN/head/hot_be.bin" > "$OUT/hot_be_sha256.txt"
    cat "$OUT/hot_be_sha256.txt"
    cmp -s "$BIN/base/hot_be.bin" "$BIN/head/hot_be.bin" || { echo "HOT_BE_CHANGED!" >&2; exit 1; }
    sha256sum "$BIN"/base/buster-wf-cc-p* "$BIN"/head/buster-wf-cc-p* \
              "$BIN/base/buster-wf" "$BIN/head/buster-wf" "$BIN/buster-ld" > "$OUT/bin_sha256.txt"
' _ "$CL" "$OBJCOPY" "$BASE" "$HEAD" "$BIN" "$OUT" "$ROOT"

# 3. Cold-call escape counters + .text sizes + 7-corpus runtime parity (bfd/lld/buster-ld + ctest 220)
run_locked "parity_and_escape_counts" 300 bash -euo pipefail -c '
    BIN="$1"; WORK="$2"; OUT="$3"; SQL_DIR="$4"; LUA_SRC="$5"; MUSL_LIST="$6"; CTEST_DIR="$7"; RAD_BUILD="$8"; FIX="$9"; CL="${10}"; LUA_SCRIPTS="${11}"
    CC_B="$BIN/base/buster-wf-cc-p0"
    CC_H="$BIN/head/buster-wf-cc-p0"
    BLD="$BIN/buster-ld"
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
    B3=("$FIX/b3_sse2.o" "$FIX/b3_sse41.o" "$FIX/b3_avx2.o" "$FIX/b3_avx512.o")
    RLIBS=(-latomic -Wl,--end-group -lpthread -lm -lrt -ldl -lX11 -lXext -lXfixes -lXrandr -lGL -lEGL -lfreetype)
    BLIBS=(-latomic -Wl,--end-group -lpthread -lm -lrt -ldl)

    for arm in base head; do
        rm -rf "$WORK/obj_${arm}" "$WORK/exe_${arm}"
        mkdir -p "$WORK/obj_${arm}"/{lua,musl,ctest} "$WORK/exe_${arm}"/{bld,bfd,lld,ctest}
    done

    "$CC_B" -c -w "${SQL_FLAGS[@]}" "$SQL_DIR/sqlite3.c" -o "$WORK/obj_base/sqlite3.o"
    "$CC_H" -c -w "${SQL_FLAGS[@]}" "$SQL_DIR/sqlite3.c" -o "$WORK/obj_head/sqlite3.o"
    "$CC_B" -c -w "${SQL_FLAGS[@]}" "$SQL_DIR/shell.c" -o "$WORK/obj_base/shell.o"
    "$CC_H" -c -w "${SQL_FLAGS[@]}" "$SQL_DIR/shell.c" -o "$WORK/obj_head/shell.o"

    mapfile -t LF < "$FIX/lua33.list"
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

    # Passive escape-count observer across all 7 corpora + passive .o parity verification
    rm -rf "$WORK/obj_obs"
    mkdir -p "$WORK/obj_obs"/{base,head}/{lua,musl}
    {
        echo -e "corpus\tarm\ttext_bytes\tslow_entry\twarm_hit\twarm_miss\tfull_cold\tfull_direct\tfull_indirect\tpassive_o_match"
        for arm in base head; do
            OCC="$BIN/obs/cc_${arm}"
            OD="$WORK/obj_obs/$arm"
            for sc in sqlite3 shell; do
                line=$("$OCC" -c -w "${SQL_FLAGS[@]}" "$SQL_DIR/${sc}.c" -o "$OD/${sc}.o" 2>&1 | grep "^WF5274_OBS ")
                tb=$(readelf -SW "$OD/${sc}.o" | awk "/ \.text /{print strtonum(\"0x\"\$6)}")
                cmp -s "$OD/${sc}.o" "$WORK/obj_${arm}/${sc}.o" && pm="EXACT" || pm="DIFF"
                echo "$line" | awk -v c="$sc" -v a="$arm" -v tb="$tb" -v pm="$pm" "{for(i=2;i<=NF;i++){split(\$i,kv,\"=\");m[kv[1]]=kv[2]} printf \"%s\\t%s\\t%s\\t%s\\t%s\\t%s\\t%s\\t%s\\t%s\\t%s\\n\",c,a,tb,m[\"slow_entry\"],m[\"warm_hit\"],m[\"warm_miss\"],m[\"full_cold\"],m[\"full_direct\"],m[\"full_indirect\"],pm}"
            done
            line=$( (cd "$OD/lua" && "$OCC" -c -w "${LUA_FLAGS[@]}" "${LF[@]}") 2>&1 | grep "^WF5274_OBS ")
            tb=$(readelf -SW "$OD"/lua/*.o | awk "/ \.text /{s+=strtonum(\"0x\"\$6)} END{print s}")
            ok=1
            for o in "$OD"/lua/*.o; do cmp -s "$o" "$WORK/obj_${arm}/lua/$(basename "$o")" || ok=0; done
            [ "$ok" = "1" ] && pm="EXACT" || pm="DIFF"
            echo "$line" | awk -v c="lua33" -v a="$arm" -v tb="$tb" -v pm="$pm" "{for(i=2;i<=NF;i++){split(\$i,kv,\"=\");m[kv[1]]=kv[2]} printf \"%s\\t%s\\t%s\\t%s\\t%s\\t%s\\t%s\\t%s\\t%s\\t%s\\n\",c,a,tb,m[\"slow_entry\"],m[\"warm_hit\"],m[\"warm_miss\"],m[\"full_cold\"],m[\"full_direct\"],m[\"full_indirect\"],pm}"

            line=$( (cd "$OD/musl" && "$OCC" "${MUSL_FLAGS[@]}" "${MF[@]}") 2>&1 | grep "^WF5274_OBS ")
            tb=$(readelf -SW "$OD"/musl/*.o | awk "/ \.text /{s+=strtonum(\"0x\"\$6)} END{print s}")
            ok=1
            for o in "$OD"/musl/*.o; do cmp -s "$o" "$WORK/obj_${arm}/musl/$(basename "$o")" || ok=0; done
            [ "$ok" = "1" ] && pm="EXACT" || pm="DIFF"
            echo "$line" | awk -v c="musl1336" -v a="$arm" -v tb="$tb" -v pm="$pm" "{for(i=2;i<=NF;i++){split(\$i,kv,\"=\");m[kv[1]]=kv[2]} printf \"%s\\t%s\\t%s\\t%s\\t%s\\t%s\\t%s\\t%s\\t%s\\t%s\\n\",c,a,tb,m[\"slow_entry\"],m[\"warm_hit\"],m[\"warm_miss\"],m[\"full_cold\"],m[\"full_direct\"],m[\"full_indirect\"],pm}"

            for spec in "radbin:../src/radbin/radbin_main.c" "lnk:../src/linker/lnk.c" "raddbg:../src/raddbg/raddbg_main.c"; do
                IFS=: read -r name src <<< "$spec"
                line=$( (cd "$RAD_BUILD" && "$OCC" -c -w "${RAD_FLAGS[@]}" "$src" -o "$OD/${name}.o") 2>&1 | grep "^WF5274_OBS ")
                tb=$(readelf -SW "$OD/${name}.o" | awk "/ \.text /{print strtonum(\"0x\"\$6)}")
                if [ "$name" = "lnk" ]; then
                    objcopy -O binary -j .text "$OD/${name}.o" "$OD/${name}.text"
                    objcopy -O binary -j .text "$WORK/obj_${arm}/${name}.o" "$OD/${name}.ref.text"
                    cmp -s "$OD/${name}.text" "$OD/${name}.ref.text" && pm="EXACT_TEXT" || pm="DIFF"
                else
                    cmp -s "$OD/${name}.o" "$WORK/obj_${arm}/${name}.o" && pm="EXACT" || pm="DIFF"
                fi
                echo "$line" | awk -v c="$name" -v a="$arm" -v tb="$tb" -v pm="$pm" "{for(i=2;i<=NF;i++){split(\$i,kv,\"=\");m[kv[1]]=kv[2]} printf \"%s\\t%s\\t%s\\t%s\\t%s\\t%s\\t%s\\t%s\\t%s\\t%s\\n\",c,a,tb,m[\"slow_entry\"],m[\"warm_hit\"],m[\"warm_miss\"],m[\"full_cold\"],m[\"full_direct\"],m[\"full_indirect\"],pm}"
            done
        done
    } > "$OUT/obs/cold_call_escape_counts.tsv"
    cat "$OUT/obs/cold_call_escape_counts.tsv"

    # Link all 6 targets with buster-ld, ld.lld, and ld.bfd + 220 c-testsuite with buster-ld
    CENSUS_REF="$HOME/buster-fast-bench/census-5253-5255-5292"
    for w in sqlite3_shell lua33 radbin lnk raddbg musl_run; do
        for arm in base head; do
            sed -e "s|/home/david/buster-fast-bench/census-5253-5255-5292/work/obj_stock|$WORK/obj_${arm}|g" \
                -e "s|/home/david/buster-fast-bench/census-5253-5255-5292/work/exe/bld_stock|$WORK/exe_${arm}/bld|g" \
                "$CENSUS_REF/work/rsp/${w}_stock.rsp" > "$WORK/rsp/${w}_${arm}.rsp"
            "$BLD" @"$WORK/rsp/${w}_${arm}.rsp"
        done
    done
    for arm in base head; do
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

    # Runtime parity across bfd_base, bfd_head, lld_head, bld_head (15/15) + 220/220 c-testsuite
    RT="$WORK/rt"
    rm -rf "$RT"
    mkdir -p "$RT/win_run"
    cp "$FIX"/win/u*.obj "$RT/win_run/"
    for spec in "bfd_base:$WORK/exe_base/bfd" "bfd_head:$WORK/exe_head/bfd" "lld_head:$WORK/exe_head/lld" "bld_head:$WORK/exe_head/bld"; do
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
        for arm in bfd_head lld_head bld_head; do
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

    # Keep linked radbin binaries for runtime gate before cleaning
    mkdir -p "$WORK/bench_rt/base" "$WORK/bench_rt/head"
    cp -f "$WORK/exe_base/bfd/radbin" "$WORK/bench_rt/base/radbin"
    cp -f "$WORK/exe_head/bfd/radbin" "$WORK/bench_rt/head/radbin"
    rm -rf "$WORK/obj_obs" "$WORK/rt" "$WORK/exe_base" "$WORK/exe_head" "$WORK/obj_base" "$WORK/obj_head" "$WORK/rsp"
' _ "$BIN" "$WORK" "$OUT" "$SQL_DIR" "$LUA_SRC" "$MUSL_LIST" "$CTEST_DIR" "$RAD_BUILD" "$FIX" "$CL" "$LUA_SCRIPTS"

# 4. 3-placement paired cold compile A/B (WF_PAD_BYTES={0,1040,2096}) across all 7 corpora
WFB="$BIN/wf_bench"
mapfile -t LUA_FILES < "$FIX/lua33.list"
mapfile -t MUSL_FILES < "$MUSL_LIST"

for pad in 0 1040 2096; do
    CB="$BIN/base/buster-wf-cc-p${pad}"
    CH="$BIN/head/buster-wf-cc-p${pad}"

    for spec in "raddbg:../src/raddbg/raddbg_main.c" "radbin:../src/radbin/radbin_main.c" "lnk:../src/linker/lnk.c"; do
        IFS=: read -r c src_rel <<< "$spec"
        tmp="/dev/shm/wf5274_p_${c}_${pad}"
        rm -rf "$tmp" && mkdir -p "$tmp/b" "$tmp/h"
        run_locked "pair_compile_${c}_p${pad}" 180 "$WFB" --cpu 2 -C "$RAD_BUILD" --reps 19 --repeat 2 \
            --raw "$OUT/ab/pair_compile/${c}_p${pad}.raw" --pair -- \
            base "$CB" -c -w "${RAD_FLAGS[@]}" "$src_rel" -o "$tmp/b/o.o" ::: \
            head "$CH" -c -w "${RAD_FLAGS[@]}" "$src_rel" -o "$tmp/h/o.o" \
            > "$OUT/ab/pair_compile/${c}_p${pad}.txt"
        rm -rf "$tmp"
    done

    for sc in sqlite3 shell; do
        tmp="/dev/shm/wf5274_p_${sc}_${pad}"
        rm -rf "$tmp" && mkdir -p "$tmp/b" "$tmp/h"
        run_locked "pair_compile_${sc}_p${pad}" 180 "$WFB" --cpu 2 --reps 19 --repeat 2 \
            --raw "$OUT/ab/pair_compile/${sc}_p${pad}.raw" --pair -- \
            base "$CB" -c -w "${SQL_FLAGS[@]}" "$SQL_DIR/${sc}.c" -o "$tmp/b/o.o" ::: \
            head "$CH" -c -w "${SQL_FLAGS[@]}" "$SQL_DIR/${sc}.c" -o "$tmp/h/o.o" \
            > "$OUT/ab/pair_compile/${sc}_p${pad}.txt"
        rm -rf "$tmp"
    done

    tmp="/dev/shm/wf5274_p_lua33_${pad}"
    rm -rf "$tmp" && mkdir -p "$tmp"
    run_locked "pair_compile_lua33_p${pad}" 180 "$WFB" --cpu 2 -C "$tmp" --reps 19 --repeat 2 \
        --raw "$OUT/ab/pair_compile/lua33_p${pad}.raw" --pair -- \
        base "$CB" -c -w "${LUA_FLAGS[@]}" "${LUA_FILES[@]}" ::: \
        head "$CH" -c -w "${LUA_FLAGS[@]}" "${LUA_FILES[@]}" \
        > "$OUT/ab/pair_compile/lua33_p${pad}.txt"
    rm -rf "$tmp"

    tmp="/dev/shm/wf5274_p_musl1336_${pad}"
    rm -rf "$tmp" && mkdir -p "$tmp"
    run_locked "pair_compile_musl1336_p${pad}" 180 "$WFB" --cpu 2 -C "$tmp" --reps 19 --repeat 2 \
        --raw "$OUT/ab/pair_compile/musl1336_p${pad}.raw" --pair -- \
        base "$CB" "${MUSL_FLAGS[@]}" "${MUSL_FILES[@]}" ::: \
        head "$CH" "${MUSL_FLAGS[@]}" "${MUSL_FILES[@]}" \
        > "$OUT/ab/pair_compile/musl1336_p${pad}.txt"
    rm -rf "$tmp"
done

# 5. Non-multiplexed --perf-stages 5 (base vs head)
for arm in base head; do
    WF="$BIN/${arm}/buster-wf"
    tmp="/dev/shm/wf5274_stg_${arm}"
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

# 6. perf stat -j + perf record symbol breakdown on raddbg, lnk, radbin (base vs head)
for arm in base head; do
    CC="$BIN/${arm}/buster-wf-cc-p0"
    WF="$BIN/${arm}/buster-wf"
    tmp="/dev/shm/wf5274_pstat_${arm}"
    rm -rf "$tmp" && mkdir -p "$tmp"
    run_locked "perf_stat_rad_${arm}" 180 bash -euo pipefail -c '
        CC="$1"; WF="$2"; RAD_BUILD="$3"; TMP="$4"; OUT="$5"; ARM="$6"
        RAD_FLAGS=(-DBUILD_DEBUG=1 -D_GNU_SOURCE -D_USE_MATH_DEFINES
            -Dstrdup=_strdup -Dgnu_printf=printf -DLNX_WM_ICON=1
            "-DBUILD_GIT_HASH=\"5b0d5f6\""
            -DBUILD_GIT_HASH_FULL=5b0d5f67a46af5fffa52322e95a116dabf393103
            -nostdinc -I../src -I../local
            -I../../headers/gui/freetype2 -I../../headers/gui/libpng16
            -isystem ../../headers/gui -isystem ../../headers/clang -isystem ../../headers/system)
        ev="cycles:u,instructions:u,branches:u,branch-misses:u"
        for spec in "raddbg:../src/raddbg/raddbg_main.c" "lnk:../src/linker/lnk.c" "radbin:../src/radbin/radbin_main.c"; do
            IFS=: read -r name src <<< "$spec"
            (cd "$RAD_BUILD" && taskset -c 2 perf stat -j -r 5 -e "$ev" -o "$OUT/ab/perf_stat/${name}_${ARM}.json" \
                -- "$CC" -c -w "${RAD_FLAGS[@]}" "$src" -o "$TMP/${name}.o")
        done
        # Symbol-level profile on raddbg (10 warm compiles in buster-wf -c -w)
        (cd "$RAD_BUILD" && taskset -c 2 perf record -e cycles:u -c 20000 -o "$TMP/raddbg.perf" -- \
            bash -c "for i in \$(seq 1 10); do \"$WF\" -c -w \"\$@\" ../src/raddbg/raddbg_main.c -o \"$TMP/raddbg.o\"; done" _ "${RAD_FLAGS[@]}")
        perf report -i "$TMP/raddbg.perf" --stdio --no-children --percent-limit 0.05 --sort symbol \
            | head -n 80 > "$OUT/ab/perf_sym/raddbg_${ARM}.txt"
    ' _ "$CC" "$WF" "$RAD_BUILD" "$tmp" "$OUT" "$arm"
    rm -rf "$tmp"
done

# 7. Runtime gate: sqlite3 speedtest1 --size 15 --memdb + radbin --rdi
RTB="$WORK/bench_rt"
run_locked "build_runtime_speedtest1" 120 bash -euo pipefail -c '
    BIN="$1"; CL="$2"; SQL_DIR="$3"; SPEEDTEST_C="$4"; RTB="$5"; FIX="$6"
    ST_FLAGS=(-I"$SQL_DIR" -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION -DSQLITE_ENABLE_RTREE)
    for arm in base head; do
        CC="$BIN/${arm}/buster-wf-cc-p0"
        "$CC" -c -w "${ST_FLAGS[@]}" "$SQL_DIR/sqlite3.c" -o "$RTB/${arm}/sqlite3_st.o"
        "$CC" -c -w "${ST_FLAGS[@]}" "$SPEEDTEST_C" -o "$RTB/${arm}/speedtest1.o"
        "$CL" -no-pie "$RTB/${arm}/sqlite3_st.o" "$RTB/${arm}/speedtest1.o" -lm -ldl -lpthread -o "$RTB/${arm}/speedtest1"
    done
    "$RTB/base/speedtest1" --size 15 --memdb > "$RTB/st_base.out"
    "$RTB/head/speedtest1" --size 15 --memdb > "$RTB/st_head.out"
    diff -u <(grep -v "TOTAL" "$RTB/st_base.out" | sed "s/[0-9]\+\.[0-9]\+s//g") <(grep -v "TOTAL" "$RTB/st_head.out" | sed "s/[0-9]\+\.[0-9]\+s//g")
    HOME="$RTB/base" "$RTB/base/radbin" --rdi "$FIX/rad_server_c0" --out:"$RTB/base.rdi" --thread_count:1 >/dev/null 2>&1
    HOME="$RTB/head" "$RTB/head/radbin" --rdi "$FIX/rad_server_c0" --out:"$RTB/head.rdi" --thread_count:1 >/dev/null 2>&1
    cmp -s "$RTB/base.rdi" "$RTB/head.rdi"
    echo "RUNTIME_GATE_PARITY_OK"
' _ "$BIN" "$CL" "$SQL_DIR" "$SPEEDTEST_C" "$RTB" "$FIX"

run_locked "pair_runtime_speedtest1" 180 "$WFB" --cpu 2 --reps 11 --repeat 2 \
    --raw "$OUT/ab/pair_runtime/speedtest1_s15.raw" --pair -- \
    base "$RTB/base/speedtest1" --size 15 --memdb ::: \
    head "$RTB/head/speedtest1" --size 15 --memdb \
    > "$OUT/ab/pair_runtime/speedtest1_s15.txt"

tmp_rb="/dev/shm/wf5274_rt_radbin"
rm -rf "$tmp_rb" && mkdir -p "$tmp_rb/b" "$tmp_rb/h"
run_locked "pair_runtime_radbin_rdi" 180 "$WFB" --cpu 2 --reps 11 --repeat 2 \
    --raw "$OUT/ab/pair_runtime/radbin_rdi.raw" --pair -- \
    base "$RTB/base/radbin" --rdi "$FIX/rad_server_c0" --out:"$tmp_rb/b/out.rdi" --thread_count:1 ::: \
    head "$RTB/head/radbin" --rdi "$FIX/rad_server_c0" --out:"$tmp_rb/h/out.rdi" --thread_count:1 \
    > "$OUT/ab/pair_runtime/radbin_rdi.txt"
rm -rf "$tmp_rb"

run_locked "pmc_runtime_gate" 120 bash -euo pipefail -c '
    RTB="$1"; OUT="$2"; FIX="$3"
    ev="cycles:u,instructions:u,branches:u,branch-misses:u"
    tmp="/dev/shm/wf5274_pmc_rt"
    rm -rf "$tmp" && mkdir -p "$tmp"
    for arm in base head; do
        taskset -c 2 perf stat -j -r 5 -e "$ev" -o "$OUT/ab/pmc_runtime/speedtest1_${arm}.json" \
            -- "$RTB/${arm}/speedtest1" --size 15 --memdb > /dev/null
        taskset -c 2 perf stat -j -r 5 -e "$ev" -o "$OUT/ab/pmc_runtime/radbin_rdi_${arm}.json" \
            -- "$RTB/${arm}/radbin" --rdi "$FIX/rad_server_c0" --out:"$tmp/out_${arm}.rdi" --thread_count:1 > /dev/null 2>&1
    done
    rm -rf "$tmp"
' _ "$RTB" "$OUT" "$FIX"

rm -rf "$RTB" "$ROOT/obs_src"
echo "=== FINAL_5274_9700X_COMPLETE ==="
