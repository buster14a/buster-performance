#!/usr/bin/env bash
# Sub-Gate 2A (#5228): Third-arm archive benchmark on benchpress (Ryzen 7 9700X).
# Replicates GPT-6's wavefront-5299-review-2026-12-17 fixture (tmpfs, sorted inputs,
# 7 timed rounds after warm-up round 0, alternating arm/archiver order, CPU 2 under
# exclusive.sh per individual command) adding buster-wf new / overwrite / --no-write
# alongside stock buster-wf-cc new / overwrite + llvm-ar rcsD + GNU ar rcsD.
set -euo pipefail
export LC_ALL=C
export TZ=UTC

ROOT="${ROOT:-$HOME/buster-fast-bench/moonshot-a-agy}"
HOST="$HOME/buster-fast-bench"
RES="$ROOT/results/2a"
mkdir -p "$RES"

export EXCLUSIVE_OWNER="agy-moonshot-a"
export EXCLUSIVE_TITLE="Moonshot A Sub-Gate 2A (#5228): buster-wf --no-write third arm"
export EXCLUSIVE_LINK="https://github.com/buster14a/buster/issues/5228"
unset BUSTER_9700X_HELD

WF="$ROOT/buster/build/buster-wf"
CC="$ROOT/buster/build/buster-wf-cc"
ELAPSED="$ROOT/bin/elapsed"

run_locked() {
    "$HOST/exclusive.sh" timeout -k 5 90 bash -ec '
        test "$BUSTER_9700X_HELD" = 1
        grep -q "FLOCK.*WRITE" /proc/$$/fdinfo/9
        printf "locked cpu2 sibling10_online=%s loadavg=%s utc=%s\n" \
            "$(cat /sys/devices/system/cpu/cpu10/online 2>/dev/null || echo na)" \
            "$(awk "{print \$1,\$2,\$3}" /proc/loadavg)" \
            "$(date -u +%T)" >&2
        exec taskset -c 2 "$@"
    ' -- "$@"
}

log_host_activity() {
    local tag="$1"
    run_locked bash -ec '
        echo "=== HOST ACTIVITY: '"$tag"' ($(date -u +%FT%TZ)) ==="
        cat /proc/loadavg
        ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -n 10
        echo "cpu/online: $(cat /sys/devices/system/cpu/online)"
        echo "cpu2 gov: $(cat /sys/devices/system/cpu/cpu2/cpufreq/scaling_governor)"
        echo "thp: $(cat /sys/kernel/mm/transparent_hugepage/enabled)"
        echo "shmem_thp: $(cat /sys/kernel/mm/transparent_hugepage/shmem_enabled)"
    ' >> "$RES/host_activity.txt" 2>&1
}

load_workload() {
    local name="$1"
    local c=/var/lib/buster-9700x/corpora/preprocessor-391e729af658
    local fixtures="$HOST/wf-ceiling-agy/corpora"
    inputs=()
    case "$name" in
        lua33)
            inputs=(-std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX)
            for f in "$fixtures/lua/lua-5.4.8/src/"*.c; do
                if [[ ${f##*/} != luac.c ]]; then inputs+=("$f"); fi
            done
            ;;
        musl1336)
            local m="$c/libc/musl"
            inputs=(-std=c99 -nostdinc -ffreestanding -D_XOPEN_SOURCE=700
                    "-I$m/arch/x86_64" "-I$m/arch/generic"
                    "-I$c/musl-generated/obj/src/internal" "-I$m/src/include" "-I$m/src/internal"
                    "-I$c/musl-generated/obj/include" "-I$m/include")
            unset seen
            declare -A seen=()
            for f in "$m/src/"*/x86_64/*.c "$m/src/"*/*.c; do
                local base=${f##*/}
                if [[ ! -v "seen[$base]" ]]; then
                    inputs+=("$f")
                    seen[$base]=1
                fi
            done
            ;;
        *) echo "unknown workload $name" >&2; exit 2 ;;
    esac
}

WORK=$(mktemp -d /dev/shm/wf_moonshot_2a_XXXXXXXX)
trap 'cd "$ROOT"; rm -rf -- "$WORK"' EXIT

: > "$RES/host_activity.txt"
: > "$RES/parity.txt"
: > "$RES/wall_wf.txt"
: > "$RES/wall_cc.txt"
: > "$RES/perf_all.txt"
: > "$RES/strace_musl.txt"

log_host_activity "2a_start"

# ---------------------------------------------------------------------------
# Phase 0: Pre-populate overwrite dirs and verify exact parity across drivers
# ---------------------------------------------------------------------------
for name in lua33 musl1336; do
    load_workload "$name"
    mkdir -p "$WORK/$name/wf_new" "$WORK/$name/wf_over" "$WORK/$name/wf_nowrite" \
             "$WORK/$name/cc_new" "$WORK/$name/cc_over" "$WORK/$name/ref_cc" "$WORK/$name/ref_wf"
    echo "=== PARITY $name ===" >> "$RES/parity.txt"
    (cd "$WORK/$name/ref_cc" && run_locked "$CC" -c -w "${inputs[@]}") >> "$RES/parity.txt" 2>&1
    (cd "$WORK/$name/ref_wf" && run_locked "$WF" -c -w "${inputs[@]}") >> "$RES/parity.txt" 2>&1
    diff -qr "$WORK/$name/ref_cc" "$WORK/$name/ref_wf" >> "$RES/parity.txt" 2>&1
    echo "$name: ref_cc vs ref_wf BYTE-IDENTICAL" >> "$RES/parity.txt"
    (cd "$WORK/$name/ref_cc" && ls -1 *.o | wc -l && wc -c ./*.o | tail -1 && sha256sum *.o | sha256sum) >> "$RES/parity.txt"
    # Seed overwrite dirs once so round 0 overwrites existing files in place
    cp -a "$WORK/$name/ref_wf/"*.o "$WORK/$name/wf_over/"
    cp -a "$WORK/$name/ref_cc/"*.o "$WORK/$name/cc_over/"
done

# ---------------------------------------------------------------------------
# Phase 1: Wall time — buster-wf 3-arm (wf_new + archivers, wf_over, wf_nowrite)
# ---------------------------------------------------------------------------
for name in lua33 musl1336; do
    load_workload "$name"
    for round in {0..7}; do
        case "$round" in
            0) order=(wf_new wf_over wf_nowrite) ;;
            1) order=(wf_new wf_over wf_nowrite) ;;
            2) order=(wf_over wf_nowrite wf_new) ;;
            3) order=(wf_nowrite wf_new wf_over) ;;
            4) order=(wf_new wf_nowrite wf_over) ;;
            5) order=(wf_over wf_new wf_nowrite) ;;
            6) order=(wf_nowrite wf_over wf_new) ;;
            7) order=(wf_new wf_over wf_nowrite) ;;
        esac
        archivers=(llvm-ar ar)
        if ((round % 2)); then archivers=(ar llvm-ar); fi

        for arm in "${order[@]}"; do
            case "$arm" in
                wf_new)
                    rm -f -- "$WORK/$name/wf_new/"*.o "$WORK/$name/wf_new/"*.a
                    echo "run $name $round wf_new" >> "$RES/wall_wf.txt"
                    (cd "$WORK/$name/wf_new" && run_locked "$ELAPSED" "$WF" -c -w "${inputs[@]}") >> "$RES/wall_wf.txt" 2>&1
                    if [[ $round == 0 ]]; then
                        diff -qr "$WORK/$name/wf_new" "$WORK/$name/ref_wf" >> "$RES/parity.txt" 2>&1
                    fi
                    for arch in "${archivers[@]}"; do
                        echo "run $name $round wf_$arch" >> "$RES/wall_wf.txt"
                        (cd "$WORK/$name/wf_new" && run_locked "$ELAPSED" "/usr/bin/$arch" rcsD "$arch.a" *.o) >> "$RES/wall_wf.txt" 2>&1
                        if [[ $round == 0 ]]; then
                            (cd "$WORK/$name/wf_new" && echo "$name wf_$arch: $(wc -c < "$arch.a") B $(sha256sum "$arch.a") count=$(run_locked "/usr/bin/$arch" t "$arch.a" | wc -l)") >> "$RES/parity.txt" 2>&1
                        fi
                        rm -f -- "$WORK/$name/wf_new/$arch.a"
                    done
                    rm -f -- "$WORK/$name/wf_new/"*.o
                    ;;
                wf_over)
                    echo "run $name $round wf_over" >> "$RES/wall_wf.txt"
                    (cd "$WORK/$name/wf_over" && run_locked "$ELAPSED" "$WF" -c -w "${inputs[@]}") >> "$RES/wall_wf.txt" 2>&1
                    if [[ $round == 0 ]]; then
                        diff -qr "$WORK/$name/wf_over" "$WORK/$name/ref_wf" >> "$RES/parity.txt" 2>&1
                    fi
                    ;;
                wf_nowrite)
                    echo "run $name $round wf_nowrite" >> "$RES/wall_wf.txt"
                    (cd "$WORK/$name/wf_nowrite" && run_locked "$ELAPSED" "$WF" --no-write -c -w "${inputs[@]}") >> "$RES/wall_wf.txt" 2>&1
                    if [[ -n "$(ls -A "$WORK/$name/wf_nowrite")" ]]; then
                        echo "ERROR: wf_nowrite created files!" >&2; exit 3
                    fi
                    ;;
            esac
        done
    done
done

# ---------------------------------------------------------------------------
# Phase 2: Wall time — stock buster-wf-cc (cc_new + archivers, cc_over)
# ---------------------------------------------------------------------------
for name in lua33 musl1336; do
    load_workload "$name"
    for round in {0..7}; do
        if ((round % 2)); then
            order=(cc_over cc_new)
            archivers=(ar llvm-ar)
        else
            order=(cc_new cc_over)
            archivers=(llvm-ar ar)
        fi
        for arm in "${order[@]}"; do
            case "$arm" in
                cc_new)
                    rm -f -- "$WORK/$name/cc_new/"*.o "$WORK/$name/cc_new/"*.a
                    echo "run $name $round cc_new" >> "$RES/wall_cc.txt"
                    (cd "$WORK/$name/cc_new" && run_locked "$ELAPSED" "$CC" -c -w "${inputs[@]}") >> "$RES/wall_cc.txt" 2>&1
                    if [[ $round == 0 ]]; then
                        diff -qr "$WORK/$name/cc_new" "$WORK/$name/ref_cc" >> "$RES/parity.txt" 2>&1
                    fi
                    for arch in "${archivers[@]}"; do
                        echo "run $name $round cc_$arch" >> "$RES/wall_cc.txt"
                        (cd "$WORK/$name/cc_new" && run_locked "$ELAPSED" "/usr/bin/$arch" rcsD "$arch.a" *.o) >> "$RES/wall_cc.txt" 2>&1
                        if [[ $round == 0 ]]; then
                            (cd "$WORK/$name/cc_new" && echo "$name cc_$arch: $(wc -c < "$arch.a") B $(sha256sum "$arch.a") count=$(run_locked "/usr/bin/$arch" t "$arch.a" | wc -l)") >> "$RES/parity.txt" 2>&1
                        fi
                        rm -f -- "$WORK/$name/cc_new/$arch.a"
                    done
                    rm -f -- "$WORK/$name/cc_new/"*.o
                    ;;
                cc_over)
                    echo "run $name $round cc_over" >> "$RES/wall_cc.txt"
                    (cd "$WORK/$name/cc_over" && run_locked "$ELAPSED" "$CC" -c -w "${inputs[@]}") >> "$RES/wall_cc.txt" 2>&1
                    if [[ $round == 0 ]]; then
                        diff -qr "$WORK/$name/cc_over" "$WORK/$name/ref_cc" >> "$RES/parity.txt" 2>&1
                    fi
                    ;;
            esac
        done
    done
done

# ---------------------------------------------------------------------------
# Phase 3: perf stat (cycles:u, cycles:k, minor-faults) for all arms, rounds 0..7
# ---------------------------------------------------------------------------
for name in lua33 musl1336; do
    load_workload "$name"
    for round in {0..7}; do
        case "$round" in
            0) order=(wf_new wf_over wf_nowrite cc_new cc_over) ;;
            1) order=(wf_new wf_over wf_nowrite cc_over cc_new) ;;
            2) order=(wf_over wf_nowrite wf_new cc_new cc_over) ;;
            3) order=(wf_nowrite wf_new wf_over cc_over cc_new) ;;
            4) order=(wf_new wf_nowrite wf_over cc_new cc_over) ;;
            5) order=(wf_over wf_new wf_nowrite cc_over cc_new) ;;
            6) order=(wf_nowrite wf_over wf_new cc_new cc_over) ;;
            7) order=(wf_new wf_over wf_nowrite cc_over cc_new) ;;
        esac
        archivers=(llvm-ar ar)
        if ((round % 2)); then archivers=(ar llvm-ar); fi

        for arm in "${order[@]}"; do
            case "$arm" in
                wf_new)
                    rm -f -- "$WORK/$name/wf_new/"*.o "$WORK/$name/wf_new/"*.a
                    echo "perf $name $round wf_new" >> "$RES/perf_all.txt"
                    (cd "$WORK/$name/wf_new" && run_locked perf stat -x, -e cycles:u,cycles:k,minor-faults -- "$WF" -c -w "${inputs[@]}") >> "$RES/perf_all.txt" 2>&1
                    for arch in "${archivers[@]}"; do
                        echo "perf $name $round $arch" >> "$RES/perf_all.txt"
                        (cd "$WORK/$name/wf_new" && run_locked perf stat -x, -e cycles:u,cycles:k,minor-faults -- "/usr/bin/$arch" rcsD "$arch.a" *.o) >> "$RES/perf_all.txt" 2>&1
                        rm -f -- "$WORK/$name/wf_new/$arch.a"
                    done
                    rm -f -- "$WORK/$name/wf_new/"*.o
                    ;;
                wf_over)
                    echo "perf $name $round wf_over" >> "$RES/perf_all.txt"
                    (cd "$WORK/$name/wf_over" && run_locked perf stat -x, -e cycles:u,cycles:k,minor-faults -- "$WF" -c -w "${inputs[@]}") >> "$RES/perf_all.txt" 2>&1
                    ;;
                wf_nowrite)
                    echo "perf $name $round wf_nowrite" >> "$RES/perf_all.txt"
                    (cd "$WORK/$name/wf_nowrite" && run_locked perf stat -x, -e cycles:u,cycles:k,minor-faults -- "$WF" --no-write -c -w "${inputs[@]}") >> "$RES/perf_all.txt" 2>&1
                    ;;
                cc_new)
                    rm -f -- "$WORK/$name/cc_new/"*.o
                    echo "perf $name $round cc_new" >> "$RES/perf_all.txt"
                    (cd "$WORK/$name/cc_new" && run_locked perf stat -x, -e cycles:u,cycles:k,minor-faults -- "$CC" -c -w "${inputs[@]}") >> "$RES/perf_all.txt" 2>&1
                    rm -f -- "$WORK/$name/cc_new/"*.o
                    ;;
                cc_over)
                    echo "perf $name $round cc_over" >> "$RES/perf_all.txt"
                    (cd "$WORK/$name/cc_over" && run_locked perf stat -x, -e cycles:u,cycles:k,minor-faults -- "$CC" -c -w "${inputs[@]}") >> "$RES/perf_all.txt" 2>&1
                    ;;
            esac
        done
    done
done

# ---------------------------------------------------------------------------
# Phase 4: strace -f -c on musl1336 (outside timed runs) for exact syscall delta
# ---------------------------------------------------------------------------
if command -v strace >/dev/null 2>&1; then
    load_workload musl1336
    rm -f -- "$WORK/musl1336/wf_new/"*.o "$WORK/musl1336/cc_new/"*.o
    echo "=== strace musl1336 wf_new ===" >> "$RES/strace_musl.txt"
    (cd "$WORK/musl1336/wf_new" && run_locked strace -f -c "$WF" -c -w "${inputs[@]}") >> "$RES/strace_musl.txt" 2>&1
    echo "=== strace musl1336 wf_over ===" >> "$RES/strace_musl.txt"
    (cd "$WORK/musl1336/wf_over" && run_locked strace -f -c "$WF" -c -w "${inputs[@]}") >> "$RES/strace_musl.txt" 2>&1
    echo "=== strace musl1336 wf_nowrite ===" >> "$RES/strace_musl.txt"
    (cd "$WORK/musl1336/wf_nowrite" && run_locked strace -f -c "$WF" --no-write -c -w "${inputs[@]}") >> "$RES/strace_musl.txt" 2>&1
    echo "=== strace musl1336 cc_new ===" >> "$RES/strace_musl.txt"
    (cd "$WORK/musl1336/cc_new" && run_locked strace -f -c "$CC" -c -w "${inputs[@]}") >> "$RES/strace_musl.txt" 2>&1
    echo "=== strace musl1336 cc_over ===" >> "$RES/strace_musl.txt"
    (cd "$WORK/musl1336/cc_over" && run_locked strace -f -c "$CC" -c -w "${inputs[@]}") >> "$RES/strace_musl.txt" 2>&1
    echo "=== strace musl1336 llvm-ar ===" >> "$RES/strace_musl.txt"
    (cd "$WORK/musl1336/wf_new" && run_locked strace -f -c /usr/bin/llvm-ar rcsD llvm-ar.a *.o) >> "$RES/strace_musl.txt" 2>&1
    rm -f -- "$WORK/musl1336/wf_new/llvm-ar.a"
fi

log_host_activity "2a_end"
echo "SUB-GATE 2A COMPLETE"
