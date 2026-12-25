#!/usr/bin/env bash
set -euo pipefail

WORK="$HOME/buster-fast-bench/6357-agy"
export PATH="$(BUSTER_SOURCE_ROOT="$WORK/head" "$HOME/.cache/buster/ci-tools/session-toolchain" stage):$PATH"
CLANG="$(command -v clang)"
LLVM_BIN="$(dirname "$CLANG")"
export PATH="$LLVM_BIN:$PATH"

SQL_DIR="$HOME/buster-fast-bench/6249-equiv/src/sqlite"
LUA_SRC="$HOME/buster-fast-bench/6249-equiv/src/lua"
OUT="$WORK/align_ab"
mkdir -p "$OUT/bin" "$OUT/links" "$OUT/raw"

PADS=(0 528 1056 1584 2112 2640 3168 3696)
ARMS=(base both sw_only small_only off)
MODE="${1:-build}"

build_all() {
    echo "base=$(git -C "$WORK/base" rev-parse --short HEAD)"
    echo "head=$(git -C "$WORK/head" rev-parse --short HEAD)"
    echo "clang=$("$CLANG" --version | head -n 1)"

    # Create temporary patched copy of head for compile-time switch of alignment policy
    rm -rf "$WORK/head_var"
    cp -a "$WORK/head" "$WORK/head_var"
    python3 - "$WORK/head_var/src/buster/compiler/c_wavefront_opt_emit.c" <<'PY'
import sys
p = sys.argv[1]
s = open(p).read()
# Replace the two policy lines with BUSTER_WF_ALIGN_MODE guards:
# 0 = both (default), 1 = sw_only, 2 = small_only, 3 = off
old_call = """        if (e.refused == NULL && (fn->flags & BUSTER_WF_IR_FN_ACYCLIC) == 0u)
        {
            wf_ke_collect_aligns(&e, arena, tables, out);
        }"""
new_call = """#if !defined(BUSTER_WF_ALIGN_MODE) || BUSTER_WF_ALIGN_MODE != 3
        if (e.refused == NULL && (fn->flags & BUSTER_WF_IR_FN_ACYCLIC) == 0u
#if defined(BUSTER_WF_ALIGN_MODE) && BUSTER_WF_ALIGN_MODE == 1
            && tables != 0u
#endif
        )
        {
            wf_ke_collect_aligns(&e, arena, tables, out);
        }
#endif"""
assert old_call in s, "old_call not found"
s = s.replace(old_call, new_call, 1)

old_cond = "if (is_sw || end_op - start_op <= 20u)"
new_cond = """#if defined(BUSTER_WF_ALIGN_MODE) && BUSTER_WF_ALIGN_MODE == 1
                        if (is_sw)
#elif defined(BUSTER_WF_ALIGN_MODE) && BUSTER_WF_ALIGN_MODE == 2
                        if (end_op - start_op <= 20u)
#else
                        if (is_sw || end_op - start_op <= 20u)
#endif"""
assert old_cond in s, "old_cond not found"
s = s.replace(old_cond, new_cond, 1)

old_sw_emit = """                                dst_buf[count] = is_sw ? (WfOptEncAlign){"""
new_sw_emit = """#if defined(BUSTER_WF_ALIGN_MODE) && BUSTER_WF_ALIGN_MODE == 2
                                dst_buf[count] = false ? (WfOptEncAlign){
#else
                                dst_buf[count] = is_sw ? (WfOptEncAlign){
#endif"""
assert old_sw_emit in s, "old_sw_emit not found"
s = s.replace(old_sw_emit, new_sw_emit, 1)

open(p, "w").write(s)
PY

    for arm in "${ARMS[@]}"; do
        if [ "$arm" = "base" ]; then
            repo="$WORK/base"
            extra=""
        else
            repo="$WORK/head_var"
            case "$arm" in
                both) extra="-DBUSTER_WF_ALIGN_MODE=0" ;;
                sw_only) extra="-DBUSTER_WF_ALIGN_MODE=1" ;;
                small_only) extra="-DBUSTER_WF_ALIGN_MODE=2" ;;
                off) extra="-DBUSTER_WF_ALIGN_MODE=3" ;;
            esac
        fi
        host_flags="$(cd "$repo" && BUSTER_HOST_ARCH=znver5 ./build.sh print-host-flags | tr '\0' ' ')"
        comp_flags="$(awk '/^buster-wf-opt compile /{for(i=3;i<=NF;i++) printf "%s ", $i}' "$repo/tools/wavefront/drivers.flags")"
        link_flags="$(awk '/^buster-wf-opt link /{for(i=3;i<=NF;i++) printf "%s ", $i}' "$repo/tools/wavefront/drivers.flags")"
        "$CLANG" $host_flags $comp_flags $extra -Wno-unused-function -Wno-unused-but-set-variable -I"$repo/src" -c "$repo/tools/wavefront/wf_opt_cc.c" -o "$OUT/bin/wf_opt_${arm}.o"
        "$CLANG" "$OUT/bin/wf_opt_${arm}.o" -o "$OUT/bin/buster-wf-opt-${arm}" $link_flags
        rm -f "$OUT/bin/wf_opt_${arm}.o"
    done

    cat > "$OUT/loop6228.c" <<'EOF'
#include <stdint.h>
#include <stdio.h>
__attribute__((noinline))
uint64_t hot_sum(const uint64_t* a, uint64_t n) {
    uint64_t acc = 0;
    for (uint64_t i = 0; i < n; i++) {
        acc = (acc + a[i]) ^ (acc >> 3);
    }
    return acc;
}
static uint64_t buf[4096];
int main(void) {
    for (uint64_t i = 0; i < 4096; i++) buf[i] = i * 2654435761ULL + 17ULL;
    uint64_t total = 0;
    for (int rep = 0; rep < 20000; rep++) total ^= hot_sum(buf, 4096);
    printf("%llu\n", (unsigned long long)total);
    return 0;
}
EOF

    LUA_FILES=()
    for f in "$LUA_SRC"/*.c; do
        b="$(basename "$f")"
        case "$b" in luac.c|onelua.c) continue ;; esac
        LUA_FILES+=("$b")
    done

    for arm in "${ARMS[@]}"; do
        cc="$OUT/bin/buster-wf-opt-$arm"
        od="$OUT/obj_$arm"
        mkdir -p "$od/lua"
        "$cc" -O2 -w -I"$SQL_DIR" -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION -c "$SQL_DIR/sqlite3.c" -o "$od/sqlite3.o"
        "$cc" -O2 -w -I"$SQL_DIR" -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION -c "$SQL_DIR/shell.c" -o "$od/shell.o"
        for b in "${LUA_FILES[@]}"; do
            "$cc" -O2 -w -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX -c "$LUA_SRC/$b" -o "$od/lua/${b%.c}.o"
        done
        "$cc" -O2 -c "$OUT/loop6228.c" -o "$od/loop6228.o"
    done

    for p in "${PADS[@]}"; do
        cat > "$OUT/links/pad_${p}.s" <<EOF
.section .text,"ax",@progbits
.globl wf_rt_pad_${p}
wf_rt_pad_${p}:
.space ${p}, 0x90
EOF
        "$CLANG" -c "$OUT/links/pad_${p}.s" -o "$OUT/links/pad_${p}.o"
        for arm in "${ARMS[@]}"; do
            "$CLANG" -no-pie "$OUT/links/pad_${p}.o" "$OUT/obj_$arm/sqlite3.o" "$OUT/obj_$arm/shell.o" -lm -ldl -lpthread -o "$OUT/links/sqlite3_${arm}_p${p}"
            "$CLANG" -no-pie "$OUT/links/pad_${p}.o" "$OUT/obj_$arm/lua/"*.o -lm -ldl -o "$OUT/links/lua_${arm}_p${p}"
            "$CLANG" -no-pie "$OUT/links/pad_${p}.o" "$OUT/obj_$arm/loop6228.o" -o "$OUT/links/loop6228_${arm}_p${p}"
        done
    done

    cat > "$OUT/bench.sql" <<'EOF'
CREATE TABLE t1(id INTEGER PRIMARY KEY, k INTEGER, v INTEGER, grp INTEGER);
CREATE TABLE t2(id INTEGER PRIMARY KEY, k INTEGER, w INTEGER);
WITH RECURSIVE cnt(x) AS (SELECT 1 UNION ALL SELECT x+1 FROM cnt WHERE x<25000)
INSERT INTO t1 SELECT x, (x*2654435761) & 65535, (x*17) % 997, x % 64 FROM cnt;
WITH RECURSIVE cnt(x) AS (SELECT 1 UNION ALL SELECT x+1 FROM cnt WHERE x<25000)
INSERT INTO t2 SELECT x, (x*2654435761) & 65535, (x*31) % 991 FROM cnt;
CREATE INDEX idx_t1_k ON t1(k);
CREATE INDEX idx_t2_k ON t2(k);
SELECT t1.grp, COUNT(*), SUM(t1.v + t2.w), MIN(t1.v), MAX(t2.w)
FROM t1 JOIN t2 ON t1.k = t2.k
GROUP BY t1.grp
ORDER BY t1.grp;
EOF
    cat > "$OUT/sieve.lua" <<'EOF'
local function sieve(n)
    local is_p = {}
    for i = 2, n do is_p[i] = true end
    local cnt = 0
    for i = 2, n do
        if is_p[i] then
            cnt = cnt + 1
            for j = i * i, n, i do is_p[j] = false end
        end
    end
    return cnt
end
local tot = 0
for r = 1, 25 do tot = tot + sieve(40000) end
print(tot)
EOF

    # Check stdout parity & print sizes/aligns
    "$OUT/links/sqlite3_base_p0" < "$OUT/bench.sql" > "$OUT/raw/sql_base.out"
    "$OUT/links/lua_base_p0" "$OUT/sieve.lua" > "$OUT/raw/lua_base.out"
    "$OUT/links/loop6228_base_p0" > "$OUT/raw/l6228_base.out"
    for arm in both sw_only small_only off; do
        "$OUT/links/sqlite3_${arm}_p0" < "$OUT/bench.sql" > "$OUT/raw/sql_${arm}.out"
        cmp -s "$OUT/raw/sql_base.out" "$OUT/raw/sql_${arm}.out"
        "$OUT/links/lua_${arm}_p0" "$OUT/sieve.lua" > "$OUT/raw/lua_${arm}.out"
        cmp -s "$OUT/raw/lua_base.out" "$OUT/raw/lua_${arm}.out"
        "$OUT/links/loop6228_${arm}_p0" > "$OUT/raw/l6228_${arm}.out"
        cmp -s "$OUT/raw/l6228_base.out" "$OUT/raw/l6228_${arm}.out"
    done
    echo "ALL 5 ARMS OUTPUT PARITY: MATCH"
    python3 - "$OUT" <<'PY'
import hashlib, subprocess, sys
out = sys.argv[1]
arms = ["base", "both", "sw_only", "small_only", "off"]
def info(p):
    r = subprocess.check_output(["readelf", "-W", "-S", p], text=True)
    for line in r.splitlines():
        if " .text " in line:
            parts = line.split()
            # [Nr] Name Type Addr Off Size ES Flg Lk Inf Al
            idx = parts.index(".text")
            size = int(parts[idx+4], 16)
            al = int(parts[idx+9])
            sha = hashlib.sha256(open(p, "rb").read()).hexdigest()[:12]
            return size, al, sha
    return 0, 0, ""
print("unit\tarm\ttext_bytes\talign\tsha12")
for unit in ["sqlite3.o", "shell.o", "lua/lvm.o", "loop6228.o"]:
    for arm in arms:
        sz, al, sha = info(f"{out}/obj_{arm}/{unit}")
        print(f"{unit}\t{arm}\t{sz}\t{al}\t{sha}")
PY
}

measure_suite() {
    local suite="$1"
    python3 - "$OUT" "$suite" <<'PY'
import json, statistics, subprocess, sys
out, suite = sys.argv[1], sys.argv[2]
arms = ["base", "both", "sw_only", "small_only", "off"]
pads = [0, 528, 1056, 1584, 2112, 2640, 3168, 3696]
events = "cycles:u,instructions:u,branches:u,branch-misses:u"
mux = 0

def run_one(cmd):
    global mux
    p = subprocess.run(
        ["taskset", "-c", "2", "perf", "stat", "-j", "-e", events, "--", "bash", "-c", cmd],
        stdout=subprocess.DEVNULL, stderr=subprocess.PIPE, text=True, check=True
    )
    vals = {}
    for line in p.stderr.splitlines():
        line = line.strip()
        if not line.startswith("{"): continue
        obj = json.loads(line)
        pct = float(obj.get("event-runtime-percentage", obj.get("pcnt-running", 100.0)))
        if pct < 99.9: mux += 1
        vals[obj.get("event", "")] = float(obj["counter-value"])
    return vals

def mkcmd(arm, p):
    if suite == "sqlite3":
        return f"{out}/links/sqlite3_{arm}_p{p} < {out}/bench.sql"
    elif suite == "lua":
        return f"{out}/links/lua_{arm}_p{p} {out}/sieve.lua"
    elif suite == "loop6228":
        return f"{out}/links/loop6228_{arm}_p{p}"
    raise ValueError(suite)

rounds = 2
res = {arm: [] for arm in arms}
print(f"=== {suite} (8 pads x {rounds} symmetric rounds, mux check) ===")
print("pad\t" + "\t".join(f"{a}_cyc" for a in arms) + "\t" + "\t".join(f"{a}/base" for a in arms[1:]))
for p in pads:
    samples = {a: [] for a in arms}
    for r in range(rounds):
        order = arms if (r % 2 == 0) else list(reversed(arms))
        for a in order:
            samples[a].append(run_one(mkcmd(a, p))["cycles:u"])
    med = {a: statistics.median(samples[a]) for a in arms}
    for a in arms:
        res[a].append(med[a])
    ratios = [med[a] / med["base"] for a in arms[1:]]
    print(f"p{p}\t" + "\t".join(f"{med[a]:.0f}" for a in arms) + "\t" + "\t".join(f"{r:.4f}" for r in ratios))

print(f"--- {suite} SUMMARY (mux={mux}) ---")
for a in arms[1:]:
    ratios = [res[a][i] / res["base"][i] for i in range(len(pads))]
    print(f"  {a:10s}: mean={statistics.mean(ratios):.4f} median={statistics.median(ratios):.4f} min={min(ratios):.4f} max={max(ratios):.4f}")
PY
}

measure_compile() {
    python3 - "$OUT" "$SQL_DIR" <<'PY'
import json, statistics, subprocess, sys
out, sql_dir = sys.argv[1], sys.argv[2]
arms = ["base", "both", "sw_only", "small_only", "off"]
events = "cycles:u,instructions:u,branches:u,branch-misses:u"
mux = 0
def run_one(cmd):
    global mux
    p = subprocess.run(
        ["taskset", "-c", "2", "perf", "stat", "-j", "-e", events, "--", "bash", "-c", cmd],
        stdout=subprocess.DEVNULL, stderr=subprocess.PIPE, text=True, check=True
    )
    vals = {}
    for line in p.stderr.splitlines():
        line = line.strip()
        if not line.startswith("{"): continue
        obj = json.loads(line)
        pct = float(obj.get("event-runtime-percentage", obj.get("pcnt-running", 100.0)))
        if pct < 99.9: mux += 1
        vals[obj.get("event", "")] = float(obj["counter-value"])
    return vals

for corpus in ["sqlite3.c", "shell.c"]:
    samples = {a: [] for a in arms}
    for r in range(6):
        order = arms if (r % 2 == 0) else list(reversed(arms))
        for a in order:
            cmd = f"{out}/bin/buster-wf-opt-{a} -O2 -w -I{sql_dir} -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION -c {sql_dir}/{corpus} -o /tmp/c6357_{a}.o"
            samples[a].append(run_one(cmd))
    print(f"=== compile {corpus} (6 symmetric rounds, p0, mux={mux}) ===")
    bcyc = statistics.median(x["cycles:u"] for x in samples["base"])
    for a in arms:
        cyc = statistics.median(x["cycles:u"] for x in samples[a])
        ins = statistics.median(x["instructions:u"] for x in samples[a])
        bm = statistics.median(x["branch-misses:u"] for x in samples[a])
        print(f"  {a:10s}: cyc={cyc:11.0f} ({cyc/bcyc:.4f}) ins={ins:11.0f} bmiss={bm:9.0f}")
subprocess.run("rm -f /tmp/c6357_*.o", shell=True)
PY
}

case "$MODE" in
    build) build_all ;;
    sqlite3) measure_suite sqlite3 ;;
    lua) measure_suite lua ;;
    loop6228) measure_suite loop6228 ;;
    compile) measure_compile ;;
esac
