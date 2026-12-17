#!/usr/bin/env bash
set -euo pipefail
source "$HOME/buster-fast-bench/census-5248-layout-pgo/scripts/env.sh"
source "$WORK/scripts/corpora.sh"

mkdir -p "$RAW/part_a" "$RAW/locks"

OUT="/dev/shm/wf_5248_part_a_$$"
rm -rf "$OUT"
mkdir -p "$OUT"
trap 'rm -rf "$OUT"' EXIT

# 1. strace + SHA-256 parity (stock vs initprobe) + rdtscp initprobe reps (per-corpus lock)
printf "corpus\tunit_count\tstock_sha256\tprobe_sha256\tstatus\n" > "$RAW/part_a/parity_initprobe.tsv"

for c in "${ALL_CORPORA[@]}"; do
    reps=15
    [ "$c" = "stdio_med" ] && reps=50
    [ "$c" = "raddbg" ] && reps=11
    [ "$c" = "musl" ] && reps=11

    run_locked "Part A strace+initprobe ($c)" "$RAW/locks/part_a_${c}.log" bash -c '
        set -euo pipefail
        source "$HOME/buster-fast-bench/census-5248-layout-pgo/scripts/env.sh"
        source "$WORK/scripts/corpora.sh"
        c="$1"; reps="$2"; OUT="$3"

        # A1: strace on unmodified stock buster-wf-cc
        d_st="$OUT/$c/strace"
        corpus_setup "$c" "$d_st"
        (cd "$d_st" && taskset -c 2 strace -f -e trace=mmap,madvise,process_madvise,munmap,mprotect,brk -o "$RAW/part_a/strace_${c}.txt" "$BIN/buster-wf-cc" "${C_ARGS[@]}")

        # A2: SHA-256 parity check stock vs initprobe (retry once for RAD __TIME__ second tick)
        d_s="$OUT/$c/stock"
        d_p="$OUT/$c/probe"
        match="FAIL"; hs=""; hp=""; nunits=0
        for attempt in 1 2; do
            rm -rf "$d_s" "$d_p"
            corpus_setup "$c" "$d_s"
            (cd "$d_s" && taskset -c 2 "$BIN/buster-wf-cc" "${C_ARGS[@]}")
            corpus_setup "$c" "$d_p"
            rm -f "$OUT/$c/parity_probe.tsv"
            (cd "$d_p" && WF_PROBE_OUT="$OUT/$c/parity_probe.tsv" taskset -c 2 "$BIN/buster-wf-cc-initprobe" "${C_ARGS[@]}")
            nunits=$(ls -1 "$d_s"/*.o | wc -l)
            hs=$(cd "$d_s" && sha256sum *.o | sort -k2 | sha256sum | awk "{print \$1}")
            hp=$(cd "$d_p" && sha256sum *.o | sort -k2 | sha256sum | awk "{print \$1}")
            if [ "$hs" = "$hp" ]; then match="PASS"; break; fi
        done
        printf "%s\t%s\t%s\t%s\t%s\n" "$c" "$nunits" "$hs" "$hp" "$match" >> "$RAW/part_a/parity_initprobe.tsv"
        if [ "$match" != "PASS" ]; then echo "PARITY FAIL on $c" >&2; exit 1; fi

        # A3: Timed initprobe reps (1 warmup + reps timed)
        rm -f "$RAW/part_a/initprobe_${c}.tsv"
        d_r="$OUT/$c/reps"
        corpus_setup "$c" "$d_r"
        # warmup
        (cd "$d_r" && WF_PROBE_OUT="$OUT/$c/warmup.tsv" taskset -c 2 "$BIN/buster-wf-cc-initprobe" "${C_ARGS[@]}")
        # measured reps
        (cd "$d_r" && WF_PROBE_OUT="$RAW/part_a/initprobe_${c}.tsv" taskset -c 2 "$BIN/run_n" "$reps" "$BIN/buster-wf-cc-initprobe" "${C_ARGS[@]}")
    ' _ "$c" "$reps" "$OUT"
done

# 2. CPU-wide (-C 2) kernel profile & perf stat (captures exit_mm / do_vmi_align_munmap / unmap_vmas!)
# Baseline noop_exit first
run_locked "Part A CPU-2 kprof (noop_exit)" "$RAW/locks/part_a_kprof_noop.log" bash -c '
    set -euo pipefail
    source "$HOME/buster-fast-bench/census-5248-layout-pgo/scripts/env.sh"
    taskset -c 2 perf stat -C 2 -x, -o "$RAW/part_a/kstat_noop.csv" -e cycles:u,cycles:k,minor-faults -- "$BIN/run_n" 500 "$BIN/noop_exit"
    taskset -c 2 perf record -C 2 -e cycles:k -c 100003 -o "$RAW/part_a/kprof_noop.data" -- "$BIN/run_n" 500 "$BIN/noop_exit"
    perf report -D -i "$RAW/part_a/kprof_noop.data" 2>/dev/null | grep -c PERF_RECORD_THROTTLE > "$RAW/part_a/kprof_noop.throttle" || true
    perf report --stdio --no-children -n --percent-limit 0.05 -i "$RAW/part_a/kprof_noop.data" > "$RAW/part_a/kprof_noop.txt" 2>/dev/null
    rm -f "$RAW/part_a/kprof_noop.data"
'

for c in "${ALL_CORPORA[@]}"; do
    # Choose rep count so perf record collects rich kernel samples without exceeding ~3-5s lock hold
    case "$c" in
        stdio_med) kreps=1000; period=100003 ;;
        shell)     kreps=80;  period=100003 ;;
        sqlite)    kreps=40;  period=100003 ;;
        lua)       kreps=40;  period=100003 ;;
        radbin)    kreps=40;  period=100003 ;;
        lnk)       kreps=30;  period=100003 ;;
        musl)      kreps=20;  period=100003 ;;
        raddbg)    kreps=15;  period=100003 ;;
    esac

    run_locked "Part A CPU-2 kprof ($c x$kreps)" "$RAW/locks/part_a_kprof_${c}.log" bash -c '
        set -euo pipefail
        source "$HOME/buster-fast-bench/census-5248-layout-pgo/scripts/env.sh"
        source "$WORK/scripts/corpora.sh"
        c="$1"; kreps="$2"; period="$3"; OUT="$4"
        d="$OUT/kprof_$c"
        corpus_setup "$c" "$d"
        # Warmup
        (cd "$d" && taskset -c 2 "$BIN/buster-wf-cc" "${C_ARGS[@]}")
        # CPU-wide stat (includes exit_mm teardown!)
        (cd "$d" && taskset -c 2 perf stat -C 2 -x, -o "$RAW/part_a/kstat_${c}.csv" -e cycles:u,cycles:k,minor-faults -- "$BIN/run_n" "$kreps" "$BIN/buster-wf-cc" "${C_ARGS[@]}")
        # CPU-wide kernel record (captures do_mmap, do_madvise, exit_mmap, unmap_vmas, do_vmi_align_munmap, clear_page_erms)
        (cd "$d" && taskset -c 2 perf record -C 2 -e cycles:k -c "$period" -o "$OUT/kprof_${c}.data" -- "$BIN/run_n" "$kreps" "$BIN/buster-wf-cc" "${C_ARGS[@]}")
        thr=$(perf report -D -i "$OUT/kprof_${c}.data" 2>/dev/null | grep -c PERF_RECORD_THROTTLE || true)
        echo "$thr" > "$RAW/part_a/kprof_${c}.throttle"
        perf report --stdio --no-children -n --percent-limit 0.05 --comm buster-wf-cc -i "$OUT/kprof_${c}.data" > "$RAW/part_a/kprof_${c}_comm.txt" 2>/dev/null
        perf report --stdio --no-children -n --percent-limit 0.05 -i "$OUT/kprof_${c}.data" > "$RAW/part_a/kprof_${c}_all.txt" 2>/dev/null
        # Also record user cycles (-e cycles:u -c 200003) for hot-function span (used in Part B!) + predefs user attribution
        (cd "$d" && taskset -c 2 perf record -e cycles:u -c 200003 -o "$OUT/uprof_${c}.data" -- "$BIN/run_n" "$kreps" "$BIN/buster-wf-cc" "${C_ARGS[@]}")
        uthr=$(perf report -D -i "$OUT/uprof_${c}.data" 2>/dev/null | grep -c PERF_RECORD_THROTTLE || true)
        echo "$uthr" > "$RAW/part_a/uprof_${c}.throttle"
        perf report --stdio --no-children -n --percent-limit 0.01 -i "$OUT/uprof_${c}.data" > "$RAW/part_a/uprof_${c}.txt" 2>/dev/null
        rm -f "$OUT/kprof_${c}.data" "$OUT/uprof_${c}.data"
        echo "DONE $c kreps=$kreps k_thr=$thr u_thr=$uthr"
    ' _ "$c" "$kreps" "$period" "$OUT"
done
echo "=== PART A COMPLETE ==="
