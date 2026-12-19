#!/usr/bin/env bash
set -euo pipefail
source "$HOME/buster-fast-bench/5487-agy/scripts/common.sh"

c="$1"
reps="${2:-9}"
pad="${3:-0}"
mkdir -p "$SHM_ROOT/perf_base/$c" "$SHM_ROOT/perf_head/$c" "$W/perf"

E1="cycles:u,instructions:u,branches:u,branch-misses:u"
E2="cycles:k,L1-icache-load-misses:u,cpu/event=0x64,umask=0x08/u,op_cache_hit_miss.op_cache_miss:u"
E3="L1-dcache-load-misses:u,de_no_dispatch_per_slot.no_ops_from_frontend:u,de_no_dispatch_per_slot.backend_stalls:u,ex_ret_ops:u"

echo "=== perf stat -j corpus=$c reps=$reps pad=$pad $(date -u +%Y-%m-%dT%H:%M:%SZ) ==="
echo "loadavg_before=$(cat /proc/loadavg)"
ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -n 6

for p in 1 2 3; do
    case "$p" in
        1) ev="$E1" ;;
        2) ev="$E2" ;;
        3) ev="$E3" ;;
    esac
    for arm in base head; do
        setup_corpus_vars "$c" "$arm"
        BIN="$W/bin/final_${arm}_buster-wf-cc-p${pad}"
        JS="$W/perf/perf_${c}_${arm}_p${pad}_pass${p}.json"
        if [ "$CORP_SINGLE" -eq 1 ]; then
            (cd "$CORP_CWD" && taskset -c 2 "$BIN" "${CORP_FLAGS[@]}" "${CORP_FILES[@]}" -o "$SHM_ROOT/perf_${arm}/${c}.o")
            (cd "$CORP_CWD" && taskset -c 2 perf stat -j -r "$reps" -e "$ev" -o "$JS" -- "$BIN" "${CORP_FLAGS[@]}" "${CORP_FILES[@]}" -o "$SHM_ROOT/perf_${arm}/${c}.o")
        else
            (cd "$SHM_ROOT/perf_${arm}/$c" && taskset -c 2 "$BIN" "${CORP_FLAGS[@]}" "${CORP_FILES[@]}")
            (cd "$SHM_ROOT/perf_${arm}/$c" && taskset -c 2 perf stat -j -r "$reps" -e "$ev" -o "$JS" -- "$BIN" "${CORP_FLAGS[@]}" "${CORP_FILES[@]}")
        fi
    done
done

echo "loadavg_after=$(cat /proc/loadavg)"
ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -n 6
rm -rf "$SHM_ROOT/perf_base/$c" "$SHM_ROOT/perf_head/$c" "$SHM_ROOT/perf_base/${c}.o" "$SHM_ROOT/perf_head/${c}.o"
