#!/usr/bin/env bash
set -euo pipefail
DIR="$HOME/buster-fast-bench/5521-m0-agy"
BIN="$DIR/bin"
OUT="$DIR/out/rt_baselines"
RTB="$DIR/rt_bins"
CI_CLANG="$HOME/.cache/buster/benchpress-clang/efdd1dbd089b99bfcfcde7b8eb1236163f2e88df5a981cca4f783ec9cb5e0378/bin/clang"
CORPUS="/var/lib/buster-9700x/corpora/preprocessor-391e729af658"
ST1_C="$HOME/buster-fast-bench/census-5321-5287/corpora/speedtest1.c"
LUA_SRC="$HOME/buster-fast-bench/census-5321-5287/corpora/lua-5.4.8/src"
LUA_SCRIPTS="$DIR/repo/tests/wavefront/lua"
mkdir -p "$OUT" "$RTB/pad" "$RTB/st1" "$RTB/lua" /dev/shm/wf_m02_rt

echo "=== PRE-HOLD HYGIENE ==="
cat /proc/loadavg
ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -n 8

# Tiny pinned C timer (CLOCK_MONOTONIC_RAW around fork/exec/waitpid, optional --clean-db PATH outside timer)
cat > /dev/shm/wf_m02_rt/rt_time.c <<'CEOF'
#define _GNU_SOURCE
#include <fcntl.h>
#include <sched.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>

static uint64_t now_ns(void) {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC_RAW, &ts);
    return (uint64_t)ts.tv_sec * 1000000000ULL + (uint64_t)ts.tv_nsec;
}
static int cmp_d(const void* a, const void* b) {
    double x = *(const double*)a, y = *(const double*)b;
    return (x < y) ? -1 : (x > y ? 1 : 0);
}
static void clean_db(const char* p) {
    if (!p) return;
    char buf[512];
    unlink(p);
    snprintf(buf, sizeof(buf), "%s-wal", p); unlink(buf);
    snprintf(buf, sizeof(buf), "%s-shm", p); unlink(buf);
    snprintf(buf, sizeof(buf), "%s-journal", p); unlink(buf);
}
static int run_one(char* const* av, uint64_t* ns_out) {
    uint64_t t0 = now_ns();
    pid_t pid = fork();
    if (pid == 0) {
        int devnull = open("/dev/null", O_RDWR);
        if (devnull >= 0) {
            dup2(devnull, 0); dup2(devnull, 1); dup2(devnull, 2);
            if (devnull > 2) close(devnull);
        }
        execvp(av[0], av);
        _exit(127);
    }
    int st = 0;
    if (pid < 0 || waitpid(pid, &st, 0) != pid || !WIFEXITED(st) || WEXITSTATUS(st) != 0) return 1;
    *ns_out = now_ns() - t0;
    return 0;
}
int main(int argc, char** argv) {
    int cpu = 2, reps = 5;
    const char* db = NULL;
    const char* label = "run";
    int i = 1;
    while (i < argc && strcmp(argv[i], "--") != 0) {
        if (strcmp(argv[i], "--cpu") == 0 && i + 1 < argc) cpu = atoi(argv[++i]);
        else if (strcmp(argv[i], "--reps") == 0 && i + 1 < argc) reps = atoi(argv[++i]);
        else if (strcmp(argv[i], "--clean-db") == 0 && i + 1 < argc) db = argv[++i];
        else if (strcmp(argv[i], "--label") == 0 && i + 1 < argc) label = argv[++i];
        i++;
    }
    if (i >= argc || strcmp(argv[i], "--") != 0 || i + 1 >= argc) return 2;
    char** cmd = argv + i + 1;
    cpu_set_t set; CPU_ZERO(&set); CPU_SET(cpu, &set);
    if (sched_setaffinity(0, sizeof(set), &set) != 0) { perror("affinity"); return 2; }
    uint64_t ns = 0;
    clean_db(db);
    if (run_one(cmd, &ns) != 0) { fprintf(stderr, "FAIL warmup %s\n", label); return 1; }
    double w_ms = ns * 1e-6;
    double vals[256];
    if (reps > 256) reps = 256;
    for (int r = 0; r < reps; r++) {
        clean_db(db);
        if (run_one(cmd, &ns) != 0) { fprintf(stderr, "FAIL rep %d %s\n", r, label); return 1; }
        vals[r] = ns * 1e-6;
    }
    clean_db(db);
    qsort(vals, (size_t)reps, sizeof(double), cmp_d);
    double med = (reps & 1) ? vals[reps / 2] : 0.5 * (vals[reps / 2 - 1] + vals[reps / 2]);
    printf("%s\tmed_ms=%.3f\tmin_ms=%.3f\tmax_ms=%.3f\twarmup_ms=%.3f\tn=%d\n",
           label, med, vals[0], vals[reps - 1], w_ms, reps);
    return 0;
}
CEOF
"$CI_CLANG" -O2 -Wall -Wextra -Werror /dev/shm/wf_m02_rt/rt_time.c -o "$BIN/rt_time"

# Build 3 placement pad objects (p0, p1040, p2096)
for p in 0 1040 2096; do
    printf '.section .text.wf_pad,"ax",@progbits\n.space %d, 0x90\n' "$p" > "/dev/shm/wf_m02_rt/pad_${p}.s"
    "$CI_CLANG" -c "/dev/shm/wf_m02_rt/pad_${p}.s" -o "$RTB/pad/pad_${p}.o"
done

# Config table: tag is_wf opt march
CFGS=(
    "wf_o0:1:-O0:none"
    "clang_o0_x64:0:-O0:x86-64"
    "clang_o2_x64:0:-O2:x86-64"
    "clang_o3_x64:0:-O3:x86-64"
    "clang_o0_z5:0:-O0:znver5"
    "clang_o2_z5:0:-O2:znver5"
    "clang_o3_z5:0:-O3:znver5"
)

SQ_DEFS=(-w -DSQLITE_OMIT_LOAD_EXTENSION -DSQLITE_THREADSAFE=0 -DSQLITE_ENABLE_MEMSYS5 -DSQLITE_ENABLE_RTREE "-I$CORPUS/sqlite")

echo "=== BUILD & VERIFY SPEEDTEST1 (7 configs x 3 placements) ==="
{
    printf "config\tplacement\ttext_bytes\tverify_hash\n"
    for entry in "${CFGS[@]}"; do
        IFS=: read -r tag is_wf opt march <<< "$entry"
        sq_o="/dev/shm/wf_m02_rt/sq_${tag}.o"
        st_o="/dev/shm/wf_m02_rt/st_${tag}.o"
        if [ "$is_wf" = "1" ]; then
            "$BIN/buster-wf-cc" -c "${SQ_DEFS[@]}" "$CORPUS/sqlite/sqlite3.c" -o "$sq_o"
            "$BIN/buster-wf-cc" -c "${SQ_DEFS[@]}" "$ST1_C" -o "$st_o"
        else
            "$CI_CLANG" "$opt" "-march=$march" -c "${SQ_DEFS[@]}" "$CORPUS/sqlite/sqlite3.c" -o "$sq_o"
            "$CI_CLANG" "$opt" "-march=$march" -c "${SQ_DEFS[@]}" "$ST1_C" -o "$st_o"
        fi
        for p in 0 1040 2096; do
            exe="$RTB/st1/speedtest1_${tag}_p${p}"
            "$CI_CLANG" -no-pie "$RTB/pad/pad_${p}.o" "$sq_o" "$st_o" -o "$exe" -lm -ldl
            tbytes=$(readelf -SW "$exe" | awk '{ for (i=1; i<=NF; i++) if ($i == ".text") { print strtonum("0x" $(i+4)); exit } }')
            vhash="same_as_p0"
            if [ "$p" = "0" ]; then
                rm -f /dev/shm/wf_m02_rt/v.db*
                vhash=$("$exe" --verify --shrink-memory --reprepare --stats --journal wal --size 5 --heap 40000000 64 --testset mix1 /dev/shm/wf_m02_rt/v.db | awk -F': *' '/Verification/{print $2}')
                rm -f /dev/shm/wf_m02_rt/v.db*
            fi
            printf "%s\tp%s\t%s\t%s\n" "$tag" "$p" "$tbytes" "$vhash"
        done
    done
} | tee "$OUT/speedtest1_build.tsv"

echo "=== BENCHMARK SPEEDTEST1 (CPU 2, 5 reps x 3 placements, fresh DB on /dev/shm) ==="
{
    for entry in "${CFGS[@]}"; do
        IFS=: read -r tag is_wf opt march <<< "$entry"
        for p in 0 1040 2096; do
            exe="$RTB/st1/speedtest1_${tag}_p${p}"
            "$BIN/rt_time" --cpu 2 --reps 5 --clean-db /dev/shm/wf_m02_rt/bench.db --label "speedtest1:${tag}:p${p}" -- \
                "$exe" --shrink-memory --reprepare --stats --journal wal --size 5 --heap 40000000 64 --testset mix1 /dev/shm/wf_m02_rt/bench.db
        done
    done
} | tee "$OUT/speedtest1_times.tsv"

# Lua 5.4.8: exact 33 units & 3 wf_gates link orders (ord0 alpha, ord1 reverse, ord2 LCG 20261212)
LUA_UNITS=(lapi lauxlib lbaselib lcode lcorolib lctype ldblib ldebug ldo ldump lfunc lgc linit liolib llex lmathlib lmem loadlib lobject lopcodes loslib lparser lstate lstring lstrlib ltable ltablib ltm lua lundump lutf8lib lvm lzio)
mapfile -t ORD2_IDX < <(python3 -c '
cnt = 33
perm = list(range(cnt))
rng = 20261212
for i in range(cnt, 1, -1):
    rng = (rng * 6364136223846793005 + 1442695040888963407) & ((1 << 64) - 1)
    j = (rng >> 32) % i
    perm[i - 1], perm[j] = perm[j], perm[i - 1]
print("\n".join(map(str, perm)))
')

echo "=== BUILD & VERIFY LUA 5.4.8 (7 configs x 3 link orders) ==="
LUA_SRC_FILES=()
for u in "${LUA_UNITS[@]}"; do LUA_SRC_FILES+=("$LUA_SRC/$u.c"); done
for entry in "${CFGS[@]}"; do
    IFS=: read -r tag is_wf opt march <<< "$entry"
    odir="/dev/shm/wf_m02_rt/lua_${tag}"
    mkdir -p "$odir"
    if [ "$is_wf" = "1" ]; then
        (cd "$odir" && "$BIN/buster-wf-cc" -w -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX -c "${LUA_SRC_FILES[@]}")
    else
        (cd "$odir" && "$CI_CLANG" "$opt" "-march=$march" -w -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX -c "${LUA_SRC_FILES[@]}")
    fi
    ord0=(); for u in "${LUA_UNITS[@]}"; do ord0+=("$odir/$u.o"); done
    ord1=(); for ((i=32; i>=0; i--)); do ord1+=("$odir/${LUA_UNITS[$i]}.o"); done
    ord2=(); for idx in "${ORD2_IDX[@]}"; do ord2+=("$odir/${LUA_UNITS[$idx]}.o"); done
    "$CI_CLANG" -no-pie "${ord0[@]}" -o "$RTB/lua/lua_${tag}_ord0" -lm -ldl
    "$CI_CLANG" -no-pie "${ord1[@]}" -o "$RTB/lua/lua_${tag}_ord1" -lm -ldl
    "$CI_CLANG" -no-pie "${ord2[@]}" -o "$RTB/lua/lua_${tag}_ord2" -lm -ldl
done

# Byte-equal output check across all configs on ord0
SCRIPTS=(arithmetic calls closures strings tables)
for s in "${SCRIPTS[@]}"; do
    "$RTB/lua/lua_clang_o0_x64_ord0" "$LUA_SCRIPTS/${s}.lua" > "/dev/shm/wf_m02_rt/ref_${s}.out"
    for entry in "${CFGS[@]}"; do
        IFS=: read -r tag _ _ _ <<< "$entry"
        "$RTB/lua/lua_${tag}_ord0" "$LUA_SCRIPTS/${s}.lua" > "/dev/shm/wf_m02_rt/cur_${s}.out"
        cmp -s "/dev/shm/wf_m02_rt/ref_${s}.out" "/dev/shm/wf_m02_rt/cur_${s}.out"
    done
done
echo "Lua 5.4.8 output check: PASS (all 7 configs x 5 scripts byte-equal)"

echo "=== BENCHMARK LUA 5.4.8 (CPU 2, 5 reps x 3 link orders x 5 scripts) ==="
{
    for entry in "${CFGS[@]}"; do
        IFS=: read -r tag _ _ _ <<< "$entry"
        for ord in ord0 ord1 ord2; do
            exe="$RTB/lua/lua_${tag}_${ord}"
            for s in "${SCRIPTS[@]}"; do
                "$BIN/rt_time" --cpu 2 --reps 5 --label "lua:${tag}:${ord}:${s}" -- "$exe" "$LUA_SCRIPTS/${s}.lua"
            done
        done
    done
} | tee "$OUT/lua_times.tsv"

rm -rf /dev/shm/wf_m02_rt
echo "=== POST-HOLD HYGIENE ==="
cat /proc/loadavg
ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -n 8
