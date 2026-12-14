#!/usr/bin/env bash
set -euo pipefail

TAG="${1:?usage: ab4.sh TAG A_NAME=A_BIN B_NAME=B_BIN}"
A_PAIR="${2:?}"
B_PAIR="${3:?}"
A_NAME="${A_PAIR%%=*}"; A_BIN_SRC="$(realpath -- "${A_PAIR#*=}")"
B_NAME="${B_PAIR%%=*}"; B_BIN_SRC="$(realpath -- "${B_PAIR#*=}")"

OUT="/dev/shm/4636-agy/results/$TAG"
SHM="/dev/shm/4636-agy-$$"
mkdir -p "$OUT" "$SHM/lua_a" "$SHM/lua_b" "$SHM/musl_a" "$SHM/musl_b"
cp "$A_BIN_SRC" "$SHM/bin_a" && cp "$B_BIN_SRC" "$SHM/bin_b" && chmod +x "$SHM/bin_a" "$SHM/bin_b"
A_BIN="$SHM/bin_a"; B_BIN="$SHM/bin_b"
trap 'rm -rf "$SHM"' EXIT

CORPUS=/var/lib/buster-9700x/corpora/preprocessor-391e729af658
SQLITE="$CORPUS/sqlite"
MUSL="$CORPUS/libc/musl"
RADKIT="$HOME/buster-fast-bench/tape-9700x-codex-YQxyEjQG/verify-kit/raddebugger-tape-5b0d5f6"
LUA="$HOME/buster-fast-bench/4353-census-inputs/lua"

source "$RADKIT/options.sh"

# Build deduplicated x86_64 musl unit list (arch override replaces generic)
mapfile -t MUSL_FILES < <(python3 - "$MUSL" << 'PY'
import glob, os, sys
musl = sys.argv[1]
by_rel = {}
for p in sorted(glob.glob(os.path.join(musl, "src/*/*.c"))):
    d = os.path.basename(os.path.dirname(p))
    f = os.path.basename(p)
    by_rel[f] = p
for p in sorted(glob.glob(os.path.join(musl, "src/*/x86_64/*.c"))):
    d = os.path.basename(os.path.dirname(os.path.dirname(p)))
    f = os.path.basename(p)
    by_rel[f] = p
for k in sorted(by_rel):
    print(by_rel[k])
PY
)
mapfile -t LUA_FILES < <(ls "$LUA"/*.c | grep -vE '/(lua|luac)\.c$' | sort)

echo "=== Host snapshot (before) ==="
ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -6
cat /proc/loadavg
echo "Counts: lua=${#LUA_FILES[@]} musl=${#MUSL_FILES[@]} rad=${#rad_units[@]}"

SQLITE_ARGS=(-c -w -DSQLITE_OMIT_LOAD_EXTENSION -DSQLITE_THREADSAFE=0 -DSQLITE_ENABLE_MEMSYS5 -DSQLITE_ENABLE_RTREE "-I$SQLITE" "$SQLITE/sqlite3.c")
LUA_ARGS=(-c -w --lanes 1 -O0 -DLUA_USE_LINUX "-I$LUA" "${LUA_FILES[@]}")
MUSL_ARGS=(-c -w --lanes 1 -std=c99 -nostdinc -ffreestanding -D_XOPEN_SOURCE=700
    -I "$MUSL/arch/x86_64" -I "$MUSL/arch/generic"
    -I "$CORPUS/musl-generated/obj/src/internal"
    -I "$MUSL/src/include" -I "$MUSL/src/internal"
    -I "$CORPUS/musl-generated/obj/include" -I "$MUSL/include"
    "${MUSL_FILES[@]}")

# 1. Parity & tape-path check
echo "=== Parity check ==="
"$A_BIN" "${SQLITE_ARGS[@]}" -o "$SHM/sq_a.o"
"$B_BIN" "${SQLITE_ARGS[@]}" -o "$SHM/sq_b.o"
H_SQA=$(sha256sum < "$SHM/sq_a.o" | cut -c1-16)
H_SQB=$(sha256sum < "$SHM/sq_b.o" | cut -c1-16)
C_SQB=$(LC_ALL=C readelf -p .comment "$SHM/sq_b.o" 2>/dev/null | grep -o 'buster.*' | head -1)
echo "sqlite3: $A_NAME=$H_SQA $B_NAME=$H_SQB ($C_SQB) match=$([[ $H_SQA == $H_SQB ]] && echo YES || echo NO)"

(
    cd "$RADKIT/raddebugger/build"
    for u in "${rad_units[@]}"; do
        bn=$(basename "$u")
        "$A_BIN" "${rad_flags[@]}" "../src/$u.c" -o "$SHM/rad_a_$bn.o"
        "$B_BIN" "${rad_flags[@]}" "../src/$u.c" -o "$SHM/rad_b_$bn.o"
        ha=$(sha256sum < "$SHM/rad_a_$bn.o" | cut -c1-16)
        hb=$(sha256sum < "$SHM/rad_b_$bn.o" | cut -c1-16)
        cb=$(LC_ALL=C readelf -p .comment "$SHM/rad_b_$bn.o" 2>/dev/null | grep -o 'buster.*' | head -1)
        echo "rad/$bn: $A_NAME=$ha $B_NAME=$hb ($cb) match=$([[ $ha == $hb ]] && echo YES || echo DIFF_TIME_OR_OBJ)"
    done
)

(cd "$SHM/lua_a" && "$A_BIN" "${LUA_ARGS[@]}")
(cd "$SHM/lua_b" && "$B_BIN" "${LUA_ARGS[@]}")
H_LA=$(cd "$SHM/lua_a" && sha256sum *.o | sha256sum | cut -c1-16)
H_LB=$(cd "$SHM/lua_b" && sha256sum *.o | sha256sum | cut -c1-16)
echo "lua(${#LUA_FILES[@]}): $A_NAME=$H_LA $B_NAME=$H_LB match=$([[ $H_LA == $H_LB ]] && echo YES || echo NO)"

(cd "$SHM/musl_a" && "$A_BIN" "${MUSL_ARGS[@]}")
(cd "$SHM/musl_b" && "$B_BIN" "${MUSL_ARGS[@]}")
H_MA=$(cd "$SHM/musl_a" && sha256sum *.o | sha256sum | cut -c1-16)
H_MB=$(cd "$SHM/musl_b" && sha256sum *.o | sha256sum | cut -c1-16)
N_MB=$(ls "$SHM/musl_b"/*.o | wc -l)
TAPE_MB=$(LC_ALL=C readelf -p .comment "$SHM/musl_b"/*.o 2>/dev/null | grep -c 'buster tape' || true)
echo "musl($N_MB, tape=$TAPE_MB): $A_NAME=$H_MA $B_NAME=$H_MB match=$([[ $H_MA == $H_MB ]] && echo YES || echo NO)"

EVENTS="cycles:u,cycles:k,instructions:u,branch-misses:u,page-faults,task-clock"
TSV="$OUT/runs.tsv"
: > "$TSV"

run_stat() {
    local round="$1" wl="$2" bname="$3" cwd="$4"
    shift 4
    (
        cd "$cwd"
        taskset -c 2 perf stat -x, -e "$EVENTS" -o "$SHM/stat.csv" "$@" > /dev/null 2>&1
    )
    local line
    line=$(grep -v '^#' "$SHM/stat.csv" | awk -F, 'NF > 3 {printf "%s=%s ", $3, $1}')
    printf '%s\t%s\t%s\t%s\n' "$round" "$wl" "$bname" "$line" >> "$TSV"
}

# 2. SQLite (5 interleaved rounds)
taskset -c 2 "$A_BIN" "${SQLITE_ARGS[@]}" -o "$SHM/sq.o" > /dev/null 2>&1
for r in 1 2 3 4 5; do
    if true; then
        run_stat "$r" "sqlite" "$A_NAME" "$SHM" "$A_BIN" "${SQLITE_ARGS[@]}" -o "$SHM/sq.o"
        run_stat "$r" "sqlite" "$B_NAME" "$SHM" "$B_BIN" "${SQLITE_ARGS[@]}" -o "$SHM/sq.o"
    else
        run_stat "$r" "sqlite" "$B_NAME" "$SHM" "$B_BIN" "${SQLITE_ARGS[@]}" -o "$SHM/sq.o"
        run_stat "$r" "sqlite" "$A_NAME" "$SHM" "$A_BIN" "${SQLITE_ARGS[@]}" -o "$SHM/sq.o"
    fi
done

# 3. RAD Debugger 5 unity builds (3 interleaved rounds)
for u in "${rad_units[@]}"; do
    bn=$(basename "$u")
    (cd "$RADKIT/raddebugger/build" && taskset -c 2 "$A_BIN" "${rad_flags[@]}" "../src/$u.c" -o "$SHM/rad.o" > /dev/null 2>&1)
    for r in 1 2 3; do
        if true; then
            run_stat "$r" "rad_$bn" "$A_NAME" "$RADKIT/raddebugger/build" "$A_BIN" "${rad_flags[@]}" "../src/$u.c" -o "$SHM/rad.o"
            run_stat "$r" "rad_$bn" "$B_NAME" "$RADKIT/raddebugger/build" "$B_BIN" "${rad_flags[@]}" "../src/$u.c" -o "$SHM/rad.o"
        else
            run_stat "$r" "rad_$bn" "$B_NAME" "$RADKIT/raddebugger/build" "$B_BIN" "${rad_flags[@]}" "../src/$u.c" -o "$SHM/rad.o"
            run_stat "$r" "rad_$bn" "$A_NAME" "$RADKIT/raddebugger/build" "$A_BIN" "${rad_flags[@]}" "../src/$u.c" -o "$SHM/rad.o"
        fi
    done
done

# 4. Lua 5.4.8 --lanes 1 (5 interleaved rounds)
for r in 1 2 3 4 5; do
    if true; then
        run_stat "$r" "lua" "$A_NAME" "$SHM/lua_a" "$A_BIN" "${LUA_ARGS[@]}"
        run_stat "$r" "lua" "$B_NAME" "$SHM/lua_b" "$B_BIN" "${LUA_ARGS[@]}"
    else
        run_stat "$r" "lua" "$B_NAME" "$SHM/lua_b" "$B_BIN" "${LUA_ARGS[@]}"
        run_stat "$r" "lua" "$A_NAME" "$SHM/lua_a" "$A_BIN" "${LUA_ARGS[@]}"
    fi
done

# 5. musl 1.2.5 --lanes 1 (3 interleaved rounds)
for r in 1 2 3; do
    if true; then
        run_stat "$r" "musl" "$A_NAME" "$SHM/musl_a" "$A_BIN" "${MUSL_ARGS[@]}"
        run_stat "$r" "musl" "$B_NAME" "$SHM/musl_b" "$B_BIN" "${MUSL_ARGS[@]}"
    else
        run_stat "$r" "musl" "$B_NAME" "$SHM/musl_b" "$B_BIN" "${MUSL_ARGS[@]}"
        run_stat "$r" "musl" "$A_NAME" "$SHM/musl_a" "$A_BIN" "${MUSL_ARGS[@]}"
    fi
done

python3 - "$TSV" "$A_NAME" "$B_NAME" << 'PY'
import statistics, sys
from collections import defaultdict

tsv, a_name, b_name = sys.argv[1], sys.argv[2], sys.argv[3]
data = defaultdict(lambda: defaultdict(list))
with open(tsv) as f:
    for line in f:
        r, wl, bn, rest = line.rstrip("\n").split("\t")
        m = {}
        for tok in rest.split():
            k, v = tok.split("=")
            try:
                m[k] = float(v)
            except ValueError:
                pass
        data[wl][bn].append(m)

def med(rows, k):
    vals = [r[k] for r in rows if k in r]
    return statistics.median(vals) if vals else 0.0

wls = ["sqlite", "rad_metagen_main", "rad_raddbg_server_main", "rad_radbin_main", "rad_lnk", "rad_raddbg_main", "lua", "musl"]
print("\n=== 9700X Interleaved Median Summary (taskset -c 2) ===")
print(f"{'Workload':<23} {'Build':<8} {'TotCyc(M)':>9} {'Usr(M)':>8} {'Krn(M)':>7} {'ms':>7} {'Ins(M)':>8} {'BrMisp(K)':>9} {'Faults':>7} {'Delta%':>8}")
rad_tot = {a_name: [0.0]*5, b_name: [0.0]*5}
for wl in wls:
    if wl not in data:
        continue
    a_tot = med(data[wl][a_name], "cycles:u") + med(data[wl][a_name], "cycles:k")
    for bn in (a_name, b_name):
        rows = data[wl][bn]
        cu = med(rows, "cycles:u")
        ck = med(rows, "cycles:k")
        ct = cu + ck
        ms = med(rows, "task-clock")
        ins = med(rows, "instructions:u")
        bm = med(rows, "branch-misses:u")
        pf = med(rows, "page-faults")
        delta = "" if bn == a_name else f"{(ct - a_tot) / a_tot * 100:+.2f}%"
        print(f"{wl:<23} {bn:<8} {ct/1e6:9.2f} {cu/1e6:8.2f} {ck/1e6:7.2f} {ms:7.2f} {ins/1e6:8.2f} {bm/1e3:9.1f} {pf:7.0f} {delta:>8}")
        if wl.startswith("rad_"):
            rad_tot[bn][0] += ct; rad_tot[bn][1] += cu; rad_tot[bn][2] += ck; rad_tot[bn][3] += ms; rad_tot[bn][4] += pf
a_rt = rad_tot[a_name][0]
for bn in (a_name, b_name):
    ct, cu, ck, ms, pf = rad_tot[bn]
    delta = "" if bn == a_name else f"{(ct - a_rt) / a_rt * 100:+.2f}%"
    print(f"{'RAD_5_SUM':<23} {bn:<8} {ct/1e6:9.2f} {cu/1e6:8.2f} {ck/1e6:7.2f} {ms:7.2f} {'':>8} {'':>9} {pf:7.0f} {delta:>8}")
PY
