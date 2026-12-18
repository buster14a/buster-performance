#!/usr/bin/env bash
set -euo pipefail

ROOT="$HOME/buster-fast-bench/5304-agy"
BIN="$ROOT/bin"
OUT="$ROOT/out/ab"
LOCKS="$ROOT/locks"
CORPUS="/var/lib/buster-9700x/corpora/preprocessor-391e729af658"
LUA_LIST="$HOME/buster-fast-bench/census-5241-5244-5223-backend/corpora/lua33.list"
MUSL_LIST="$HOME/buster-fast-bench/census-5241-5244-5223-backend/corpora/musl1336.list"
RAD_BUILD="$HOME/buster-fast-bench/census-5241-5244-5223-backend/corpora/rad/raddebugger/build"
EXCLUSIVE="$HOME/buster-fast-bench/exclusive.sh"

export EXCLUSIVE_OWNER="agy-5304"
export EXCLUSIVE_TITLE="Wavefront #5304 final 3-placement 9700X paired A/B"
export EXCLUSIVE_LINK="https://github.com/buster14a/buster/issues/5304"

mkdir -p "$OUT/pair" "$OUT/pmc" "$OUT/thp" "$OUT/krec" "$LOCKS"

RAD_FLAGS=(
    -c -w -O0 -g -mcx16
    -DBUILD_DEBUG=1 -D_GNU_SOURCE -D_USE_MATH_DEFINES
    -Dstrdup=_strdup -Dgnu_printf=printf -DLNX_WM_ICON=1
    '-DBUILD_GIT_HASH="5b0d5f6"'
    -DBUILD_GIT_HASH_FULL=5b0d5f67a46af5fffa52322e95a116dabf393103
    -nostdinc -I../src -I../local
    -I../../headers/gui/freetype2 -I../../headers/gui/libpng16
    -isystem ../../headers/gui -isystem ../../headers/clang -isystem ../../headers/system
)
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
LUA_FLAGS=( -w -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX -c )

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

# 0. Record machine / kernel / clang environment receipt
{
    echo "date=$(date -Is)"
    echo "host=$(uname -n)"
    echo "kernel=$(uname -r)"
    lscpu | grep -E "Model name|CPU\(s\):|Thread|Core|MHz" || true
    cat /sys/kernel/mm/transparent_hugepage/enabled
    cat /sys/kernel/mm/transparent_hugepage/defrag
} > "$OUT/host_env.txt"

mapfile -t LUA_FILES < "$LUA_LIST"
mapfile -t MUSL_FILES < "$MUSL_LIST"

# 1. 3-placement paired cold A/B (wf_bench --cpu 2 --reps 19 --repeat 2 --pair)
for pad in 0 1040 2096; do
    for c in raddbg radbin lnk; do
        src_rel='../src/raddbg/raddbg_main.c'
        [ "$c" = "radbin" ] && src_rel='../src/radbin/radbin_main.c'
        [ "$c" = "lnk" ] && src_rel='../src/linker/lnk.c'
        tmp="/dev/shm/wf_5304_pair_${c}_p${pad}"
        rm -rf "$tmp"
        mkdir -p "$tmp/base" "$tmp/head"
        run_locked "pair_${c}_p${pad}" "$BIN/wf_bench" --cpu 2 -C "$RAD_BUILD" --reps 19 --repeat 2 \
            --raw "$OUT/pair/${c}_p${pad}.raw" --pair -- \
            base "$BIN/base/buster-wf-cc-p${pad}" "${RAD_FLAGS[@]}" "$src_rel" -o "$tmp/base/o.o" ::: \
            head "$BIN/head/buster-wf-cc-p${pad}" "${RAD_FLAGS[@]}" "$src_rel" -o "$tmp/head/o.o" \
            | tee "$OUT/pair/${c}_p${pad}.txt"
        rm -rf "$tmp"
    done

    # sqlite3
    tmp="/dev/shm/wf_5304_pair_sqlite3_p${pad}"
    rm -rf "$tmp"
    mkdir -p "$tmp/base" "$tmp/head"
    run_locked "pair_sqlite3_p${pad}" "$BIN/wf_bench" --cpu 2 --reps 19 --repeat 2 \
        --raw "$OUT/pair/sqlite3_p${pad}.raw" --pair -- \
        base "$BIN/base/buster-wf-cc-p${pad}" -w -c "-I$CORPUS/sqlite" "$CORPUS/sqlite/sqlite3.c" -o "$tmp/base/sqlite3.o" ::: \
        head "$BIN/head/buster-wf-cc-p${pad}" -w -c "-I$CORPUS/sqlite" "$CORPUS/sqlite/sqlite3.c" -o "$tmp/head/sqlite3.o" \
        | tee "$OUT/pair/sqlite3_p${pad}.txt"
    rm -rf "$tmp"

    # lua33
    tmp="/dev/shm/wf_5304_pair_lua33_p${pad}"
    rm -rf "$tmp"
    mkdir -p "$tmp"
    run_locked "pair_lua33_p${pad}" "$BIN/wf_bench" --cpu 2 -C "$tmp" --reps 19 --repeat 2 \
        --raw "$OUT/pair/lua33_p${pad}.raw" --pair -- \
        base "$BIN/base/buster-wf-cc-p${pad}" "${LUA_FLAGS[@]}" "${LUA_FILES[@]}" ::: \
        head "$BIN/head/buster-wf-cc-p${pad}" "${LUA_FLAGS[@]}" "${LUA_FILES[@]}" \
        | tee "$OUT/pair/lua33_p${pad}.txt"
    rm -rf "$tmp"

    # musl1336
    tmp="/dev/shm/wf_5304_pair_musl1336_p${pad}"
    rm -rf "$tmp"
    mkdir -p "$tmp"
    run_locked "pair_musl1336_p${pad}" "$BIN/wf_bench" --cpu 2 -C "$tmp" --reps 19 --repeat 2 \
        --raw "$OUT/pair/musl1336_p${pad}.raw" --pair -- \
        base "$BIN/base/buster-wf-cc-p${pad}" "${MUSL_FLAGS[@]}" "${MUSL_FILES[@]}" ::: \
        head "$BIN/head/buster-wf-cc-p${pad}" "${MUSL_FLAGS[@]}" "${MUSL_FILES[@]}" \
        | tee "$OUT/pair/musl1336_p${pad}.txt"
    rm -rf "$tmp"
done

# 2. perf stat (<= 4 events, 100.00% running share) + /proc/vmstat thp_fault_alloc (per arm)
for arm in base head; do
    cc="$BIN/${arm}/buster-wf-cc-p0"
    run_locked "pmc_thp_${arm}" bash -euo pipefail -c "
        ev='cycles:u,cycles:k,minor-faults,dTLB-load-misses:u'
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
        mapfile -t LUA_FILES < '$LUA_LIST'
        mapfile -t MUSL_FILES < '$MUSL_LIST'

        for spec in 'raddbg:../src/raddbg/raddbg_main.c' 'radbin:../src/radbin/radbin_main.c' 'lnk:../src/linker/lnk.c'; do
            IFS=: read -r c src_rel <<< \"\$spec\"
            tmp=/dev/shm/wf_5304_pmc_${arm}_\${c}_\$\$
            mkdir -p \"\$tmp\"
            (cd '$RAD_BUILD' && taskset -c 2 perf stat -j -r 7 -e \"\$ev\" -o '$OUT/pmc/${arm}_'\${c}'.json' -- '$cc' \"\${RAD_FLAGS[@]}\" \"\$src_rel\" -o \"\$tmp/o.o\")
            t0=\$(awk '\$1==\"thp_fault_alloc\"{print \$2}' /proc/vmstat)
            for i in 1 2 3 4 5; do
                (cd '$RAD_BUILD' && taskset -c 2 '$cc' \"\${RAD_FLAGS[@]}\" \"\$src_rel\" -o \"\$tmp/o.o\")
            done
            t1=\$(awk '\$1==\"thp_fault_alloc\"{print \$2}' /proc/vmstat)
            echo \"arm=$arm corpus=\$c runs=5 thp_fault_alloc_delta=\$((t1 - t0)) per_run=\$(python3 -c \"print((\$t1-\$t0)/5.0)\")\" > '$OUT/thp/${arm}_'\${c}'.txt'
            rm -rf \"\$tmp\"
        done

        # sqlite3
        tmp=/dev/shm/wf_5304_pmc_${arm}_sqlite3_\$\$
        mkdir -p \"\$tmp\"
        taskset -c 2 perf stat -j -r 7 -e \"\$ev\" -o '$OUT/pmc/${arm}_sqlite3.json' -- '$cc' -w -c '-I$CORPUS/sqlite' '$CORPUS/sqlite/sqlite3.c' -o \"\$tmp/o.o\"
        t0=\$(awk '\$1==\"thp_fault_alloc\"{print \$2}' /proc/vmstat)
        for i in 1 2 3 4 5; do
            taskset -c 2 '$cc' -w -c '-I$CORPUS/sqlite' '$CORPUS/sqlite/sqlite3.c' -o \"\$tmp/o.o\"
        done
        t1=\$(awk '\$1==\"thp_fault_alloc\"{print \$2}' /proc/vmstat)
        echo \"arm=$arm corpus=sqlite3 runs=5 thp_fault_alloc_delta=\$((t1 - t0)) per_run=\$(python3 -c \"print((\$t1-\$t0)/5.0)\")\" > '$OUT/thp/${arm}_sqlite3.txt'
        rm -rf \"\$tmp\"

        # lua33
        tmp=/dev/shm/wf_5304_pmc_${arm}_lua33_\$\$
        mkdir -p \"\$tmp\"
        (cd \"\$tmp\" && taskset -c 2 perf stat -j -r 7 -e \"\$ev\" -o '$OUT/pmc/${arm}_lua33.json' -- '$cc' \"\${LUA_FLAGS[@]}\" \"\${LUA_FILES[@]}\")
        t0=\$(awk '\$1==\"thp_fault_alloc\"{print \$2}' /proc/vmstat)
        for i in 1 2 3 4 5; do
            (cd \"\$tmp\" && taskset -c 2 '$cc' \"\${LUA_FLAGS[@]}\" \"\${LUA_FILES[@]}\")
        done
        t1=\$(awk '\$1==\"thp_fault_alloc\"{print \$2}' /proc/vmstat)
        echo \"arm=$arm corpus=lua33 runs=5 thp_fault_alloc_delta=\$((t1 - t0)) per_run=\$(python3 -c \"print((\$t1-\$t0)/5.0)\")\" > '$OUT/thp/${arm}_lua33.txt'
        rm -rf \"\$tmp\"

        # musl1336
        tmp=/dev/shm/wf_5304_pmc_${arm}_musl1336_\$\$
        mkdir -p \"\$tmp\"
        (cd \"\$tmp\" && taskset -c 2 perf stat -j -r 7 -e \"\$ev\" -o '$OUT/pmc/${arm}_musl1336.json' -- '$cc' \"\${MUSL_FLAGS[@]}\" \"\${MUSL_FILES[@]}\")
        t0=\$(awk '\$1==\"thp_fault_alloc\"{print \$2}' /proc/vmstat)
        for i in 1 2 3 4 5; do
            (cd \"\$tmp\" && taskset -c 2 '$cc' \"\${MUSL_FLAGS[@]}\" \"\${MUSL_FILES[@]}\")
        done
        t1=\$(awk '\$1==\"thp_fault_alloc\"{print \$2}' /proc/vmstat)
        echo \"arm=$arm corpus=musl1336 runs=5 thp_fault_alloc_delta=\$((t1 - t0)) per_run=\$(python3 -c \"print((\$t1-\$t0)/5.0)\")\" > '$OUT/thp/${arm}_musl1336.txt'
        rm -rf \"\$tmp\"
    "
done

# 3. Kernel clear_page_erms verification on unity corpora (throttle-free!)
for arm in base head; do
    cc="$BIN/${arm}/buster-wf-cc-p0"
    run_locked "krec_${arm}" bash -euo pipefail -c "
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
        for spec in 'raddbg:50:../src/raddbg/raddbg_main.c' 'radbin:80:../src/radbin/radbin_main.c' 'lnk:80:../src/linker/lnk.c'; do
            IFS=: read -r c nreps src_rel <<< \"\$spec\"
            tmp=/dev/shm/wf_5304_krec_${arm}_\${c}_\$\$
            mkdir -p \"\$tmp\"
            pd=\"\$tmp/perf.data\"
            (cd '$RAD_BUILD' && taskset -c 2 perf record -e cycles:k -c 200003 -o \"\$pd\" -- bash -c '
                cc=\"\$1\"; src=\"\$2\"; out=\"\$3\"; nreps=\"\$4\"; shift 4
                for i in \$(seq 1 \"\$nreps\"); do \"\$cc\" \"\$@\" \"\$src\" -o \"\$out/o.o\"; done
            ' _ '$cc' \"\$src_rel\" \"\$tmp\" \"\$nreps\" \"\${RAD_FLAGS[@]}\")
            thr=\$(perf report -i \"\$pd\" -D 2>/dev/null | grep -c PERF_RECORD_THROTTLE || true)
            echo \"PERF_RECORD_THROTTLE=\$thr\" > '$OUT/krec/${arm}_'\${c}'_throttle.txt'
            perf report -i \"\$pd\" --stdio --no-children --percent-limit 0.5 > '$OUT/krec/${arm}_'\${c}'_report.txt' 2>/dev/null
            rm -rf \"\$tmp\"
        done
    "
done

echo "=== THP SUMMARY ==="
cat "$OUT/thp/"*.txt
echo "=== KREC THROTTLE CHECK ==="
grep . "$OUT/krec/"*_throttle.txt
echo "AB_9700X_COMPLETE"
