#!/usr/bin/env bash
set -euo pipefail
export LC_ALL=C

ROOT="$HOME/buster-fast-bench/5300-agy"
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

export EXCLUSIVE_OWNER="agy-5300"
export EXCLUSIVE_LINK="https://github.com/buster14a/buster/issues/5300"

mkdir -p "$BIN"/{base,head,obs,arm1} "$LOCKS" \
         "$WORK"/{obj_base,obj_head,obj_arm1,obj_obs,rsp,exe_base,exe_head,rt,bench_rt} \
         "$OUT"/{parity,nm,census,arm_cmp,ab/{pair_compile,stages,pair_runtime,pmc_runtime}}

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
    EXCLUSIVE_TITLE="Wavefront #5300: $tag" "$LOCK" timeout -k 5 "$tsec" "$cmd_script" \
        2> >(tee "${log_base}.exclusive.stderr" >&2)
    echo "[$(date -u +%H:%M:%S)] DONE: $tag"
}

# 0. Provenance
{
    echo "date_utc=$(date -u +%FT%TZ)"
    echo "host=$(uname -n)"
    echo "kernel=$(uname -r)"
    echo "clang=$("$CL" --version | head -n 1)"
    echo "base_sha=$(git -C "$BASE" rev-parse HEAD)"
    echo "head_sha=$(git -C "$HEAD" rev-parse HEAD)"
    echo "head_tree=$(git -C "$HEAD" rev-parse HEAD^{tree})"
    echo "cpu10_online=$(cat /sys/devices/system/cpu/cpu10/online 2>/dev/null || echo ?)"
    echo "cpu2_governor=$(cat /sys/devices/system/cpu/cpu2/cpufreq/scaling_governor 2>/dev/null || echo ?)"
    lscpu | grep -E "Model name|CPU\(s\):|Thread|Core|MHz" || true
    echo "thp_enabled=$(cat /sys/kernel/mm/transparent_hugepage/enabled)"
    echo "thp_defrag=$(cat /sys/kernel/mm/transparent_hugepage/defrag)"
} > "$OUT/host_env.txt"

# 1. Generate passive observer trees (base_cnt, arm1_mono_cnt, head_cnt) + uninstrumented arm1_mono tree
python3 "$ROOT/make_5300_observer.py" "$ROOT"
rm -rf "$ROOT/arm1_src"
cp -a "$HEAD" "$ROOT/arm1_src"
python3 -c '
p = "'"$ROOT"'/arm1_src/src/buster/compiler/c_wavefront_lower.c"
s = open(p).read()
old = "        eng->fn_next_callee = (eng->fn_pad0 & 2u) == 0u ? undo[mark].prev_next_callee : eng->fn_next_callee;"
assert old in s
open(p, "w").write(s.replace(old, "        /* arm1_mono: no block-exit reuse */", 1))
'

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
                | grep -E " (wf_text_pad|wf_parse_fast_type_warm|wf_lower_local_decl_loop_cold|wf_stmt_local_decl_warm|wf_lower_function|wf_lower_function_body_fast|wf_flush_mops_cold|wf_encode_flush|wf_compile_memory)\$" \
                > "$OUT/nm/${arm}_p${pad}.txt" || true
        done
        "$CL" -O3 -g -march=znver5 -fno-strict-aliasing -Wall -Wextra -Werror -I"$sdir/src" \
            "$sdir/tools/wavefront/wf_driver.c" -o "$odir/buster-wf" -lm
    done
    # Arm 1 (monotonic) uninstrumented p0 binary for Arm 1 vs Arm 2 comparison
    "$CL" -O3 -march=znver5 -fno-strict-aliasing -Wall -Wextra -Werror -I"$ROOT/arm1_src/src" \
        -c "$ROOT/arm1_src/tools/wavefront/wf_cc.c" -o "$BIN/arm1/wf_cc.o"
    "$CL" -O2 -c -DWF_PAD_BYTES=0 "$ROOT/arm1_src/tools/wavefront/wf_pad.c" -o "$BIN/arm1/pad_0.o"
    "$CL" -static -Wl,--wrap=__register_frame_info -Wl,--wrap=__deregister_frame_info -Wl,-e,wf_cc_start \
        "$BIN/arm1/pad_0.o" "$BIN/arm1/wf_cc.o" -o "$BIN/arm1/buster-wf-cc-p0"
    # Passive observers
    for obs in base_cnt arm1_mono_cnt head_cnt; do
        sdir="$ROOT/obs_trees/$obs"
        "$CL" -O3 -march=znver5 -fno-strict-aliasing -Wall -Wextra -Werror -I"$sdir/src" \
            "$sdir/tools/wavefront/wf_cc.c" -o "$BIN/obs/cc_${obs}"
    done
    sha256sum "$BIN"/base/buster-wf-cc-p* "$BIN"/head/buster-wf-cc-p* "$BIN"/arm1/buster-wf-cc-p0 \
              "$BIN/base/buster-wf" "$BIN/head/buster-wf" "$BIN/buster-ld" > "$OUT/bin_sha256.txt"
' _ "$CL" "$BASE" "$HEAD" "$BIN" "$OUT" "$ROOT"

# 2. Full parity + .text/dead-save census (base, arm1, head) + passive register-home decomposition
run_locked "parity_and_census_5300" 300 bash -euo pipefail -c '
    BIN="$1"; WORK="$2"; OUT="$3"; SQL_DIR="$4"; LUA_SRC="$5"; MUSL_LIST="$6"; CTEST_DIR="$7"; RAD_BUILD="$8"; FIX="$9"; CL="${10}"; ROOT="${11}"; LUA_SCRIPTS="${12}"
    CC_B="$BIN/base/buster-wf-cc-p0"
    CC_1="$BIN/arm1/buster-wf-cc-p0"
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

    for arm in base arm1 head; do
        rm -rf "$WORK/obj_${arm}"
        mkdir -p "$WORK/obj_${arm}"/{lua,musl,ctest}
    done
    for arm in base head; do
        rm -rf "$WORK/exe_${arm}"
        mkdir -p "$WORK/exe_${arm}"/{bld,bfd,lld,ctest}
    done

    mapfile -t LF < "$FIX/lua33.list"
    mapfile -t MF < "$MUSL_LIST"
    mapfile -t CF < <(ls "$CTEST_DIR"/*.c | sort)

    for spec in "base:$CC_B" "arm1:$CC_1" "head:$CC_H"; do
        IFS=: read -r arm CC <<< "$spec"
        "$CC" -c -w "${SQL_FLAGS[@]}" "$SQL_DIR/sqlite3.c" -o "$WORK/obj_${arm}/sqlite3.o"
        "$CC" -c -w "${SQL_FLAGS[@]}" "$SQL_DIR/shell.c" -o "$WORK/obj_${arm}/shell.o"
        (cd "$WORK/obj_${arm}/lua" && "$CC" -c -w "${LUA_FLAGS[@]}" "${LF[@]}")
        for rspec in "radbin:../src/radbin/radbin_main.c" "lnk:../src/linker/lnk.c" "raddbg:../src/raddbg/raddbg_main.c"; do
            IFS=: read -r name src <<< "$rspec"
            (cd "$RAD_BUILD" && "$CC" -c -w "${RAD_FLAGS[@]}" "$src" -o "$WORK/obj_${arm}/${name}.o")
        done
        (cd "$WORK/obj_${arm}/musl" && "$CC" "${MUSL_FLAGS[@]}" "${MF[@]}")
        (cd "$WORK/obj_${arm}/ctest" && "$CC" -c -w -I"$CTEST_DIR" "${CF[@]}")
        find "$WORK/obj_${arm}/lua" -name "*.o" | sort > "$WORK/lua_${arm}.list"
        find "$WORK/obj_${arm}/musl" -name "*.o" | sort > "$WORK/musl_${arm}.list"
        find "$WORK/obj_${arm}/ctest" -name "*.o" | sort > "$WORK/ctest_${arm}.list"
    done

    CENS="$ROOT/dead_save_census.py"
    {
        python3 "$CENS" --header --label sqlite3_base "$WORK/obj_base/sqlite3.o"
        python3 "$CENS" --label sqlite3_arm1 "$WORK/obj_arm1/sqlite3.o"
        python3 "$CENS" --label sqlite3_head "$WORK/obj_head/sqlite3.o"
        python3 "$CENS" --label shell_base "$WORK/obj_base/shell.o"
        python3 "$CENS" --label shell_arm1 "$WORK/obj_arm1/shell.o"
        python3 "$CENS" --label shell_head "$WORK/obj_head/shell.o"
        python3 "$CENS" --label lua33_base --list "$WORK/lua_base.list"
        python3 "$CENS" --label lua33_arm1 --list "$WORK/lua_arm1.list"
        python3 "$CENS" --label lua33_head --list "$WORK/lua_head.list"
        python3 "$CENS" --label musl1336_base --list "$WORK/musl_base.list"
        python3 "$CENS" --label musl1336_arm1 --list "$WORK/musl_arm1.list"
        python3 "$CENS" --label musl1336_head --list "$WORK/musl_head.list"
        python3 "$CENS" --label radbin_base "$WORK/obj_base/radbin.o"
        python3 "$CENS" --label radbin_arm1 "$WORK/obj_arm1/radbin.o"
        python3 "$CENS" --label radbin_head "$WORK/obj_head/radbin.o"
        python3 "$CENS" --label lnk_base "$WORK/obj_base/lnk.o"
        python3 "$CENS" --label lnk_arm1 "$WORK/obj_arm1/lnk.o"
        python3 "$CENS" --label lnk_head "$WORK/obj_head/lnk.o"
        python3 "$CENS" --label raddbg_base "$WORK/obj_base/raddbg.o"
        python3 "$CENS" --label raddbg_arm1 "$WORK/obj_arm1/raddbg.o"
        python3 "$CENS" --label raddbg_head "$WORK/obj_head/raddbg.o"
        python3 "$CENS" --label ctest220_base --list "$WORK/ctest_base.list"
        python3 "$CENS" --label ctest220_arm1 --list "$WORK/ctest_arm1.list"
        python3 "$CENS" --label ctest220_head --list "$WORK/ctest_head.list"
    } > "$OUT/parity/dead_save_census.tsv"
    cat "$OUT/parity/dead_save_census.tsv"

    # Passive register-home census across all 7 corpora + EXACT .o identity verification
    rm -rf "$WORK/obj_obs"
    mkdir -p "$WORK/obj_obs"/{base_cnt,arm1_mono_cnt,head_cnt}/{lua,musl}
    {
        echo -e "corpus\tarm\ttext_bytes\tfns\treg_top\treg_nested\treg_for\treg_warm\treg_cold\tstack_vol\tstack_other\treuse_pops\tsaved_used\tpassive_o_match"
        for spec in "base_cnt:base" "arm1_mono_cnt:arm1" "head_cnt:head"; do
            IFS=: read -r obs ref_arm <<< "$spec"
            OCC="$BIN/obs/cc_${obs}"
            OD="$WORK/obj_obs/$obs"

            for sc in sqlite3 shell; do
                line=$("$OCC" -c -w "${SQL_FLAGS[@]}" "$SQL_DIR/${sc}.c" -o "$OD/${sc}.o" 2>&1 | grep "^WF_OBS ")
                tb=$(readelf -SW "$OD/${sc}.o" | awk "/ \.text /{print strtonum(\"0x\"\$6)}")
                cmp -s "$OD/${sc}.o" "$WORK/obj_${ref_arm}/${sc}.o" && pm="EXACT" || pm="DIFF"
                echo "$line" | awk -v c="$sc" -v a="$obs" -v tb="$tb" -v pm="$pm" "{for(i=2;i<=NF;i++){split(\$i,kv,\"=\");m[kv[1]]=kv[2]} printf \"%s\\t%s\\t%s\\t%s\\t%s\\t%s\\t%s\\t%s\\t%s\\t%s\\t%s\\t%s\\t%s\\t%s\\n\",c,a,tb,m[\"fns\"],m[\"reg_top\"],m[\"reg_nested\"],m[\"reg_for\"],m[\"reg_warm\"],m[\"reg_cold\"],m[\"stack_vol\"],m[\"stack_other\"],m[\"reuse_pops\"],m[\"saved_used\"],pm}"
            done

            line=$( (cd "$OD/lua" && "$OCC" -c -w "${LUA_FLAGS[@]}" "${LF[@]}") 2>&1 | grep "^WF_OBS ")
            tb=$(readelf -SW "$OD"/lua/*.o | awk "/ \.text /{s+=strtonum(\"0x\"\$6)} END{print s}")
            ok=1
            for o in "$OD"/lua/*.o; do cmp -s "$o" "$WORK/obj_${ref_arm}/lua/$(basename "$o")" || ok=0; done
            [ "$ok" = "1" ] && pm="EXACT" || pm="DIFF"
            echo "$line" | awk -v c="lua33" -v a="$obs" -v tb="$tb" -v pm="$pm" "{for(i=2;i<=NF;i++){split(\$i,kv,\"=\");m[kv[1]]=kv[2]} printf \"%s\\t%s\\t%s\\t%s\\t%s\\t%s\\t%s\\t%s\\t%s\\t%s\\t%s\\t%s\\t%s\\t%s\\n\",c,a,tb,m[\"fns\"],m[\"reg_top\"],m[\"reg_nested\"],m[\"reg_for\"],m[\"reg_warm\"],m[\"reg_cold\"],m[\"stack_vol\"],m[\"stack_other\"],m[\"reuse_pops\"],m[\"saved_used\"],pm}"

            line=$( (cd "$OD/musl" && "$OCC" "${MUSL_FLAGS[@]}" "${MF[@]}") 2>&1 | grep "^WF_OBS ")
            tb=$(readelf -SW "$OD"/musl/*.o | awk "/ \.text /{s+=strtonum(\"0x\"\$6)} END{print s}")
            ok=1
            for o in "$OD"/musl/*.o; do cmp -s "$o" "$WORK/obj_${ref_arm}/musl/$(basename "$o")" || ok=0; done
            [ "$ok" = "1" ] && pm="EXACT" || pm="DIFF"
            echo "$line" | awk -v c="musl1336" -v a="$obs" -v tb="$tb" -v pm="$pm" "{for(i=2;i<=NF;i++){split(\$i,kv,\"=\");m[kv[1]]=kv[2]} printf \"%s\\t%s\\t%s\\t%s\\t%s\\t%s\\t%s\\t%s\\t%s\\t%s\\t%s\\t%s\\t%s\\t%s\\n\",c,a,tb,m[\"fns\"],m[\"reg_top\"],m[\"reg_nested\"],m[\"reg_for\"],m[\"reg_warm\"],m[\"reg_cold\"],m[\"stack_vol\"],m[\"stack_other\"],m[\"reuse_pops\"],m[\"saved_used\"],pm}"

            for rspec in "radbin:../src/radbin/radbin_main.c" "lnk:../src/linker/lnk.c" "raddbg:../src/raddbg/raddbg_main.c"; do
                IFS=: read -r name src <<< "$rspec"
                line=$( (cd "$RAD_BUILD" && "$OCC" -c -w "${RAD_FLAGS[@]}" "$src" -o "$OD/${name}.o") 2>&1 | grep "^WF_OBS ")
                tb=$(readelf -SW "$OD/${name}.o" | awk "/ \.text /{print strtonum(\"0x\"\$6)}")
                if [ "$name" = "lnk" ]; then
                    objcopy -O binary -j .text "$OD/${name}.o" "$OD/${name}.text"
                    objcopy -O binary -j .text "$WORK/obj_${ref_arm}/${name}.o" "$OD/${name}.ref.text"
                    cmp -s "$OD/${name}.text" "$OD/${name}.ref.text" && pm="EXACT_TEXT" || pm="DIFF"
                else
                    cmp -s "$OD/${name}.o" "$WORK/obj_${ref_arm}/${name}.o" && pm="EXACT" || pm="DIFF"
                fi
                echo "$line" | awk -v c="$name" -v a="$obs" -v tb="$tb" -v pm="$pm" "{for(i=2;i<=NF;i++){split(\$i,kv,\"=\");m[kv[1]]=kv[2]} printf \"%s\\t%s\\t%s\\t%s\\t%s\\t%s\\t%s\\t%s\\t%s\\t%s\\t%s\\t%s\\t%s\\t%s\\n\",c,a,tb,m[\"fns\"],m[\"reg_top\"],m[\"reg_nested\"],m[\"reg_for\"],m[\"reg_warm\"],m[\"reg_cold\"],m[\"stack_vol\"],m[\"stack_other\"],m[\"reuse_pops\"],m[\"saved_used\"],pm}"
            done
        done
    } > "$OUT/census/register_home_decomposition.tsv"
    cat "$OUT/census/register_home_decomposition.tsv"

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
    # Keep radbin executables for optional runtime check, clean rest
    mkdir -p "$WORK/bench_rt"/{base,arm1,head}
    cp -f "$WORK/exe_base/bfd/radbin" "$WORK/bench_rt/base/radbin"
    cp -f "$WORK/exe_head/bfd/radbin" "$WORK/bench_rt/head/radbin"
    "$CL" -no-pie -Wl,--start-group "$WORK/obj_arm1/radbin.o" "${B3[@]}" "${BLIBS[@]}" -o "$WORK/bench_rt/arm1/radbin"
    rm -rf "$WORK/obj_obs" "$WORK/rt" "$WORK/exe_base" "$WORK/exe_head" "$WORK/obj_base" "$WORK/obj_arm1" "$WORK/obj_head" "$WORK/rsp"
' _ "$BIN" "$WORK" "$OUT" "$SQL_DIR" "$LUA_SRC" "$MUSL_LIST" "$CTEST_DIR" "$RAD_BUILD" "$FIX" "$CL" "$ROOT" "$LUA_SCRIPTS"

# 3. Build runtime benchmarks for base, arm1, and head (speedtest1 + lua54) + quick Arm 1 vs Arm 2 runtime check
RTB="$WORK/bench_rt"
run_locked "build_runtime_benchmarks" 120 bash -euo pipefail -c '
    BIN="$1"; CL="$2"; SQL_DIR="$3"; SPEEDTEST_C="$4"; LUA_SRC="$5"; FIX="$6"; RTB="$7"; LUA_SCRIPTS="$8"
    ST_FLAGS=(-I"$SQL_DIR" -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION -DSQLITE_ENABLE_RTREE)
    LUA_FLAGS=(-std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX -I"$LUA_SRC")
    mapfile -t LF < "$FIX/lua33.list"
    mkdir -p "$RTB"/{base/lua,arm1/lua,head/lua}
    for arm in base arm1 head; do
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
    "$RTB/arm1/speedtest1" --size 15 --memdb > "$RTB/st_arm1.out"
    "$RTB/head/speedtest1" --size 15 --memdb > "$RTB/st_head.out"
    diff -u <(grep -v "TOTAL" "$RTB/st_base.out" | sed "s/[0-9]\+\.[0-9]\+s//g") <(grep -v "TOTAL" "$RTB/st_arm1.out" | sed "s/[0-9]\+\.[0-9]\+s//g")
    diff -u <(grep -v "TOTAL" "$RTB/st_base.out" | sed "s/[0-9]\+\.[0-9]\+s//g") <(grep -v "TOTAL" "$RTB/st_head.out" | sed "s/[0-9]\+\.[0-9]\+s//g")
    "$RTB/base/lua54" "$RTB/lua_suite_400.lua" > "$RTB/lua_base.out"
    "$RTB/arm1/lua54" "$RTB/lua_suite_400.lua" > "$RTB/lua_arm1.out"
    "$RTB/head/lua54" "$RTB/lua_suite_400.lua" > "$RTB/lua_head.out"
    cmp -s "$RTB/lua_base.out" "$RTB/lua_arm1.out"
    cmp -s "$RTB/lua_base.out" "$RTB/lua_head.out"
    echo "RUNTIME_BENCH_PARITY_OK"
' _ "$BIN" "$CL" "$SQL_DIR" "$SPEEDTEST_C" "$LUA_SRC" "$FIX" "$RTB" "$LUA_SCRIPTS"

WFB="$BIN/wf_bench"
run_locked "arm_cmp_speedtest1" 120 "$WFB" --cpu 2 --reps 9 --repeat 2 \
    --raw "$OUT/arm_cmp/speedtest1_arm1_vs_head.raw" --pair -- \
    arm1 "$RTB/arm1/speedtest1" --size 15 --memdb ::: \
    head "$RTB/head/speedtest1" --size 15 --memdb \
    > "$OUT/arm_cmp/speedtest1_arm1_vs_head.txt"

run_locked "arm_cmp_lua_suite" 120 "$WFB" --cpu 2 --reps 9 --repeat 2 \
    --raw "$OUT/arm_cmp/lua_suite_arm1_vs_head.raw" --pair -- \
    arm1 "$RTB/arm1/lua54" "$RTB/lua_suite_400.lua" ::: \
    head "$RTB/head/lua54" "$RTB/lua_suite_400.lua" \
    > "$OUT/arm_cmp/lua_suite_arm1_vs_head.txt"

rm -rf "$ROOT/obs_trees" "$ROOT/arm1_src"
echo "=== CENSUS_PARITY_AND_ARM_CMP_DONE ==="
cat "$OUT/arm_cmp/speedtest1_arm1_vs_head.txt"
cat "$OUT/arm_cmp/lua_suite_arm1_vs_head.txt"
