#!/usr/bin/env bash
set -euo pipefail
export LC_ALL=C

ROOT="$HOME/buster-fast-bench/5278-agy"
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
SPEEDTEST_C="$HOME/buster-fast-bench/census-5321-5287/corpora/speedtest1.c"
LUA_SRC="$HOME/buster-fast-bench/census-5321-5287/corpora/lua-5.4.8/src"
LUA_SCRIPTS="$HOME/buster-fast-bench/census-5321-5287/corpora/lua_scripts"
MUSL_LIST="$HOME/buster-fast-bench/census-5321-5287/corpora/musl1336.list"
CTEST_DIR="$HOME/buster-fast-bench/4332-claude/build/c-testsuite/tests/single-exec"
RAD_ROOT="$HOME/buster-fast-bench/census-5254-5282-5289/corpora/rad"
RAD_BUILD="$RAD_ROOT/raddebugger/build"
CENSUS_REF="$HOME/buster-fast-bench/census-5253-5255-5292"
FIX="$CENSUS_REF/work/fixtures"

export EXCLUSIVE_OWNER="agy-5278"
export EXCLUSIVE_LINK="https://github.com/buster14a/buster/pull/5412"

mkdir -p "$BIN/base" "$BIN/head" "$BIN/obs" "$LOCKS" \
         "$WORK"/{obj_base,obj_head,obj_obs,rsp,exe_base,exe_head,rt,bench_rt} \
         "$OUT"/{parity,nm,ovf_sep,ab/{pair_compile,stages,pair_runtime,pmc_runtime}}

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
    EXCLUSIVE_TITLE="Wavefront #5278: $tag" "$LOCK" timeout -k 5 "$tsec" "$cmd_script" \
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
    echo "base_sha=bc9f529aa15996c431fa98883414f8076940fbd2"
    echo "head_sha=8db5a39a81225e0e6664aefaa29b451a1ce98d04"
    echo "cpu10_online=$(cat /sys/devices/system/cpu/cpu10/online 2>/dev/null || echo ?)"
    echo "cpu2_governor=$(cat /sys/devices/system/cpu/cpu2/cpufreq/scaling_governor 2>/dev/null || echo ?)"
    lscpu | grep -E "Model name|CPU\(s\):|Thread|Core|MHz" || true
    echo "thp_enabled=$(cat /sys/kernel/mm/transparent_hugepage/enabled)"
    echo "thp_defrag=$(cat /sys/kernel/mm/transparent_hugepage/defrag)"
} > "$OUT/host_env.txt"

# 1. Build 3-placement base & head binaries + wf_bench + observer binaries
python3 "$ROOT/make_ovf_observer.py" "$ROOT"

run_locked "build_ab_binaries" 240 bash -euo pipefail -c '
    CL="$1"; BASE="$2"; HEAD="$3"; BIN="$4"; OUT="$5"; ROOT="$6"
    "$CL" -O2 -Wall -Wextra -Werror "$HEAD/tools/wavefront/wf_bench.c" -o "$BIN/wf_bench" -lm
    "$BIN/wf_bench" --self-test > "$OUT/wf_bench_selftest.txt"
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
                | grep -E " (wf_text_pad|wf_scan_addr_taken_cold|wf_lower_function|wf_lower_function_body_fast|wf_flush_mops_cold|wf_encode_flush|wf_compile_memory)\$" \
                > "$OUT/nm/${arm}_p${pad}.txt" || true
        done
        "$CL" -O3 -g -march=znver5 -fno-strict-aliasing -Wall -Wextra -Werror -I"$sdir/src" \
            "$sdir/tools/wavefront/wf_driver.c" -o "$odir/buster-wf" -lm
    done
    # Disposable passive observer binaries (standard glibc entry so fprintf works unconditionally)
    for obs in base_cnt head_keep_ovf_cnt head_cnt; do
        sdir="$ROOT/ovf_sep/$obs"
        "$CL" -O3 -march=znver5 -fno-strict-aliasing -Wall -Wextra -Werror -I"$sdir/src" \
            "$sdir/tools/wavefront/wf_cc.c" -o "$BIN/obs/cc_${obs}"
    done
    sha256sum "$BIN"/base/buster-wf-cc-p* "$BIN"/head/buster-wf-cc-p* \
              "$BIN/base/buster-wf" "$BIN/head/buster-wf" "$BIN/buster-ld" > "$OUT/bin_sha256.txt"
' _ "$CL" "$BASE" "$HEAD" "$BIN" "$OUT" "$ROOT"

# 2. Parity + .text & dead-save census + RAD overflow separation across all 7 corpora + ctest220
run_locked "parity_census_and_ovf_sep" 300 bash -euo pipefail -c '
    BIN="$1"; WORK="$2"; OUT="$3"; SQL_DIR="$4"; LUA_SRC="$5"; MUSL_LIST="$6"; CTEST_DIR="$7"; RAD_BUILD="$8"; FIX="$9"; CL="${10}"; ROOT="${11}"; LUA_SCRIPTS="${12}"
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

    # .text size & dead-save census
    for arm in base head; do
        find "$WORK/obj_${arm}/lua" -name "*.o" | sort > "$WORK/lua_${arm}.list"
        find "$WORK/obj_${arm}/musl" -name "*.o" | sort > "$WORK/musl_${arm}.list"
        find "$WORK/obj_${arm}/ctest" -name "*.o" | sort > "$WORK/ctest_${arm}.list"
    done
    CENS="$ROOT/dead_save_census.py"
    {
        python3 "$CENS" --header --label sqlite3_base "$WORK/obj_base/sqlite3.o"
        python3 "$CENS" --label sqlite3_head "$WORK/obj_head/sqlite3.o"
        python3 "$CENS" --label shell_base "$WORK/obj_base/shell.o"
        python3 "$CENS" --label shell_head "$WORK/obj_head/shell.o"
        python3 "$CENS" --label lua33_base --list "$WORK/lua_base.list"
        python3 "$CENS" --label lua33_head --list "$WORK/lua_head.list"
        python3 "$CENS" --label musl1336_base --list "$WORK/musl_base.list"
        python3 "$CENS" --label musl1336_head --list "$WORK/musl_head.list"
        python3 "$CENS" --label radbin_base "$WORK/obj_base/radbin.o"
        python3 "$CENS" --label radbin_head "$WORK/obj_head/radbin.o"
        python3 "$CENS" --label lnk_base "$WORK/obj_base/lnk.o"
        python3 "$CENS" --label lnk_head "$WORK/obj_head/lnk.o"
        python3 "$CENS" --label raddbg_base "$WORK/obj_base/raddbg.o"
        python3 "$CENS" --label raddbg_head "$WORK/obj_head/raddbg.o"
        python3 "$CENS" --label ctest220_base --list "$WORK/ctest_base.list"
        python3 "$CENS" --label ctest220_head --list "$WORK/ctest_head.list"
    } > "$OUT/parity/dead_save_census.tsv"

    # RAD 1-function overflow separation + passive observer verification across all 7 corpora
    rm -rf "$WORK/obj_obs"
    mkdir -p "$WORK/obj_obs"/{base_cnt,head_keep_ovf_cnt,head_cnt}/{lua,musl}
    {
        echo -e "corpus\tarm\ttext_bytes\tfns\tscan_calls\tovf_fns\traw_ovf_fns\tscan_marks\tparams_reg\tparams_stack_at\tlocals_reg\tlocals_stack_at\tsaved_used\tpassive_o_match"
        for obs in base_cnt head_keep_ovf_cnt head_cnt; do
            OCC="$BIN/obs/cc_${obs}"
            OD="$WORK/obj_obs/$obs"
            ref_arm=""
            [ "$obs" = "base_cnt" ] && ref_arm="base"
            [ "$obs" = "head_cnt" ] && ref_arm="head"

            for sc in sqlite3 shell; do
                line=$("$OCC" -c -w "${SQL_FLAGS[@]}" "$SQL_DIR/${sc}.c" -o "$OD/${sc}.o" 2>&1 | grep "^WF_OBS ")
                tb=$(readelf -SW "$OD/${sc}.o" | awk "/ \.text /{print strtonum(\"0x\"\$6)}")
                pm="n/a"
                if [ -n "$ref_arm" ]; then
                    cmp -s "$OD/${sc}.o" "$WORK/obj_${ref_arm}/${sc}.o" && pm="EXACT" || pm="DIFF"
                fi
                echo "$line" | awk -v c="$sc" -v a="$obs" -v tb="$tb" -v pm="$pm" "{for(i=2;i<=NF;i++){split(\$i,kv,\"=\");m[kv[1]]=kv[2]} printf \"%s\\t%s\\t%s\\t%s\\t%s\\t%s\\t%s\\t%s\\t%s\\t%s\\t%s\\t%s\\t%s\\t%s\\n\",c,a,tb,m[\"fns\"],m[\"scan_calls\"],m[\"ovf_fns\"],m[\"raw_ovf_fns\"],m[\"scan_marks\"],m[\"params_reg\"],m[\"params_stack_at\"],m[\"locals_reg\"],m[\"locals_stack_at\"],m[\"saved_used\"],pm}"
            done

            line=$( (cd "$OD/lua" && "$OCC" -c -w "${LUA_FLAGS[@]}" "${LF[@]}") 2>&1 | grep "^WF_OBS ")
            tb=$(readelf -SW "$OD"/lua/*.o | awk "/ \.text /{s+=strtonum(\"0x\"\$6)} END{print s}")
            pm="n/a"
            if [ -n "$ref_arm" ]; then
                ok=1
                for o in "$OD"/lua/*.o; do cmp -s "$o" "$WORK/obj_${ref_arm}/lua/$(basename "$o")" || ok=0; done
                [ "$ok" = "1" ] && pm="EXACT" || pm="DIFF"
            fi
            echo "$line" | awk -v c="lua33" -v a="$obs" -v tb="$tb" -v pm="$pm" "{for(i=2;i<=NF;i++){split(\$i,kv,\"=\");m[kv[1]]=kv[2]} printf \"%s\\t%s\\t%s\\t%s\\t%s\\t%s\\t%s\\t%s\\t%s\\t%s\\t%s\\t%s\\t%s\\t%s\\n\",c,a,tb,m[\"fns\"],m[\"scan_calls\"],m[\"ovf_fns\"],m[\"raw_ovf_fns\"],m[\"scan_marks\"],m[\"params_reg\"],m[\"params_stack_at\"],m[\"locals_reg\"],m[\"locals_stack_at\"],m[\"saved_used\"],pm}"

            line=$( (cd "$OD/musl" && "$OCC" "${MUSL_FLAGS[@]}" "${MF[@]}") 2>&1 | grep "^WF_OBS ")
            tb=$(readelf -SW "$OD"/musl/*.o | awk "/ \.text /{s+=strtonum(\"0x\"\$6)} END{print s}")
            pm="n/a"
            if [ -n "$ref_arm" ]; then
                ok=1
                for o in "$OD"/musl/*.o; do cmp -s "$o" "$WORK/obj_${ref_arm}/musl/$(basename "$o")" || ok=0; done
                [ "$ok" = "1" ] && pm="EXACT" || pm="DIFF"
            fi
            echo "$line" | awk -v c="musl1336" -v a="$obs" -v tb="$tb" -v pm="$pm" "{for(i=2;i<=NF;i++){split(\$i,kv,\"=\");m[kv[1]]=kv[2]} printf \"%s\\t%s\\t%s\\t%s\\t%s\\t%s\\t%s\\t%s\\t%s\\t%s\\t%s\\t%s\\t%s\\t%s\\n\",c,a,tb,m[\"fns\"],m[\"scan_calls\"],m[\"ovf_fns\"],m[\"raw_ovf_fns\"],m[\"scan_marks\"],m[\"params_reg\"],m[\"params_stack_at\"],m[\"locals_reg\"],m[\"locals_stack_at\"],m[\"saved_used\"],pm}"

            for spec in "radbin:../src/radbin/radbin_main.c" "lnk:../src/linker/lnk.c" "raddbg:../src/raddbg/raddbg_main.c"; do
                IFS=: read -r name src <<< "$spec"
                line=$( (cd "$RAD_BUILD" && "$OCC" -c -w "${RAD_FLAGS[@]}" "$src" -o "$OD/${name}.o") 2>&1 | grep "^WF_OBS ")
                tb=$(readelf -SW "$OD/${name}.o" | awk "/ \.text /{print strtonum(\"0x\"\$6)}")
                pm="n/a"
                if [ -n "$ref_arm" ]; then
                    if [ "$name" = "lnk" ]; then
                        # lnk embeds __TIME__ so check .text section SHA-256 identity instead of raw .o
                        objcopy -O binary -j .text "$OD/${name}.o" "$OD/${name}.text"
                        objcopy -O binary -j .text "$WORK/obj_${ref_arm}/${name}.o" "$OD/${name}.ref.text"
                        cmp -s "$OD/${name}.text" "$OD/${name}.ref.text" && pm="EXACT_TEXT" || pm="DIFF"
                    else
                        cmp -s "$OD/${name}.o" "$WORK/obj_${ref_arm}/${name}.o" && pm="EXACT" || pm="DIFF"
                    fi
                fi
                echo "$line" | awk -v c="$name" -v a="$obs" -v tb="$tb" -v pm="$pm" "{for(i=2;i<=NF;i++){split(\$i,kv,\"=\");m[kv[1]]=kv[2]} printf \"%s\\t%s\\t%s\\t%s\\t%s\\t%s\\t%s\\t%s\\t%s\\t%s\\t%s\\t%s\\t%s\\t%s\\n\",c,a,tb,m[\"fns\"],m[\"scan_calls\"],m[\"ovf_fns\"],m[\"raw_ovf_fns\"],m[\"scan_marks\"],m[\"params_reg\"],m[\"params_stack_at\"],m[\"locals_reg\"],m[\"locals_stack_at\"],m[\"saved_used\"],pm}"
            done
        done
    } > "$OUT/ovf_sep/placement_and_overflow_decomposition.tsv"
    cat "$OUT/ovf_sep/placement_and_overflow_decomposition.tsv"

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
    rm -rf "$WORK/obj_obs" "$WORK/rt" "$WORK/exe_base" "$WORK/exe_head" "$WORK/obj_base" "$WORK/obj_head" "$WORK/rsp"
' _ "$BIN" "$WORK" "$OUT" "$SQL_DIR" "$LUA_SRC" "$MUSL_LIST" "$CTEST_DIR" "$RAD_BUILD" "$FIX" "$CL" "$ROOT" "$LUA_SCRIPTS"

# 3. 3-placement paired cold compile A/B (WF_PAD_BYTES={0,1040,2096}) across all 7 corpora
WFB="$BIN/wf_bench"
mapfile -t LUA_FILES < "$FIX/lua33.list"
mapfile -t MUSL_FILES < "$MUSL_LIST"

for pad in 0 1040 2096; do
    CB="$BIN/base/buster-wf-cc-p${pad}"
    CH="$BIN/head/buster-wf-cc-p${pad}"

    for spec in "raddbg:../src/raddbg/raddbg_main.c" "radbin:../src/radbin/radbin_main.c" "lnk:../src/linker/lnk.c"; do
        IFS=: read -r c src_rel <<< "$spec"
        tmp="/dev/shm/wf5278_p_${c}_${pad}"
        rm -rf "$tmp" && mkdir -p "$tmp/b" "$tmp/h"
        run_locked "pair_compile_${c}_p${pad}" 180 "$WFB" --cpu 2 -C "$RAD_BUILD" --reps 19 --repeat 2 \
            --raw "$OUT/ab/pair_compile/${c}_p${pad}.raw" --pair -- \
            base "$CB" -c -w "${RAD_FLAGS[@]}" "$src_rel" -o "$tmp/b/o.o" ::: \
            head "$CH" -c -w "${RAD_FLAGS[@]}" "$src_rel" -o "$tmp/h/o.o" \
            > "$OUT/ab/pair_compile/${c}_p${pad}.txt"
        rm -rf "$tmp"
    done

    for sc in sqlite3 shell; do
        tmp="/dev/shm/wf5278_p_${sc}_${pad}"
        rm -rf "$tmp" && mkdir -p "$tmp/b" "$tmp/h"
        run_locked "pair_compile_${sc}_p${pad}" 180 "$WFB" --cpu 2 --reps 19 --repeat 2 \
            --raw "$OUT/ab/pair_compile/${sc}_p${pad}.raw" --pair -- \
            base "$CB" -c -w "${SQL_FLAGS[@]}" "$SQL_DIR/${sc}.c" -o "$tmp/b/o.o" ::: \
            head "$CH" -c -w "${SQL_FLAGS[@]}" "$SQL_DIR/${sc}.c" -o "$tmp/h/o.o" \
            > "$OUT/ab/pair_compile/${sc}_p${pad}.txt"
        rm -rf "$tmp"
    done

    tmp="/dev/shm/wf5278_p_lua33_${pad}"
    rm -rf "$tmp" && mkdir -p "$tmp"
    run_locked "pair_compile_lua33_p${pad}" 180 "$WFB" --cpu 2 -C "$tmp" --reps 19 --repeat 2 \
        --raw "$OUT/ab/pair_compile/lua33_p${pad}.raw" --pair -- \
        base "$CB" -c -w "${LUA_FLAGS[@]}" "${LUA_FILES[@]}" ::: \
        head "$CH" -c -w "${LUA_FLAGS[@]}" "${LUA_FILES[@]}" \
        > "$OUT/ab/pair_compile/lua33_p${pad}.txt"
    rm -rf "$tmp"

    tmp="/dev/shm/wf5278_p_musl1336_${pad}"
    rm -rf "$tmp" && mkdir -p "$tmp"
    run_locked "pair_compile_musl1336_p${pad}" 180 "$WFB" --cpu 2 -C "$tmp" --reps 19 --repeat 2 \
        --raw "$OUT/ab/pair_compile/musl1336_p${pad}.raw" --pair -- \
        base "$CB" "${MUSL_FLAGS[@]}" "${MUSL_FILES[@]}" ::: \
        head "$CH" "${MUSL_FLAGS[@]}" "${MUSL_FILES[@]}" \
        > "$OUT/ab/pair_compile/musl1336_p${pad}.txt"
    rm -rf "$tmp"
done

# 4. Non-multiplexed --perf-stages 5 (base vs head)
for arm in base head; do
    WF="$BIN/${arm}/buster-wf"
    tmp="/dev/shm/wf5278_stg_${arm}"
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

# 5. Paired runtime benchmarks (SQLite speedtest1 --size 15 --memdb + Lua 5.4.8 5-script suite x400)
RTB="$WORK/bench_rt"
run_locked "build_runtime_benchmarks" 120 bash -euo pipefail -c '
    BIN="$1"; CL="$2"; SQL_DIR="$3"; SPEEDTEST_C="$4"; LUA_SRC="$5"; FIX="$6"; RTB="$7"; LUA_SCRIPTS="$8"
    ST_FLAGS=(-I"$SQL_DIR" -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION -DSQLITE_ENABLE_RTREE)
    LUA_FLAGS=(-std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX -I"$LUA_SRC")
    mapfile -t LF < "$FIX/lua33.list"
    rm -rf "$RTB" && mkdir -p "$RTB"/{base/lua,head/lua}
    for arm in base head; do
        CC="$BIN/${arm}/buster-wf-cc-p0"
        "$CC" -c -w "${ST_FLAGS[@]}" "$SQL_DIR/sqlite3.c" -o "$RTB/${arm}/sqlite3_st.o"
        "$CC" -c -w "${ST_FLAGS[@]}" "$SPEEDTEST_C" -o "$RTB/${arm}/speedtest1.o"
        "$CL" -no-pie "$RTB/${arm}/sqlite3_st.o" "$RTB/${arm}/speedtest1.o" -lm -ldl -lpthread -o "$RTB/${arm}/speedtest1"
        (cd "$RTB/${arm}/lua" && "$CC" -c -w "${LUA_FLAGS[@]}" "${LF[@]}")
        "$CL" -no-pie "$RTB/${arm}/lua"/*.o -lm -ldl -o "$RTB/${arm}/lua54"
    done
    cat > "$RTB/lua_suite_400.lua" <<EOF
for rep = 1, 400 do
  for _, name in ipairs({"arithmetic", "calls", "closures", "strings", "tables"}) do
    dofile("$LUA_SCRIPTS/" .. name .. ".lua")
  end
end
EOF
    for sc in arithmetic calls closures strings tables; do
        cat > "$RTB/lua_${sc}_400.lua" <<EOF
for rep = 1, 400 do
  dofile("$LUA_SCRIPTS/${sc}.lua")
end
EOF
    done
    "$RTB/base/speedtest1" --size 15 --memdb > "$RTB/st_base.out"
    "$RTB/head/speedtest1" --size 15 --memdb > "$RTB/st_head.out"
    diff -u <(grep -v "TOTAL" "$RTB/st_base.out" | sed "s/[0-9]\+\.[0-9]\+s//g") <(grep -v "TOTAL" "$RTB/st_head.out" | sed "s/[0-9]\+\.[0-9]\+s//g")
    "$RTB/base/lua54" "$RTB/lua_suite_400.lua" > "$RTB/lua_base.out"
    "$RTB/head/lua54" "$RTB/lua_suite_400.lua" > "$RTB/lua_head.out"
    cmp -s "$RTB/lua_base.out" "$RTB/lua_head.out"
    echo "RUNTIME_BENCH_PARITY_OK"
' _ "$BIN" "$CL" "$SQL_DIR" "$SPEEDTEST_C" "$LUA_SRC" "$FIX" "$RTB" "$LUA_SCRIPTS"

run_locked "pair_runtime_speedtest1" 180 "$WFB" --cpu 2 --reps 11 --repeat 2 \
    --raw "$OUT/ab/pair_runtime/speedtest1_s15.raw" --pair -- \
    base "$RTB/base/speedtest1" --size 15 --memdb ::: \
    head "$RTB/head/speedtest1" --size 15 --memdb \
    > "$OUT/ab/pair_runtime/speedtest1_s15.txt"

run_locked "pmc_runtime_speedtest1" 120 bash -euo pipefail -c '
    RTB="$1"; OUT="$2"
    ev="cycles:u,instructions:u,branches:u,branch-misses:u"
    for arm in base head; do
        taskset -c 2 perf stat -j -r 5 -e "$ev" -o "$OUT/ab/pmc_runtime/speedtest1_${arm}.json" \
            -- "$RTB/${arm}/speedtest1" --size 15 --memdb > /dev/null
    done
' _ "$RTB" "$OUT"

run_locked "pair_runtime_lua_suite" 180 "$WFB" --cpu 2 --reps 11 --repeat 2 \
    --raw "$OUT/ab/pair_runtime/lua_suite_400.raw" --pair -- \
    base "$RTB/base/lua54" "$RTB/lua_suite_400.lua" ::: \
    head "$RTB/head/lua54" "$RTB/lua_suite_400.lua" \
    > "$OUT/ab/pair_runtime/lua_suite_400.txt"

for sc in arithmetic calls closures strings tables; do
    run_locked "pair_runtime_lua_${sc}" 120 "$WFB" --cpu 2 --reps 11 --repeat 2 \
        --raw "$OUT/ab/pair_runtime/lua_${sc}_400.raw" --pair -- \
        base "$RTB/base/lua54" "$RTB/lua_${sc}_400.lua" ::: \
        head "$RTB/head/lua54" "$RTB/lua_${sc}_400.lua" \
        > "$OUT/ab/pair_runtime/lua_${sc}_400.txt"
done

run_locked "pmc_runtime_lua_suite" 120 bash -euo pipefail -c '
    RTB="$1"; OUT="$2"
    ev="cycles:u,instructions:u,branches:u,branch-misses:u"
    for arm in base head; do
        taskset -c 2 perf stat -j -r 5 -e "$ev" -o "$OUT/ab/pmc_runtime/lua_suite_${arm}.json" \
            -- "$RTB/${arm}/lua54" "$RTB/lua_suite_400.lua" > /dev/null
    done
' _ "$RTB" "$OUT"

rm -rf "$RTB" "$ROOT/ovf_sep"
echo "=== FINAL_5278_9700X_COMPLETE ==="
