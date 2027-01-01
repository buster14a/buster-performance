#!/bin/bash
set -euo pipefail
date -u --iso-8601=ns
ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head; cat /proc/loadavg
test -n "${BUSTER_9700X_HELD:-}"
grep -m1 "^model name" /proc/cpuinfo | grep -F 9700X
ROOT=~/buster-fast-bench/7187-readiness-6b37965b
OUT=$ROOT/neon/trial3
PROBE=$OUT/8pad-probe
TMP=$(mktemp -d /dev/shm/neon-t3-8p.XXXXXXXX)
trap 'rm -rf "$TMP"' EXIT

mkdir -p "$TMP/intdir"
for i in $(seq -w 0 15); do
    cp "$ROOT/int.c" "$TMP/intdir/i${i}.c"
done
ls "$TMP/intdir"/*.c | sort > "$TMP/int.list"
INT_SHA=$(sha256sum "$TMP/int.list" | awk '{print $1}')
CTEST_SHA=$(sha256sum "$ROOT/small/list" | awk '{print $1}')

printf "mode\tjob\tpad\tpair\tcand\tdelta\n"
for mode in O0 O2; do
    if [ "$mode" = O0 ]; then
        pfx=00
    else
        pfx=E2
    fi
    for job in int ctest; do
        if [ "$job" = int ]; then
            lst="$TMP/int.list"; sha="$INT_SHA"; cnt=16
        else
            lst="$ROOT/small/list"; sha="$CTEST_SHA"; cnt=220
        fi
        for pad in 0 528 1056 1584 2112 2640 3168 3696; do
            cp "$OUT/bins/pair/p$pad/buster-cc" "$TMP/b_pair_$pad"
            cp "$OUT/bins/cand/p$pad/buster-cc" "$TMP/b_cand_$pad"
            p_raw="$PROBE/${mode}-${job}-p${pad}-pair.raw"
            p_err="$PROBE/${mode}-${job}-p${pad}-pair.err"
            c_raw="$PROBE/${mode}-${job}-p${pad}-cand.raw"
            c_err="$PROBE/${mode}-${job}-p${pad}-cand.err"
            setarch x86_64 -R taskset -c 2 "$ROOT/tools/fault-child" \
                --bin "$TMP/b_pair_$pad" --list "$lst" --expect-list-sha256 "$sha" \
                --expect-count "$cnt" --out "$TMP/out.o" --prefix "$pfx" --verify --report-rusage \
                > "$p_raw" 2> "$p_err"
            setarch x86_64 -R taskset -c 2 "$ROOT/tools/fault-child" \
                --bin "$TMP/b_cand_$pad" --list "$lst" --expect-list-sha256 "$sha" \
                --expect-count "$cnt" --out "$TMP/out.o" --prefix "$pfx" --verify --report-rusage \
                > "$c_raw" 2> "$c_err"
            rm -f "$TMP/b_pair_$pad" "$TMP/b_cand_$pad"
            pm=$(awk '/^RUSAGE /{for(i=1;i<=NF;i++)if($i~/^child_per_file=/){sub(/.*=/,"",$i);print $i}}' "$p_err")
            cm=$(awk '/^RUSAGE /{for(i=1;i<=NF;i++)if($i~/^child_per_file=/){sub(/.*=/,"",$i);print $i}}' "$c_err")
            delta=$(awk -v p="$pm" -v c="$cm" 'BEGIN{printf "%+.4f", c-p}')
            printf "%s\t%s\t%4d\t%s\t%s\t%s\n" "$mode" "$job" "$pad" "$pm" "$cm" "$delta"
        done
    done
done

python3 - "$PROBE/O2-ctest-p0-pair.raw" "$PROBE/O2-ctest-p0-cand.raw" "$ROOT/small/list" <<'PY'
import sys
from pathlib import Path
pr, cr, lst = sys.argv[1:]
files = [Path(l.strip()) for l in open(lst)]
P = [int(l.split()[1]) for l in open(pr) if l.strip()]
C = [int(l.split()[1]) for l in open(cr) if l.strip()]
assert len(files) == len(P) == len(C) == 220
inc = [("#include" in f.read_text(errors="ignore")) for f in files]
for label, want in [("include", True), ("other  ", False)]:
    ds = [C[i] - P[i] for i in range(220) if inc[i] == want]
    print(f"O2 ctest p0 {label} ({len(ds)}): mean={sum(ds)/len(ds):+.4f} neg={sum(d<0 for d in ds)} zero={sum(d==0 for d in ds)} pos={sum(d>0 for d in ds)} min={min(ds)} max={max(ds)}")
worst = sorted([(C[i]-P[i], files[i].name, C[i], P[i]) for i in range(220)], reverse=True)[:8]
print("Worst 8:", worst)
PY
ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head; cat /proc/loadavg
date -u --iso-8601=ns
