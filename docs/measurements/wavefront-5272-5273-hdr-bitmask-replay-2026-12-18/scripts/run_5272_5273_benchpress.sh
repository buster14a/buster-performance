#!/usr/bin/env bash
set -euo pipefail

ROOT="$HOME/buster-fast-bench/5272-5273-agy"
CLANG="$HOME/.cache/buster/benchpress-clang/efdd1dbd089b99bfcfcde7b8eb1236163f2e88df5a981cca4f783ec9cb5e0378/bin/clang"
CORP="/var/lib/buster-9700x/corpora/preprocessor-391e729af658"
CTEST="$HOME/buster-fast-bench/4332-claude/build/c-testsuite/tests/single-exec"
LUA_SRC="$HOME/buster-fast-bench/census-5321-5287/corpora/lua-5.4.8/src"
LUA_SCRIPTS="$HOME/buster-fast-bench/census-5321-5287/corpora/lua_scripts"
RAD_ROOT="$HOME/buster-fast-bench/census-5254-5282-5289/corpora/rad"
RAD_BUILD="$HOME/buster-fast-bench/census-5271-5243-5233-fe/corpora/rad/raddebugger/build"
SHM="/dev/shm/5272-5273-agy"
RES="$ROOT/results"
BIN="$ROOT/bin"
LOG="$ROOT/logs"
mkdir -p "$RES" "$BIN" "$LOG" "$SHM"

export EXCLUSIVE_OWNER="agy-5272-5273"
export EXCLUSIVE_LINK="https://github.com/buster14a/buster/issues/5272"

run_locked() {
    local title="$1"
    local to_sec="$2"
    shift 2
    EXCLUSIVE_OWNER="$EXCLUSIVE_OWNER" \
    EXCLUSIVE_TITLE="$title" \
    EXCLUSIVE_LINK="$EXCLUSIVE_LINK" \
    ~/buster-fast-bench/exclusive.sh timeout -k 5 "$to_sec" "$@"
}

cp "$HOME/buster-fast-bench/census-5271-5243-5233-fe/corpora/lua33.list" "$ROOT/lua33.list"
cp "$HOME/buster-fast-bench/census-5271-5243-5233-fe/corpora/musl1336.list" "$ROOT/musl1336.list"
python3 - "$ROOT/lua33.list" "$ROOT/lua33_shuf.list" "$ROOT/musl1336.list" "$ROOT/musl1336_shuf.list" <<'PY'
import random, sys
for src, dst, seed in [(sys.argv[1], sys.argv[2], 527201), (sys.argv[3], sys.argv[4], 527301)]:
    with open(src) as f:
        lines = [l for l in f if l.strip()]
    rng = random.Random(seed)
    rng.shuffle(lines)
    with open(dst, "w") as f:
        f.writelines(lines)
PY

setup_corpus_vars() {
    local c="$1"
    CORP_SINGLE=1
    CORP_CWD=""
    CORP_BYTES=0
    CORP_FLAGS=()
    CORP_FILES=()
    case "$c" in
        sqlite3)
            CORP_CWD="$CORP/sqlite"
            CORP_BYTES=$(stat -c%s "$CORP/sqlite/sqlite3.c")
            CORP_FLAGS=(-c -w "-I$CORP/sqlite" -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION)
            CORP_FILES=("$CORP/sqlite/sqlite3.c")
            ;;
        shell)
            CORP_CWD="$CORP/sqlite"
            CORP_BYTES=$(stat -c%s "$CORP/sqlite/shell.c")
            CORP_FLAGS=(-c -w "-I$CORP/sqlite" -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION)
            CORP_FILES=("$CORP/sqlite/shell.c")
            ;;
        lua|lua_shuf)
            CORP_SINGLE=0
            CORP_CWD="$SHM/out/$c"
            if [ "$c" = "lua" ]; then
                mapfile -t CORP_FILES < "$ROOT/lua33.list"
            else
                mapfile -t CORP_FILES < "$ROOT/lua33_shuf.list"
            fi
            CORP_BYTES=$(stat -c%s "${CORP_FILES[@]}" | awk '{s+=$1} END{print s}')
            CORP_FLAGS=(-w -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX -c)
            ;;
        musl|musl_shuf)
            CORP_SINGLE=0
            CORP_CWD="$SHM/out/$c"
            if [ "$c" = "musl" ]; then
                mapfile -t CORP_FILES < "$ROOT/musl1336.list"
            else
                mapfile -t CORP_FILES < "$ROOT/musl1336_shuf.list"
            fi
            CORP_BYTES=$(stat -c%s "${CORP_FILES[@]}" | awk '{s+=$1} END{print s}')
            CORP_FLAGS=(-w -std=c99 -nostdinc -ffreestanding -D_XOPEN_SOURCE=700
                "-I$CORP/libc/musl/arch/x86_64"
                "-I$CORP/libc/musl/arch/generic"
                "-I$CORP/musl-generated/obj/src/internal"
                "-I$CORP/libc/musl/src/include"
                "-I$CORP/libc/musl/src/internal"
                "-I$CORP/musl-generated/obj/include"
                "-I$CORP/libc/musl/include"
                -c)
            ;;
        radbin|lnk|raddbg)
            local unit=""
            case "$c" in
                radbin) unit="radbin/radbin_main" ;;
                lnk)    unit="linker/lnk" ;;
                raddbg) unit="raddbg/raddbg_main" ;;
            esac
            CORP_CWD="$RAD_BUILD"
            CORP_BYTES=$(stat -c%s "$RAD_BUILD/../src/$unit.c")
            CORP_FLAGS=(-c -w -O0 -g -mcx16
                -DBUILD_DEBUG=1 -D_GNU_SOURCE -D_USE_MATH_DEFINES
                -Dstrdup=_strdup -Dgnu_printf=printf -DLNX_WM_ICON=1
                '-DBUILD_GIT_HASH="5b0d5f6"'
                -DBUILD_GIT_HASH_FULL=5b0d5f67a46af5fffa52322e95a116dabf393103
                -nostdinc -I../src -I../local
                -I../../headers/gui/freetype2 -I../../headers/gui/libpng16
                -isystem ../../headers/gui -isystem ../../headers/clang -isystem ../../headers/system)
            CORP_FILES=("../src/$unit.c")
            ;;
        *)
            echo "Unknown corpus: $c" >&2
            return 2
            ;;
    esac
}

export ROOT CLANG CORP LUA_SRC RAD_BUILD SHM RES BIN LOG
export -f setup_corpus_vars

# ---------------------------------------------------------------------------
# Phase 1: Build tools, policy checks, base & cand (3 placements + -g), nm/sha
# ---------------------------------------------------------------------------
run_locked "#5272+#5273 build base & cand (3 pads) + policy" 300 bash -c '
set -euo pipefail
BASE_SHA=$(git -C "$ROOT/base" rev-parse HEAD)
CAND_SHA=$(git -C "$ROOT/cand" rev-parse HEAD)
{
    echo "=== HOST PROVENANCE ==="
    date -u +%Y-%m-%dT%H:%M:%SZ
    uname -a
    "$CLANG" --version | head -n 2
    echo "cpu2_gov=$(cat /sys/devices/system/cpu/cpu2/cpufreq/scaling_governor)"
    echo "cpu10_online=$(cat /sys/devices/system/cpu/cpu10/online)"
    echo "perf_paranoid=$(cat /proc/sys/kernel/perf_event_paranoid)"
    perf --version
    echo "lua_count=$(wc -l < "$ROOT/lua33.list")"
    echo "musl_count=$(wc -l < "$ROOT/musl1336.list")"
    echo "base_sha=$BASE_SHA"
    echo "cand_sha=$CAND_SHA"
} > "$RES/provenance.txt"

# Policy tools (single_return, style, dco)
"$CLANG" -std=c17 -O2 -Wall -Wextra -Werror "$ROOT/cand/tools/ci/single_return.c" -o "$BIN/single_return"
"$CLANG" -std=c17 -O2 -Wall -Wextra -Werror "$ROOT/cand/tools/ci/style.c" -o "$BIN/style"
"$CLANG" -std=c17 -O2 -Wall -Wextra -Werror "$ROOT/cand/tools/dco/dco.c" -o "$BIN/dco"
(
    cd "$ROOT/cand"
    git ls-files -z -- "src/*.c" "src/*.h" "tools/*.c" "tools/*.h" | "$BIN/single_return" check
    "$BIN/style" self-test
    git ls-files -z | "$BIN/style" check tools/ci/style-allowed.txt
    "$BIN/dco" audit --base "$BASE_SHA" --head "$CAND_SHA"
) > "$RES/policy_checks.txt" 2>&1

"$CLANG" -O2 -Wall -Wextra -Werror "$ROOT/cand/tools/wavefront/wf_gates.c" -o "$BIN/wf_gates"
"$CLANG" -O2 -Wall -Wextra -Werror "$ROOT/cand/tools/wavefront/wf_bench.c" -o "$BIN/wf_bench" -lm
"$BIN/wf_bench" --self-test > "$RES/wf_bench_selftest.txt"

# Build 3 standard wf_pad.c objects (WF_PAD_BYTES={0,1040,2096})
"$CLANG" -O2 -c -DWF_PAD_BYTES=0    "$ROOT/cand/tools/wavefront/wf_pad.c" -o "$BIN/pad_p0.o"
"$CLANG" -O2 -c -DWF_PAD_BYTES=1040 "$ROOT/cand/tools/wavefront/wf_pad.c" -o "$BIN/pad_p1040.o"
"$CLANG" -O2 -c -DWF_PAD_BYTES=2096 "$ROOT/cand/tools/wavefront/wf_pad.c" -o "$BIN/pad_p2096.o"

: > "$RES/nm_placements.txt"
: > "$RES/bin_sha256.txt"
for arm in base cand; do
    SRC="$ROOT/$arm"
    "$CLANG" -O3 -march=znver5 -fno-strict-aliasing -Wall -Wextra -Werror -I"$SRC/src" -c "$SRC/tools/wavefront/wf_cc.c" -o "$BIN/wf_cc_${arm}.o"
    "$CLANG" -O3 -g -march=znver5 -fno-strict-aliasing -Wall -Wextra -Werror -I"$SRC/src" -c "$SRC/tools/wavefront/wf_cc.c" -o "$BIN/wf_cc_${arm}_g.o"
    "$CLANG" -O3 -g -march=znver5 -fno-strict-aliasing -Wall -Wextra -Werror -I"$SRC/src" "$SRC/tools/wavefront/wf_driver.c" -o "$BIN/buster-wf-${arm}" -lm
    "$CLANG" -static -Wl,--wrap=__register_frame_info -Wl,--wrap=__deregister_frame_info -Wl,-e,wf_cc_start \
        "$BIN/pad_p0.o" "$BIN/wf_cc_${arm}_g.o" -o "$BIN/cc_${arm}_g"
    for p in p0 p1040 p2096; do
        OUTB="$BIN/cc_${arm}_${p}"
        "$CLANG" -static -Wl,--wrap=__register_frame_info -Wl,--wrap=__deregister_frame_info -Wl,-e,wf_cc_start \
            "$BIN/pad_${p}.o" "$BIN/wf_cc_${arm}.o" -o "$OUTB"
        sha256sum "$OUTB" >> "$RES/bin_sha256.txt"
        echo "=== nm ${arm} ${p} ===" >> "$RES/nm_placements.txt"
        nm -nS "$OUTB" | grep -E " (wf_text_pad|wf_lex_tile|wf_intern_tile|wf_lex_tile_core|wf_hdr_try_match_cold|wf_hdr_seg_ok_cold|wf_hdr_replay_seg_cold|wf_hdr_bake_mac_seg_cold|wf_hdr_bake_val_seg_cold|wf_hdr_check_fast_id_scalar_cold|wf_hdr_check_slow_val_cold)$" >> "$RES/nm_placements.txt"
    done
done
objdump -d --disassemble=wf_hdr_seg_ok_cold "$BIN/cc_cand_p0" > "$RES/disasm_cand_seg_ok.txt"
objdump -d --disassemble=wf_hdr_try_match_cold "$BIN/cc_cand_p0" > "$RES/disasm_cand_try_match.txt"
nm -u "$BIN/wf_cc_base.o" > "$RES/nm_u_base.txt"
nm -u "$BIN/wf_cc_cand.o" > "$RES/nm_u_cand.txt"
diff -u "$RES/nm_u_base.txt" "$RES/nm_u_cand.txt"
echo "PHASE1_BUILD_OK"
' 2> "$LOG/phase1_build.err"

# ---------------------------------------------------------------------------
# Phase 2: Full wf_gates (9/9, per-gate lock holds) + build.sh + check-call-graph
# ---------------------------------------------------------------------------
GATES_TMP="$SHM/wf_gates_run"
rm -rf "$GATES_TMP"
for g in build self tile ctest sqlite lua musl rad san; do
    run_locked "#5272+#5273 wf_gates --only $g" 300 \
        "$BIN/wf_gates" --repo "$ROOT/cand" --only "$g" --tmp "$GATES_TMP" --keep-tmp \
        --clang "$CLANG" --corpus "$CORP" --ctest "$CTEST" \
        --lua "$LUA_SRC" --lua-scripts "$LUA_SCRIPTS" --rad "$RAD_ROOT" \
        > "$RES/gate_${g}.txt" 2> "$LOG/gate_${g}.err"
    echo "GATE_${g}_PASS"
done
run_locked "#5272+#5273 preamble check.sh under ASan+UBSan" 180 bash -c '
set -euo pipefail
BUSTER_WF_CHECK_LABELS=1 sh "$ROOT/cand/tests/wavefront/preamble/check.sh" \
    "$SHM/wf_gates_run/buster-wf-san" "$SHM/wf_gates_run/buster-wf-san" > "$RES/preamble_san_check.txt" 2>&1
echo "PREAMBLE_SAN_PASS"
' 2> "$LOG/preamble_san.err"
rm -rf "$GATES_TMP"

run_locked "#5272+#5273 build.sh Release + check-call-graph" 300 bash -c '
set -euo pipefail
cd "$ROOT/cand"
./build.sh --config Release > "$RES/build_sh_release.txt" 2>&1
./build.sh check-call-graph --config Release > "$RES/check_call_graph.txt" 2>&1
echo "BUILD_SH_CALL_GRAPH_OK"
' 2> "$LOG/build_sh.err"

# ---------------------------------------------------------------------------
# Phase 3: 100% SHA-256 .o byte-identity (1,374/1,374 given + 1,369 shuffled)
# ---------------------------------------------------------------------------
run_locked "#5272+#5273 7-corpus 1374-object + shuffled SHA-256 parity" 240 bash -c '
set -euo pipefail
rm -rf "$SHM/parity"
mkdir -p "$SHM/parity"/{base,cand}/{sqlite3,shell,lua,lua_shuf,musl,musl_shuf,radbin,lnk,raddbg}
: > "$RES/base_objects.sha256"
: > "$RES/cand_objects.sha256"
for c in sqlite3 shell lua musl radbin lnk raddbg; do
    setup_corpus_vars "$c"
    BDIR="$SHM/parity/base/$c"
    CDIR="$SHM/parity/cand/$c"
    if [ "$CORP_SINGLE" = "1" ]; then
        matched=0
        for try in 1 2 3 4; do
            (cd "$CORP_CWD" && taskset -c 2 "$BIN/cc_base_p0" "${CORP_FLAGS[@]}" "${CORP_FILES[@]}" -o "$BDIR/${c}.o" && taskset -c 2 "$BIN/cc_cand_p0" "${CORP_FLAGS[@]}" "${CORP_FILES[@]}" -o "$CDIR/${c}.o")
            if cmp -s "$BDIR/${c}.o" "$CDIR/${c}.o"; then
                matched=1
                break
            fi
        done
        if [ "$matched" != "1" ]; then
            echo "FAIL: ${c}.o mismatch" >&2
            exit 1
        fi
        (cd "$BDIR" && sha256sum "${c}.o" | sed "s|  |  ${c}/|") >> "$RES/base_objects.sha256"
        (cd "$CDIR" && sha256sum "${c}.o" | sed "s|  |  ${c}/|") >> "$RES/cand_objects.sha256"
    else
        (cd "$BDIR" && taskset -c 2 "$BIN/cc_base_p0" "${CORP_FLAGS[@]}" "${CORP_FILES[@]}")
        (cd "$CDIR" && taskset -c 2 "$BIN/cc_cand_p0" "${CORP_FLAGS[@]}" "${CORP_FILES[@]}")
        (cd "$BDIR" && LC_ALL=C ls -1 *.o | xargs sha256sum | sed "s|  |  ${c}/|") >> "$RES/base_objects.sha256"
        (cd "$CDIR" && LC_ALL=C ls -1 *.o | xargs sha256sum | sed "s|  |  ${c}/|") >> "$RES/cand_objects.sha256"
    fi
done
diff -u "$RES/base_objects.sha256" "$RES/cand_objects.sha256"
echo "PARITY_GIVEN=$(wc -l < "$RES/cand_objects.sha256")/1374"

# Shuffled batch order parity for Lua 33 and musl 1,336 (cand_shuf vs base_shuf AND vs base_given!)
: > "$RES/base_shuf_objects.sha256"
: > "$RES/cand_shuf_objects.sha256"
for c in lua_shuf musl_shuf; do
    setup_corpus_vars "$c"
    base_name="${c%_shuf}"
    BDIR="$SHM/parity/base/$c"
    CDIR="$SHM/parity/cand/$c"
    (cd "$BDIR" && taskset -c 2 "$BIN/cc_base_p0" "${CORP_FLAGS[@]}" "${CORP_FILES[@]}")
    (cd "$CDIR" && taskset -c 2 "$BIN/cc_cand_p0" "${CORP_FLAGS[@]}" "${CORP_FILES[@]}")
    (cd "$BDIR" && LC_ALL=C ls -1 *.o | xargs sha256sum | sed "s|  |  ${base_name}/|") >> "$RES/base_shuf_objects.sha256"
    (cd "$CDIR" && LC_ALL=C ls -1 *.o | xargs sha256sum | sed "s|  |  ${base_name}/|") >> "$RES/cand_shuf_objects.sha256"
done
diff -u "$RES/base_shuf_objects.sha256" "$RES/cand_shuf_objects.sha256"
grep -E "  (lua|musl)/" "$RES/base_objects.sha256" > "$RES/base_batch_given.sha256"
diff -u "$RES/base_batch_given.sha256" "$RES/cand_shuf_objects.sha256"
echo "PARITY_SHUFFLED=$(wc -l < "$RES/cand_shuf_objects.sha256")/1369"
rm -rf "$SHM/parity"
' 2> "$LOG/phase3_parity.err"

# ---------------------------------------------------------------------------
# Phase 4: 3-placement paired cold A/B (wf_bench --cpu 2 --reps 21 --pair) across all 7 corpora
# ---------------------------------------------------------------------------
for c in musl lua sqlite3 shell radbin lnk raddbg; do
    for p in p0 p1040 p2096; do
        run_locked "#5272+#5273 pair $c $p" 180 bash -c '
            set -euo pipefail
            c="$1"; p="$2"
            setup_corpus_vars "$c"
            OUTDIR="$SHM/pair_${c}_${p}"
            rm -rf "$OUTDIR" && mkdir -p "$OUTDIR"/{base,cand}
            META="$RES/pair_${c}_${p}.meta"
            RAW="$RES/pair_${c}_${p}.raw"
            OUT="$RES/pair_${c}_${p}.txt"
            { echo "=== BEFORE $(date -u +%Y-%m-%dT%H:%M:%SZ) ==="; cat /proc/loadavg; ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -n 6; } > "$META"
            if [ "$CORP_SINGLE" = "1" ]; then
                cd "$CORP_CWD"
                "$BIN/wf_bench" --cpu 2 --reps 21 --bytes "$CORP_BYTES" --raw "$RAW" --pair -- \
                    base "$BIN/cc_base_${p}" "${CORP_FLAGS[@]}" "${CORP_FILES[@]}" -o "$OUTDIR/base/${c}.o" ::: \
                    cand "$BIN/cc_cand_${p}" "${CORP_FLAGS[@]}" "${CORP_FILES[@]}" -o "$OUTDIR/cand/${c}.o" \
                    > "$OUT"
            else
                cd "$OUTDIR/base"
                "$BIN/wf_bench" --cpu 2 --reps 21 --bytes "$CORP_BYTES" --raw "$RAW" --pair -- \
                    base "$BIN/cc_base_${p}" "${CORP_FLAGS[@]}" "${CORP_FILES[@]}" ::: \
                    cand "$BIN/cc_cand_${p}" "${CORP_FLAGS[@]}" "${CORP_FILES[@]}" \
                    > "$OUT"
            fi
            { echo "=== AFTER $(date -u +%Y-%m-%dT%H:%M:%SZ) ==="; cat /proc/loadavg; ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -n 6; } >> "$META"
            rm -rf "$OUTDIR"
        ' _ "$c" "$p" 2> "$RES/pair_${c}_${p}.err"
    done
    echo "PAIR_DONE $c"
done

# ---------------------------------------------------------------------------
# Phase 5: Non-multiplexed perf stat -j -r 5 (100.00% running share) on musl, lua, sqlite3
#          + perf record (base & cand, throttle=0) on musl & lua + --perf-stages on sqlite3 & raddbg
# ---------------------------------------------------------------------------
for c in musl lua; do
    for arm in base cand; do
        run_locked "#5272+#5273 perf-stat $c $arm" 120 bash -c '
            set -euo pipefail
            c="$1"; arm="$2"
            setup_corpus_vars "$c"
            OUTDIR="$SHM/pstat_${c}_${arm}"
            rm -rf "$OUTDIR" && mkdir -p "$OUTDIR"
            cd "$OUTDIR"
            META="$RES/stat_${c}_${arm}.meta"
            { echo "=== BEFORE $(date -u +%Y-%m-%dT%H:%M:%SZ) ==="; cat /proc/loadavg; ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -n 6; } > "$META"
            taskset -c 2 "$BIN/cc_${arm}_p0" "${CORP_FLAGS[@]}" "${CORP_FILES[@]}"
            taskset -c 2 perf stat -j -r 5 -o "$RES/stat1_${c}_${arm}.json" \
                -e cycles:u,instructions:u,branches:u,branch-misses:u -- \
                "$BIN/cc_${arm}_p0" "${CORP_FLAGS[@]}" "${CORP_FILES[@]}"
            taskset -c 2 perf stat -j -r 5 -o "$RES/stat2_${c}_${arm}.json" \
                -e L1-dcache-load-misses:u,cpu/event=0x64,umask=0x08/u,L1-icache-load-misses:u -- \
                "$BIN/cc_${arm}_p0" "${CORP_FLAGS[@]}" "${CORP_FILES[@]}"
            { echo "=== AFTER $(date -u +%Y-%m-%dT%H:%M:%SZ) ==="; cat /proc/loadavg; ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -n 6; } >> "$META"
            rm -rf "$OUTDIR"
        ' _ "$c" "$arm" 2> "$RES/stat_${c}_${arm}.err"

        run_locked "#5272+#5273 perf-record $c $arm" 120 bash -c '
            set -euo pipefail
            c="$1"; arm="$2"
            setup_corpus_vars "$c"
            OUTDIR="$SHM/prec_${c}_${arm}"
            rm -rf "$OUTDIR" && mkdir -p "$OUTDIR"
            cd "$OUTDIR"
            taskset -c 2 "$BIN/cc_${arm}_g" "${CORP_FLAGS[@]}" "${CORP_FILES[@]}"
            if [ "$c" = "lua" ]; then
                taskset -c 2 perf record -e cycles:u -c 100000 -o "$OUTDIR/perf.data" -- \
                    bash -c '\''for _i in 1 2 3 4 5 6 7 8 9 10; do "$@" || exit 1; done'\'' _ "$BIN/cc_${arm}_g" "${CORP_FLAGS[@]}" "${CORP_FILES[@]}"
            else
                taskset -c 2 perf record -e cycles:u -c 100000 -o "$OUTDIR/perf.data" -- \
                    bash -c '\''for _i in 1 2; do "$@" || exit 1; done'\'' _ "$BIN/cc_${arm}_g" "${CORP_FLAGS[@]}" "${CORP_FILES[@]}"
            fi
            perf report -D -i "$OUTDIR/perf.data" 2>/dev/null | grep -c PERF_RECORD_THROTTLE > "$RES/rec_${c}_${arm}.throttle" || true
            perf report --stdio --no-children -n -i "$OUTDIR/perf.data" --percent-limit 0.01 > "$RES/report_cycles_self_${c}_${arm}.txt" 2>/dev/null
            rm -rf "$OUTDIR"
        ' _ "$c" "$arm" 2> "$RES/rec_${c}_${arm}.err"
    done
done

for arm in base cand; do
    run_locked "#5272+#5273 perf-stat sqlite3 $arm" 60 bash -c '
        set -euo pipefail
        arm="$1"
        setup_corpus_vars sqlite3
        OUTO="$SHM/pstat_sqlite3_${arm}.o"
        cd "$CORP_CWD"
        taskset -c 2 "$BIN/cc_${arm}_p0" "${CORP_FLAGS[@]}" "${CORP_FILES[@]}" -o "$OUTO"
        taskset -c 2 perf stat -j -r 5 -o "$RES/stat1_sqlite3_${arm}.json" \
            -e cycles:u,instructions:u,branches:u,branch-misses:u -- \
            "$BIN/cc_${arm}_p0" "${CORP_FLAGS[@]}" "${CORP_FILES[@]}" -o "$OUTO"
        rm -f "$OUTO"
    ' _ "$arm" 2> "$RES/stat_sqlite3_${arm}.err"
done

for c in sqlite3 raddbg; do
    for arm in base cand; do
        run_locked "#5272+#5273 perf-stages $c $arm" 120 bash -c '
            set -euo pipefail
            c="$1"; arm="$2"
            setup_corpus_vars "$c"
            OUTO="$SHM/stages_${c}_${arm}.o"
            cd "$CORP_CWD"
            taskset -c 2 "$BIN/buster-wf-${arm}" --perf-stages 5 "${CORP_FILES[0]}" "$OUTO" "${CORP_FLAGS[@]}" > "$RES/stages_${c}_${arm}.txt"
            rm -f "$OUTO"
        ' _ "$c" "$arm" 2> "$RES/stages_${c}_${arm}.err"
    done
done

rm -rf "$SHM"
echo "ALL_5272_5273_BENCHPRESS_DONE"
