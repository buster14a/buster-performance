#!/usr/bin/env bash
# Lean 3-hold Phase 3+4 for Sub-Gate 2A (#5228):
#   Hold 1 (~0.7 s): lua33 perf stat (rounds 0..7, all 7 arms, alternating order)
#   Hold 2 (~2.2 s): musl1336 perf stat (rounds 0..7, all 7 arms, alternating order)
#   Hold 3 (~0.9 s): musl1336 strace -f -c + single-file tmpfs write floor (686 KB & 3.64 MB)
set -euo pipefail
export LC_ALL=C
export TZ=UTC

ROOT="${ROOT:-$HOME/buster-fast-bench/moonshot-a-agy}"
HOST="$HOME/buster-fast-bench"
RES="$ROOT/results/2a"
mkdir -p "$RES"

export EXCLUSIVE_OWNER="agy-moonshot-a"
export EXCLUSIVE_TITLE="Moonshot A Sub-Gate 2A (#5228): perf stat, strace & write floor"
export EXCLUSIVE_LINK="https://github.com/buster14a/buster/issues/5228"
unset BUSTER_9700X_HELD

WF="$ROOT/buster/build/buster-wf"
CC="$ROOT/buster/build/buster-wf-cc"
CLANG=$HOME/.cache/buster/benchpress-clang/efdd1dbd089b99bfcfcde7b8eb1236163f2e88df5a981cca4f783ec9cb5e0378/bin/clang

run_locked() {
    "$HOST/exclusive.sh" timeout -k 5 120 bash -ec '
        test "$BUSTER_9700X_HELD" = 1
        grep -q "FLOCK.*WRITE" /proc/$$/fdinfo/9
        exec taskset -c 2 "$@"
    ' -- "$@"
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
    esac
}

WORK=$(mktemp -d /dev/shm/wf_moonshot_2a_3h_XXXXXXXX)
trap 'cd "$ROOT"; rm -rf -- "$WORK"' EXIT

: > "$RES/perf_all.txt"
: > "$RES/strace_musl.txt"
: > "$RES/single_file_floor.txt"

# Holds 1 & 2: perf stat for lua33 (~0.7s) and musl1336 (~2.2s)
for name in lua33 musl1336; do
    load_workload "$name"
    mkdir -p "$WORK/$name/wf_new" "$WORK/$name/wf_over" "$WORK/$name/wf_nowrite" "$WORK/$name/cc_new" "$WORK/$name/cc_over"
    run_locked bash -ec '
        name="$1"; WF="$2"; CC="$3"; W="$4"; shift 4
        printf "locked perf_%s cpu2 sibling10=%s loadavg=%s utc=%s\n" \
            "$name" "$(cat /sys/devices/system/cpu/cpu10/online 2>/dev/null || echo na)" \
            "$(awk "{print \$1,\$2,\$3}" /proc/loadavg)" "$(date -u +%T)"
        # Pre-seed overwrite dirs once
        (cd "$W/$name/wf_over" && "$WF" -c -w "$@")
        (cd "$W/$name/cc_over" && "$CC" -c -w "$@")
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
                        rm -f -- "$W/$name/wf_new/"*.o "$W/$name/wf_new/"*.a
                        echo "perf $name $round wf_new"
                        (cd "$W/$name/wf_new" && perf stat -x, -e cycles:u,cycles:k,minor-faults -- "$WF" -c -w "$@") 2>&1
                        for arch in "${archivers[@]}"; do
                            echo "perf $name $round $arch"
                            (cd "$W/$name/wf_new" && perf stat -x, -e cycles:u,cycles:k,minor-faults -- "/usr/bin/$arch" rcsD "$arch.a" *.o) 2>&1
                            rm -f -- "$W/$name/wf_new/$arch.a"
                        done
                        rm -f -- "$W/$name/wf_new/"*.o
                        ;;
                    wf_over)
                        echo "perf $name $round wf_over"
                        (cd "$W/$name/wf_over" && perf stat -x, -e cycles:u,cycles:k,minor-faults -- "$WF" -c -w "$@") 2>&1
                        ;;
                    wf_nowrite)
                        echo "perf $name $round wf_nowrite"
                        (cd "$W/$name/wf_nowrite" && perf stat -x, -e cycles:u,cycles:k,minor-faults -- "$WF" --no-write -c -w "$@") 2>&1
                        ;;
                    cc_new)
                        rm -f -- "$W/$name/cc_new/"*.o
                        echo "perf $name $round cc_new"
                        (cd "$W/$name/cc_new" && perf stat -x, -e cycles:u,cycles:k,minor-faults -- "$CC" -c -w "$@") 2>&1
                        rm -f -- "$W/$name/cc_new/"*.o
                        ;;
                    cc_over)
                        echo "perf $name $round cc_over"
                        (cd "$W/$name/cc_over" && perf stat -x, -e cycles:u,cycles:k,minor-faults -- "$CC" -c -w "$@") 2>&1
                        ;;
                esac
            done
        done
    ' -- "$name" "$WF" "$CC" "$WORK" "${inputs[@]}" >> "$RES/perf_all.txt" 2>&1
done

# Hold 3 (~0.9 s): strace -f -c on musl1336 + single-file tmpfs write floor
cat > "$WORK/write_floor.c" <<'CEOF'
#define _GNU_SOURCE
#include <fcntl.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>
static int cmp_d(const void* a, const void* b) {
    double x = *(const double*)a, y = *(const double*)b;
    return (x > y) - (x < y);
}
static double now_ms(void) {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC_RAW, &ts);
    return ts.tv_sec * 1e3 + ts.tv_nsec / 1e6;
}
static void bench_one(const char* path, size_t sz, int reps) {
    uint8_t* buf = malloc(sz);
    memset(buf, 0x5a, sz);
    double s_new[32], s_ovr[32];
    for (int r = -1; r < reps; r++) {
        unlink(path);
        double t0 = now_ms();
        int fd = open(path, O_CREAT | O_WRONLY | O_TRUNC, 0644);
        size_t off = 0;
        while (off < sz) { ssize_t w = write(fd, buf + off, sz - off); if (w <= 0) break; off += (size_t)w; }
        close(fd);
        double t1 = now_ms();
        if (r >= 0) s_new[r] = t1 - t0;

        t0 = now_ms();
        fd = open(path, O_WRONLY, 0644);
        off = 0;
        while (off < sz) { ssize_t w = write(fd, buf + off, sz - off); if (w <= 0) break; off += (size_t)w; }
        close(fd);
        t1 = now_ms();
        if (r >= 0) s_ovr[r] = t1 - t0;
    }
    unlink(path);
    qsort(s_new, (size_t)reps, sizeof(double), cmp_d);
    qsort(s_ovr, (size_t)reps, sizeof(double), cmp_d);
    printf("single_file bytes=%zu | new median=%.3f ms (q1=%.3f q3=%.3f) | overwrite median=%.3f ms (q1=%.3f q3=%.3f)\n",
           sz, s_new[reps/2], s_new[reps/4], s_new[(3*reps)/4],
           s_ovr[reps/2], s_ovr[reps/4], s_ovr[(3*reps)/4]);
    free(buf);
}
int main(int argc, char** argv) {
    if (argc < 2) return 1;
    bench_one(argv[1], 686132u, 21);
    bench_one(argv[1], 3638584u, 21);
    return 0;
}
CEOF

load_workload musl1336
run_locked bash -ec '
    CLANG="$1"; WF="$2"; CC="$3"; W="$4"; RES="$5"; shift 5
    "$CLANG" -O2 "$W/write_floor.c" -o "$W/write_floor"
    "$W/write_floor" "$W/test_archive.a" > "$RES/single_file_floor.txt" 2>&1
    if command -v strace >/dev/null 2>&1; then
        rm -f -- "$W/musl1336/wf_new/"*.o "$W/musl1336/cc_new/"*.o
        {
            echo "=== strace musl1336 wf_new ==="
            (cd "$W/musl1336/wf_new" && strace -f -c "$WF" -c -w "$@") 2>&1
            echo "=== strace musl1336 wf_over ==="
            (cd "$W/musl1336/wf_over" && strace -f -c "$WF" -c -w "$@") 2>&1
            echo "=== strace musl1336 wf_nowrite ==="
            (cd "$W/musl1336/wf_nowrite" && strace -f -c "$WF" --no-write -c -w "$@") 2>&1
            echo "=== strace musl1336 cc_new ==="
            (cd "$W/musl1336/cc_new" && strace -f -c "$CC" -c -w "$@") 2>&1
            echo "=== strace musl1336 cc_over ==="
            (cd "$W/musl1336/cc_over" && strace -f -c "$CC" -c -w "$@") 2>&1
            echo "=== strace musl1336 llvm-ar ==="
            (cd "$W/musl1336/wf_new" && strace -f -c /usr/bin/llvm-ar rcsD llvm-ar.a *.o) 2>&1
        } > "$RES/strace_musl.txt" 2>&1
        rm -f -- "$W/musl1336/wf_new/llvm-ar.a" "$W/musl1336/wf_new/"*.o "$W/musl1336/cc_new/"*.o
    fi
    {
        echo "=== HOST ACTIVITY 2a_end ($(date -u +%FT%TZ)) ==="
        cat /proc/loadavg
        ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -n 8
    } >> "$RES/host_activity.txt" 2>&1
' -- "$CLANG" "$WF" "$CC" "$WORK" "$RES" "${inputs[@]}"

echo "2A 3-HOLD PERF+STRACE+FLOOR COMPLETE"
