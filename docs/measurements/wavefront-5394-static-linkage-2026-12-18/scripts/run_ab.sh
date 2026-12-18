#!/usr/bin/env bash
set -euo pipefail
export LC_ALL=C
export TZ=UTC

ROOT="$HOME/buster-fast-bench/5394-agy"
HOST_DIR="$HOME/buster-fast-bench"
CLANG="$HOME/.cache/buster/benchpress-clang/efdd1dbd089b99bfcfcde7b8eb1236163f2e88df5a981cca4f783ec9cb5e0378/bin/clang"
CORP="/var/lib/buster-9700x/corpora/preprocessor-391e729af658"
LUA_SRC="$HOME/buster-fast-bench/census-5321-5287/corpora/lua-5.4.8/src"
RAD_ROOT="$HOME/buster-fast-bench/census-5254-5282-5289/corpora/rad/raddebugger"
export EXCLUSIVE_OWNER="agy-5394"
export EXCLUSIVE_LINK="https://github.com/buster14a/buster/issues/5394"
unset BUSTER_9700X_HELD

mkdir -p "$ROOT/bin/pads" "$ROOT/results/ab/raw" "$ROOT/results/ab/nm" "$ROOT/results/ab/stages"
OUT="/dev/shm/p5394_ab_$$"
trap 'rm -rf "$OUT"' EXIT
mkdir -p "$OUT/base" "$OUT/head" "$OUT/base_lua" "$OUT/head_lua" "$OUT/base_musl" "$OUT/head_musl"

run_locked_ps() {
    local title="$1"
    shift
    EXCLUSIVE_TITLE="$title" "$HOST_DIR/exclusive.sh" timeout -k 5 240 bash -ec '
        test "$BUSTER_9700X_HELD" = 1
        printf "[pre] cpu2 sibling10=%s utc=%s load=%s\n" \
            "$(cat /sys/devices/system/cpu/cpu10/online)" \
            "$(date -u +%T)" \
            "$(cut -d" " -f1-3 /proc/loadavg)" >&2
        ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -n 6 >&2
        "$@"
        rc=$?
        printf "[post] utc=%s load=%s rc=%d\n" \
            "$(date -u +%T)" \
            "$(cut -d" " -f1-3 /proc/loadavg)" "$rc" >&2
        ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -n 6 >&2
        exit "$rc"
    ' -- "$@"
}

# 1. Build 3 placements (WF_PAD_BYTES={0,1040,2096}) for base and head and save nm of hot symbols
for arm in base head; do
    run_locked_ps "Build 3-placement buster-wf-cc ($arm, #5394)" bash -ec '
        clang="$1"; repo="$2"; outdir="$3"; nmdir="$4"; arm="$5"
        "$clang" -O3 -march=znver5 -fno-strict-aliasing -Wall -Wextra -Werror -I"$repo/src" \
            -c "$repo/tools/wavefront/wf_cc.c" -o "$outdir/wf_cc_${arm}.o"
        for pad in 0 1040 2096; do
            "$clang" -O2 -c -DWF_PAD_BYTES="$pad" "$repo/tools/wavefront/wf_pad.c" -o "$outdir/pad_${pad}.o"
            "$clang" -static -Wl,--wrap=__register_frame_info -Wl,--wrap=__deregister_frame_info \
                -Wl,-e,wf_cc_start "$outdir/pad_${pad}.o" "$outdir/wf_cc_${arm}.o" \
                -o "$outdir/buster-wf-cc-${arm}-p${pad}"
            nm -n "$outdir/buster-wf-cc-${arm}-p${pad}" | grep -E " (wf_lower_tile|wf_lower_function|wf_lex_tile|wf_pp_tile|wf_intern_tile|wf_try_defer_inline|wf_flush_queued|wf_finish_func|wf_cc_start|wf_pad)" > "$nmdir/${arm}_p${pad}.nm" || true
        done
    ' -- "$CLANG" "$ROOT/$arm" "$ROOT/bin/pads" "$ROOT/results/ab/nm" "$arm"
done

# Collect file lists & byte totals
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

RAD_FLAGS=(-O0 -mcx16 -DBUILD_DEBUG=1 -D_GNU_SOURCE -D_USE_MATH_DEFINES
    -Dstrdup=_strdup -Dgnu_printf=printf -DLNX_WM_ICON=1 '-DBUILD_GIT_HASH="5b0d5f6"'
    -DBUILD_GIT_HASH_FULL=5b0d5f67a46af5fffa52322e95a116dabf393103
    -nostdinc -I../src -I../local -I../../headers/gui/freetype2 -I../../headers/gui/libpng16
    -isystem ../../headers/gui -isystem ../../headers/clang -isystem ../../headers/system)

WFB="$ROOT/bin/wf_bench"
REPS=15
PERFREPS=5

# 2. 3-placement paired cold A/B across all 7 corpora
for pad in 0 1040 2096; do
    B="$ROOT/bin/pads/buster-wf-cc-base-p${pad}"
    H="$ROOT/bin/pads/buster-wf-cc-head-p${pad}"

    for corp_name in radbin lnk raddbg sqlite3 shell lua33 musl1336; do
        rawf="$ROOT/results/ab/raw/${corp_name}_p${pad}.raw"
        logf="$ROOT/results/ab/raw/${corp_name}_p${pad}.log"
        case "$corp_name" in
            sqlite3|shell)
                bytes=$(stat -c%s "$CORP/sqlite/${corp_name}.c")
                run_locked_ps "A/B $corp_name pad=$pad (#5394)" \
                    "$WFB" --cpu 2 --reps "$REPS" --perf-reps "$PERFREPS" --bytes "$bytes" --raw "$rawf" --pair -- \
                    base "$B" -c -w "-I$CORP/sqlite" "$CORP/sqlite/${corp_name}.c" -o "$OUT/base/${corp_name}.o" ::: \
                    head "$H" -c -w "-I$CORP/sqlite" "$CORP/sqlite/${corp_name}.c" -o "$OUT/head/${corp_name}.o" \
                    2>&1 | tee "$logf"
                ;;
            radbin|lnk|raddbg)
                case "$corp_name" in
                    lnk) unit=linker/lnk ;;
                    *) unit="${corp_name}/${corp_name}_main" ;;
                esac
                run_locked_ps "A/B $corp_name pad=$pad (#5394)" bash -ec '
                    cd "$1"; shift; exec "$@"
                ' -- "$RAD_ROOT/build" \
                    "$WFB" --cpu 2 --reps "$REPS" --perf-reps "$PERFREPS" --raw "$rawf" --pair -- \
                    base "$B" -c -w "${RAD_FLAGS[@]}" "../src/$unit.c" -o "$OUT/base/${corp_name}.o" ::: \
                    head "$H" -c -w "${RAD_FLAGS[@]}" "../src/$unit.c" -o "$OUT/head/${corp_name}.o" \
                    2>&1 | tee "$logf"
                ;;
            lua33)
                bytes=$(stat -c%s "${LUA_FILES[@]}" | awk '{s+=$1} END{print s}')
                run_locked_ps "A/B lua33 pad=$pad (#5394)" bash -ec '
                    cd "$1"; shift; exec "$@"
                ' -- "$OUT/base_lua" \
                    "$WFB" --cpu 2 --reps "$REPS" --perf-reps "$PERFREPS" --bytes "$bytes" --raw "$rawf" --pair -- \
                    base "$B" -c -w "${LUA_FLAGS[@]}" "${LUA_FILES[@]}" ::: \
                    head "$H" -c -w "${LUA_FLAGS[@]}" "${LUA_FILES[@]}" \
                    2>&1 | tee "$logf"
                ;;
            musl1336)
                bytes=$(stat -c%s "${MUSL_FILES[@]}" | awk '{s+=$1} END{print s}')
                run_locked_ps "A/B musl1336 pad=$pad (#5394)" bash -ec '
                    cd "$1"; shift; exec "$@"
                ' -- "$OUT/base_musl" \
                    "$WFB" --cpu 2 --reps "$REPS" --perf-reps "$PERFREPS" --bytes "$bytes" --raw "$rawf" --pair -- \
                    base "$B" -c -w "${MUSL_FLAGS[@]}" "${MUSL_FILES[@]}" ::: \
                    head "$H" -c -w "${MUSL_FLAGS[@]}" "${MUSL_FILES[@]}" \
                    2>&1 | tee "$logf"
                ;;
        esac
    done
done

# 3. Warm per-stage hardware counters (--perf-stages 5) on single-TU corpora (base vs head)
for arm in base head; do
    WFD="$ROOT/bin/buster-wf-$arm"
    for corp_name in radbin lnk raddbg sqlite3 shell; do
        stf="$ROOT/results/ab/stages/${corp_name}_${arm}.txt"
        case "$corp_name" in
            sqlite3|shell)
                run_locked_ps "perf-stages $corp_name $arm (#5394)" \
                    taskset -c 2 "$WFD" --perf-stages 5 "$CORP/sqlite/${corp_name}.c" "$OUT/${arm}/${corp_name}_st.o" "-I$CORP/sqlite" \
                    2>&1 | tee "$stf"
                ;;
            radbin|lnk|raddbg)
                case "$corp_name" in
                    lnk) unit=linker/lnk ;;
                    *) unit="${corp_name}/${corp_name}_main" ;;
                esac
                run_locked_ps "perf-stages $corp_name $arm (#5394)" bash -ec '
                    cd "$1"; shift; exec taskset -c 2 "$@"
                ' -- "$RAD_ROOT/build" \
                    "$WFD" --perf-stages 5 "../src/$unit.c" "$OUT/${arm}/${corp_name}_st.o" "${RAD_FLAGS[@]}" \
                    2>&1 | tee "$stf"
                ;;
        esac
    done
done

echo "ALL_9700X_AB_COMPLETE"
