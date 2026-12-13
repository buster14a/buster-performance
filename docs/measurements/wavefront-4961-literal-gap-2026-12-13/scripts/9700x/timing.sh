#!/usr/bin/env bash
# usage: timing.sh BASE_CC FIX_CC OUT ROUNDS -- alternating single-process compiles of sqlite3.c, raddbg_main.c, Lua's
# 33 units and musl's 1,336 units (one batch each), pinned to CPU 2, perf stat instructions:u and cycles:u per run
set -uo pipefail
base="$1"; fix="$2"; out="$3"; rounds="$4"; W=$HOME/buster-fast-bench/4961-erff-claude
C=/var/lib/buster-9700x/corpora/preprocessor-391e729af658; M=$C/libc/musl
LUA=$HOME/buster-fast-bench/wf-m1/corpora/lua-5.4.8/src
RAD=$HOME/buster-fast-bench/wf-vs-tape-agy/rad/raddebugger-tape-5b0d5f6/raddebugger/build
S=$(mktemp -d /dev/shm/claude4961t.XXXXXX); trap 'rm -rf "$S"' EXIT
cp --reflink=never "$base" "$S/base"; cp --reflink=never "$fix" "$S/fix"; sync
rm -rf "$out"; mkdir -p "$out"
cat /proc/loadavg > "$out/loadavg-before.txt"; ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head > "$out/ps-before.txt"
MUSL="-c -w -std=c99 -nostdinc -ffreestanding -D_XOPEN_SOURCE=700 -I$M/arch/x86_64 -I$M/arch/generic -I$C/musl-generated/obj/src/internal -I$M/src/include -I$M/src/internal -I$C/musl-generated/obj/include -I$M/include $(cat $W/musl.files)"
LUAF="-c -w -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX $(ls $LUA/*.c | grep -v /luac.c)"
RADF="-c -w -DBUILD_DEBUG=1 -D_GNU_SOURCE -D_USE_MATH_DEFINES -Dstrdup=_strdup -Dgnu_printf=printf -DLNX_WM_ICON=1 -DBUILD_GIT_HASH=\"5b0d5f6\" -DBUILD_GIT_HASH_FULL=5b0d5f67a46af5fffa52322e95a116dabf393103 -nostdinc -I../src -I../local -I../../headers/gui/freetype2 -I../../headers/gui/libpng16 -isystem ../../headers/gui -isystem ../../headers/clang -isystem ../../headers/system ../src/raddbg/raddbg_main.c -o $S/rad.o"
mkdir -p "$S/w"
for r in $(seq 1 "$rounds"); do
  for arm in base fix; do
    (cd "$S/w" && perf stat -x, -e instructions:u,cycles:u -o "$out/sqlite.$arm.$r" taskset -c 2 "$S/$arm" -c -w -I$C/sqlite $C/sqlite/sqlite3.c -o "$S/s.o")
    (cd "$RAD" && perf stat -x, -e instructions:u,cycles:u -o "$out/rad.$arm.$r" taskset -c 2 "$S/$arm" $RADF)
    (cd "$S/w" && perf stat -x, -e instructions:u,cycles:u -o "$out/lua.$arm.$r" taskset -c 2 "$S/$arm" $LUAF)
    (cd "$S/w" && perf stat -x, -e instructions:u,cycles:u -o "$out/musl.$arm.$r" taskset -c 2 "$S/$arm" $MUSL)
  done
done
cat /proc/loadavg > "$out/loadavg-after.txt"; ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head > "$out/ps-after.txt"
python3 - "$out" "$rounds" <<'PY'
import sys, statistics
out, rounds = sys.argv[1], int(sys.argv[2])
for case in ("sqlite", "rad", "lua", "musl"):
    row = []
    for arm in ("base", "fix"):
        ins, cyc = [], []
        for r in range(1, rounds + 1):
            for line in open("%s/%s.%s.%d" % (out, case, arm, r)):
                p = line.strip().split(",")
                if len(p) > 3 and p[2].startswith("instructions"): ins.append(float(p[0]))
                if len(p) > 3 and p[2].startswith("cycles"): cyc.append(float(p[0]))
        row.append((statistics.median(ins), statistics.median(cyc), min(cyc)))
    (bi, bc, bm), (fi, fc, fm) = row
    print("%-6s instructions base %.0f fix %.0f (%+.0f, %+.4f%%) | cycles median base %.0f fix %.0f (%+.2f%%) | min base %.0f fix %.0f"
          % (case, bi, fi, fi - bi, 100.0 * (fi - bi) / bi, bc, fc, 100.0 * (fc - bc) / bc, bm, fm))
PY
