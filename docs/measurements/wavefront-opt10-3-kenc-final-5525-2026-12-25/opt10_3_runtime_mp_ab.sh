#!/usr/bin/env bash
# Paired multi-placement runtime A/B + cold p0 Zen 5 counter script for #5525 (PR #6357).
# Compares final head (6a3d00c0) vs current main base (5480b861) on Ryzen 7 9700X.
# Strictly <= 4 perf stat events per pass (zero multiplexing), symmetric ABBA interleaving,
# 8 code placements (0, 528, 1056, 1584, 2112, 2640, 3168, 3696 B) for SQLite 3 and Lua 5.4.8.
set -euo pipefail

WORK="${WORK:-$HOME/buster-fast-bench/5525-antigravity}"
if [ -x "$HOME/.cache/buster/ci-tools/session-toolchain" ]; then
    export PATH="$(BUSTER_SOURCE_ROOT="$WORK/repo" "$HOME/.cache/buster/ci-tools/session-toolchain" stage):$PATH"
fi
CLANG="${CLANG:-$(command -v clang)}"
LLVM_BIN="$(dirname "$CLANG")"
export PATH="$LLVM_BIN:$PATH"

OUT="$WORK/runtime_ab"
mkdir -p "$OUT/bin" "$OUT/obj_base" "$OUT/obj_head" "$OUT/links" "$OUT/raw"

MODE="${1:-all}"

# Locate default corpora (matching pinned wavefront-inputs on benchpress)
SQL_DIR="${SQL_DIR:-$HOME/buster-fast-bench/6293-agy/wf-inputs/corpus/sqlite3}"
if [ ! -f "$SQL_DIR/sqlite3.c" ]; then
    SQL_DIR="$(find "$HOME/buster-fast-bench" "$HOME" -maxdepth 4 -name sqlite3.c -printf '%h\n' 2>/dev/null | head -n 1)"
fi
LUA_SRC="${LUA_SRC:-$HOME/buster-fast-bench/6293-agy/wf-inputs/lua/src}"
if [ ! -f "$LUA_SRC/lvm.c" ]; then
    LUA_SRC="$(find "$HOME/buster-fast-bench" "$HOME" -maxdepth 4 -name lvm.c -printf '%h\n' 2>/dev/null | head -n 1)"
fi
LUA_SCRIPTS="${LUA_SCRIPTS:-$(dirname "$LUA_SRC")/scripts}"

PADS=(0 528 1056 1584 2112 2640 3168 3696)

build_stage() {
    echo "=== Preparing base & head buster-wf-opt and target -O2 objects ==="
    echo "SQL_DIR=$SQL_DIR"
    echo "LUA_SRC=$LUA_SRC"
    SWEEP_DIR="${SWEEP_DIR:-$HOME/buster-fast-bench/agy-5525-sweep-b1111fa2bc4cfec5}"
    for arm in base head; do
        if [ -x "$SWEEP_DIR/$arm/p0/buster-wf-cc" ]; then
            cp "$SWEEP_DIR/$arm/p0/buster-wf-cc" "$OUT/bin/buster-wf-opt-${arm}"
            chmod +x "$OUT/bin/buster-wf-opt-${arm}"
            echo "Copied prebuilt p0 driver for $arm from $SWEEP_DIR/$arm/p0/buster-wf-cc"
        elif [ -x "$SWEEP_DIR/$arm/p0/x" ]; then
            cp "$SWEEP_DIR/$arm/p0/x" "$OUT/bin/buster-wf-opt-${arm}"
            chmod +x "$OUT/bin/buster-wf-opt-${arm}"
            echo "Copied prebuilt p0 driver for $arm from $SWEEP_DIR/$arm/p0/x"
        else
            repo="$WORK/$arm"
            host_flags="$(cd "$repo" && BUSTER_HOST_ARCH=znver5 ./build.sh print-host-flags)"
            comp_flags="$(awk '/^buster-wf-opt compile /{for(i=3;i<=NF;i++) printf "%s ", $i}' "$repo/tools/wavefront/drivers.flags")"
            link_flags="$(awk '/^buster-wf-opt link /{for(i=3;i<=NF;i++) printf "%s ", $i}' "$repo/tools/wavefront/drivers.flags")"
            "$CLANG" $host_flags $comp_flags -I"$repo/src" -c "$repo/tools/wavefront/wf_opt_cc.c" -o "$OUT/bin/wf_opt_${arm}.o"
            "$CLANG" "$OUT/bin/wf_opt_${arm}.o" -o "$OUT/bin/buster-wf-opt-${arm}" $link_flags
            rm -f "$OUT/bin/wf_opt_${arm}.o"
        fi
    done

    # Compile SQLite (-O2)
    for arm in base head; do
        cc="$OUT/bin/buster-wf-opt-$arm"
        od="$OUT/obj_$arm"
        "$cc" -O2 -w -I"$SQL_DIR" -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION -c "$SQL_DIR/sqlite3.c" -o "$od/sqlite3.o"
        "$cc" -O2 -w -I"$SQL_DIR" -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION -c "$SQL_DIR/shell.c" -o "$od/shell.o"
    done

    # Compile Lua 5.4.8 (33u, -O2)
    LUA_FILES=()
    for f in "$LUA_SRC"/*.c; do
        b="$(basename "$f")"
        case "$b" in
            luac.c|onelua.c) continue ;;
        esac
        LUA_FILES+=("$b")
    done
    for arm in base head; do
        cc="$OUT/bin/buster-wf-opt-$arm"
        od="$OUT/obj_$arm/lua"
        mkdir -p "$od"
        for b in "${LUA_FILES[@]}"; do
            "$cc" -O2 -w -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX -c "$LUA_SRC/$b" -o "$od/${b%.c}.o"
        done
    done

    # Compile #6228 tight loop benchmark (-O2)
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
    for arm in base head; do
        "$OUT/bin/buster-wf-opt-$arm" -O2 -c "$OUT/loop6228.c" -o "$OUT/obj_$arm/loop6228.o"
    done

    # Record object .text sizes and SHA-256 hashes (distinct from program outputs)
    python3 - "$OUT" > "$OUT/object_sizes.tsv" <<'PY'
import glob, hashlib, os, subprocess, sys
out = sys.argv[1]
def text_size(path):
    r = subprocess.check_output(["llvm-objdump", "-h", path], text=True)
    for line in r.splitlines():
        parts = line.split()
        if len(parts) >= 3 and parts[1] == ".text":
            return int(parts[2], 16)
    return 0
def sha256(path):
    return hashlib.sha256(open(path, "rb").read()).hexdigest()[:16]
print("unit\tbase_text_bytes\thead_text_bytes\tdelta_bytes\tdelta_pct\tbase_sha16\thead_sha16\tobj_bytes_equal")
items = [
    ("sqlite3.o", f"{out}/obj_base/sqlite3.o", f"{out}/obj_head/sqlite3.o"),
    ("shell.o", f"{out}/obj_base/shell.o", f"{out}/obj_head/shell.o"),
    ("lua/lvm.o", f"{out}/obj_base/lua/lvm.o", f"{out}/obj_head/lua/lvm.o"),
    ("loop6228.o", f"{out}/obj_base/loop6228.o", f"{out}/obj_head/loop6228.o"),
]
for name, bp, hp in items:
    bs, hs = text_size(bp), text_size(hp)
    pct = 100.0 * (hs - bs) / bs if bs else 0.0
    bsha, hsha = sha256(bp), sha256(hp)
    print(f"{name}\t{bs}\t{hs}\t{hs-bs:+d}\t{pct:+.3f}%\t{bsha}\t{hsha}\t{bsha == hsha}")
bs_lua = sum(text_size(p) for p in sorted(glob.glob(f"{out}/obj_base/lua/*.o")))
hs_lua = sum(text_size(p) for p in sorted(glob.glob(f"{out}/obj_head/lua/*.o")))
pct_lua = 100.0 * (hs_lua - bs_lua) / bs_lua
print(f"lua_33u_total\t{bs_lua}\t{hs_lua}\t{hs_lua-bs_lua:+d}\t{pct_lua:+.3f}%\t-\t-\tFalse")
PY
    cat "$OUT/object_sizes.tsv"

    # Build 8 placement padding stubs and link SQLite, Lua, and loop6228 for every placement
    for p in "${PADS[@]}"; do
        cat > "$OUT/links/pad_${p}.s" <<EOF
.section .text,"ax",@progbits
.globl wf_rt_pad_${p}
wf_rt_pad_${p}:
.space ${p}, 0x90
EOF
        "$CLANG" -c "$OUT/links/pad_${p}.s" -o "$OUT/links/pad_${p}.o"
        for arm in base head; do
            "$CLANG" -no-pie "$OUT/links/pad_${p}.o" "$OUT/obj_$arm/sqlite3.o" "$OUT/obj_$arm/shell.o" -lm -ldl -lpthread -o "$OUT/links/sqlite3_${arm}_p${p}"
            "$CLANG" -no-pie "$OUT/links/pad_${p}.o" "$OUT/obj_$arm/lua/"*.o -lm -ldl -o "$OUT/links/lua_${arm}_p${p}"
            "$CLANG" -no-pie "$OUT/links/pad_${p}.o" "$OUT/obj_$arm/loop6228.o" -o "$OUT/links/loop6228_${arm}_p${p}"
        done
    done

    # Prepare SQLite 25k-row + join + group-by SQL script and Lua sieve script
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

    # Verify byte-for-byte PROGRAM OUTPUT equality (stdout/results) across base and head
    "$OUT/links/sqlite3_base_p0" < "$OUT/bench.sql" > "$OUT/raw/sql_base.out"
    "$OUT/links/sqlite3_head_p0" < "$OUT/bench.sql" > "$OUT/raw/sql_head.out"
    cmp -s "$OUT/raw/sql_base.out" "$OUT/raw/sql_head.out" && echo "PROGRAM_OUTPUT_SQLITE=MATCH"
    "$OUT/links/lua_base_p0" "$OUT/sieve.lua" > "$OUT/raw/lua_base.out"
    "$OUT/links/lua_head_p0" "$OUT/sieve.lua" > "$OUT/raw/lua_head.out"
    cmp -s "$OUT/raw/lua_base.out" "$OUT/raw/lua_head.out" && echo "PROGRAM_OUTPUT_LUA_SIEVE=MATCH"
    if [ -d "$LUA_SCRIPTS" ]; then
        for sc in arithmetic calls closures strings tables; do
            if [ -f "$LUA_SCRIPTS/$sc.lua" ]; then
                "$OUT/links/lua_base_p0" "$LUA_SCRIPTS/$sc.lua" > "$OUT/raw/lua_${sc}_base.out"
                "$OUT/links/lua_head_p0" "$LUA_SCRIPTS/$sc.lua" > "$OUT/raw/lua_${sc}_head.out"
                cmp -s "$OUT/raw/lua_${sc}_base.out" "$OUT/raw/lua_${sc}_head.out"
            fi
        done
        echo "PROGRAM_OUTPUT_LUA_5SCRIPTS=MATCH"
    fi
    "$OUT/links/loop6228_base_p0" > "$OUT/raw/l6228_base.out"
    "$OUT/links/loop6228_head_p0" > "$OUT/raw/l6228_head.out"
    cmp -s "$OUT/raw/l6228_base.out" "$OUT/raw/l6228_head.out" && echo "PROGRAM_OUTPUT_LOOP6228=MATCH"
}

run_perf_pair() {
    # Args: name rounds cmd_base_fmt cmd_head_fmt (with {P} replaced by pad)
    python3 - "$OUT" "$@" <<'PY'
import json, math, statistics, subprocess, sys
out, name, rounds_s, base_tpl, head_tpl = sys.argv[1], sys.argv[2], sys.argv[3], sys.argv[4], sys.argv[5]
rounds = int(rounds_s)
pads = [0, 528, 1056, 1584, 2112, 2640, 3168, 3696]
events = "cycles:u,instructions:u,branches:u,branch-misses:u"
mux_rows = 0

def run_one(cmd):
    global mux_rows
    p = subprocess.run(
        ["taskset", "-c", "2", "perf", "stat", "-j", "-e", events, "--", "bash", "-c", cmd],
        stdout=subprocess.DEVNULL, stderr=subprocess.PIPE, text=True, check=True
    )
    vals = {}
    for line in p.stderr.splitlines():
        line = line.strip()
        if not line.startswith("{"):
            continue
        obj = json.loads(line)
        ev = obj.get("event", "")
        pct = float(obj.get("event-runtime-percentage", obj.get("pcnt-running", 100.0)))
        if pct < 99.9:
            mux_rows += 1
        vals[ev] = float(obj["counter-value"])
    return vals

tsv_path = f"{out}/{name}_mp.tsv"
rows = []
with open(tsv_path, "w") as f:
    f.write("pad\tbase_sym_addr\thead_sym_addr\tbase_cyc\thead_cyc\tratio\tbase_ins\thead_ins\tbase_bmiss\thead_bmiss\n")
    for p in pads:
        bc = base_tpl.replace("{P}", str(p))
        hc = head_tpl.replace("{P}", str(p))
        # Find main hot symbol address
        def sym_addr(arm):
            binp = f"{out}/links/{name}_{arm}_p{p}"
            sym = "sqlite3VdbeExec" if name == "sqlite3" else ("luaV_execute" if name == "lua" else "hot_sum")
            r = subprocess.run(["nm", "-n", binp], capture_output=True, text=True)
            for ln in r.stdout.splitlines():
                parts = ln.split()
                if len(parts) >= 3 and parts[2] == sym:
                    return "0x" + parts[0][-6:]
            return "-"
        ba, ha = sym_addr("base"), sym_addr("head")
        # Warmup 1 each
        run_one(bc)
        run_one(hc)
        b_list, h_list = [], []
        for _ in range(rounds):
            b_list.append(run_one(bc))
            h_list.append(run_one(hc))
            h_list.append(run_one(hc))
            b_list.append(run_one(bc))
        b_cyc = statistics.median(x["cycles:u"] for x in b_list)
        h_cyc = statistics.median(x["cycles:u"] for x in h_list)
        b_ins = statistics.median(x["instructions:u"] for x in b_list)
        h_ins = statistics.median(x["instructions:u"] for x in h_list)
        b_bm = statistics.median(x["branch-misses:u"] for x in b_list)
        h_bm = statistics.median(x["branch-misses:u"] for x in h_list)
        ratio = h_cyc / b_cyc
        rows.append((p, b_cyc, h_cyc, ratio, b_ins, h_ins, b_bm, h_bm))
        f.write(f"p{p}\t{ba}\t{ha}\t{b_cyc:.0f}\t{h_cyc:.0f}\t{ratio:.4f}\t{b_ins:.0f}\t{h_ins:.0f}\t{b_bm:.0f}\t{h_bm:.0f}\n")
    ratios = [r[3] for r in rows]
    geomean = math.exp(sum(math.log(x) for x in ratios) / len(ratios))
    mean = statistics.mean(ratios)
    med = statistics.median(ratios)
    summary = f"[{name}] 8-placement paired ABBA ({rounds}x2={rounds*2} runs/arm/pad, mux={mux_rows}): mean={mean:.4f} geomean={geomean:.4f} median={med:.4f} min={min(ratios):.4f} max={max(ratios):.4f}"
    print(summary)
    with open(f"{out}/{name}_summary.txt", "w") as sf:
        sf.write(summary + "\n")
    if mux_rows != 0:
        sys.exit(2)
PY
    cat "$OUT/${1}_mp.tsv"
}

run_cold_p0() {
    python3 - "$OUT" "$SQL_DIR" <<'PY'
import json, statistics, subprocess, sys, time
out, sql_dir = sys.argv[1], sys.argv[2]
mux_rows = 0

def measure_pass(cc, src, out_o, events, rounds):
    global mux_rows
    cmd = [cc, "-O2", "-w", f"-I{sql_dir}", "-DSQLITE_THREADSAFE=0", "-DSQLITE_OMIT_LOAD_EXTENSION", "-c", src, "-o", out_o]
    res = []
    for _ in range(rounds):
        t0 = time.perf_counter()
        p = subprocess.run(["taskset", "-c", "2", "perf", "stat", "-j", "-e", events, "--"] + cmd,
                           stdout=subprocess.DEVNULL, stderr=subprocess.PIPE, text=True, check=True)
        dt_ms = (time.perf_counter() - t0) * 1000.0
        vals = {"wall_ms": dt_ms}
        for line in p.stderr.splitlines():
            line = line.strip()
            if not line.startswith("{"):
                continue
            obj = json.loads(line)
            pct = float(obj.get("event-runtime-percentage", obj.get("pcnt-running", 100.0)))
            if pct < 99.9:
                mux_rows += 1
            vals[obj.get("event", "")] = float(obj["counter-value"])
        res.append(vals)
    return res

ev_u = "cycles:u,instructions:u,branches:u,branch-misses:u"
ev_k = "cycles:k,page-faults"
rounds = 7
with open(f"{out}/cold_p0_counters.tsv", "w") as f:
    f.write("corpus\tarm\tcycles_u\tinsns_u\tbranches_u\tbmiss_u\tcycles_k\tpage_faults\twall_ms\n")
    for corpus in ("shell.c", "sqlite3.c"):
        src = f"{sql_dir}/{corpus}"
        # Warm page cache
        for arm in ("base", "head"):
            measure_pass(f"{out}/bin/buster-wf-opt-{arm}", src, f"{out}/raw/{corpus}.{arm}.o", ev_u, 1)
        bu, hu, bk, hk = [], [], [], []
        for _ in range(rounds):
            bu += measure_pass(f"{out}/bin/buster-wf-opt-base", src, f"{out}/raw/{corpus}.base.o", ev_u, 1)
            hu += measure_pass(f"{out}/bin/buster-wf-opt-head", src, f"{out}/raw/{corpus}.head.o", ev_u, 1)
            hu += measure_pass(f"{out}/bin/buster-wf-opt-head", src, f"{out}/raw/{corpus}.head.o", ev_u, 1)
            bu += measure_pass(f"{out}/bin/buster-wf-opt-base", src, f"{out}/raw/{corpus}.base.o", ev_u, 1)
        for _ in range(rounds):
            bk += measure_pass(f"{out}/bin/buster-wf-opt-base", src, f"{out}/raw/{corpus}.base.o", ev_k, 1)
            hk += measure_pass(f"{out}/bin/buster-wf-opt-head", src, f"{out}/raw/{corpus}.head.o", ev_k, 1)
            hk += measure_pass(f"{out}/bin/buster-wf-opt-head", src, f"{out}/raw/{corpus}.head.o", ev_k, 1)
            bk += measure_pass(f"{out}/bin/buster-wf-opt-base", src, f"{out}/raw/{corpus}.base.o", ev_k, 1)
        for arm, u, k in (("base", bu, bk), ("head", hu, hk)):
            cu = statistics.median(x["cycles:u"] for x in u)
            iu = statistics.median(x["instructions:u"] for x in u)
            bru = statistics.median(x["branches:u"] for x in u)
            bmu = statistics.median(x["branch-misses:u"] for x in u)
            ck = statistics.median(x["cycles:k"] for x in k)
            pf = statistics.median(x["page-faults"] for x in k)
            wm = statistics.median(x["wall_ms"] for x in u)
            f.write(f"{corpus}\t{arm}\t{cu:.0f}\t{iu:.0f}\t{bru:.0f}\t{bmu:.0f}\t{ck:.0f}\t{pf:.0f}\t{wm:.3f}\n")
print(f"[cold_p0] done, mux={mux_rows}")
if mux_rows != 0:
    sys.exit(2)
PY
    cat "$OUT/cold_p0_counters.tsv"
}

case "$MODE" in
    build) build_stage ;;
    sqlite) run_perf_pair sqlite3 3 "$OUT/links/sqlite3_base_p{P} < $OUT/bench.sql" "$OUT/links/sqlite3_head_p{P} < $OUT/bench.sql" ;;
    lua) run_perf_pair lua 3 "$OUT/links/lua_base_p{P} $OUT/sieve.lua" "$OUT/links/lua_head_p{P} $OUT/sieve.lua" ;;
    loop6228) run_perf_pair loop6228 4 "$OUT/links/loop6228_base_p{P}" "$OUT/links/loop6228_head_p{P}" ;;
    cold_p0) run_cold_p0 ;;
    hold1) build_stage && run_perf_pair loop6228 4 "$OUT/links/loop6228_base_p{P}" "$OUT/links/loop6228_head_p{P}" ;;
    hold2) run_perf_pair sqlite3 3 "$OUT/links/sqlite3_base_p{P} < $OUT/bench.sql" "$OUT/links/sqlite3_head_p{P} < $OUT/bench.sql" && run_perf_pair lua 3 "$OUT/links/lua_base_p{P} $OUT/sieve.lua" "$OUT/links/lua_head_p{P} $OUT/sieve.lua" ;;
    hold3) run_cold_p0 ;;
    *) echo "usage: $0 build|sqlite|lua|loop6228|cold_p0|hold1|hold2|hold3"; exit 1 ;;
esac
