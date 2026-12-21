#!/usr/bin/env bash
# Runs analyze_dyn.py on every profile and prints the summary table (lower/upper as % of all callgrind Ir).
# usage: analyze_all.sh PROG_DIR CG_DIR OUT_DIR
set -euo pipefail
P=$1; CG=$2; OUT=$3; here=$(cd "$(dirname "$0")" && pwd)
mkdir -p "$OUT"
printf 'build\tbenchmark\ttotal_Ir\tframe_all%%\tframe_leaves%%\tframe_callers%%\tupper%%\tlower%%\tlower_cand%%\tlower_cost128%%\tlower_cost32%%\tlower_cost8%%\tlower_keep_rbp%%\tlower_keep_rbp_cost8%%\n' > "$OUT/summary.tsv"
for cfg in wf_O0 clang_O2; do
    for b in speedtest1 lua_arithmetic lua_calls lua_closures lua_strings lua_tables; do
        exe="$P/$cfg/${b%%_*}"; [ "$b" = speedtest1 ] && exe="$P/$cfg/speedtest1"
        python3 "$here/analyze_dyn.py" "$(realpath "$exe")" "$CG/${cfg}_$b.cg" --top 15 --all > "$OUT/${cfg}_$b.txt"
        awk -v c=$cfg -v b=$b -F'\t' '$1=="total_Ir"{t=$2} $1=="frame_all"{fa=$3} $1=="frame_leaves"{fl=$3} $1=="frame_callers"{fc=$3} $1=="upper"{u=$3} $1=="lower"{l=$3} $1=="lower_cand"{lc=$3} $1=="lower_pass128"{l128=$3} $1=="lower_pass32"{l32=$3} $1=="lower_pass"{lp=$3} $1=="lower_keep_rbp"{kr=$3} $1=="lower_keep_rbp_pass"{krp=$3} END{gsub("%","",kr);gsub("%","",krp);gsub("%","",lc);gsub("%","",l128);gsub("%","",l32);gsub("%","",lp);gsub("%","",fa);gsub("%","",fl);gsub("%","",fc);gsub("%","",u);gsub("%","",l); printf "%s\t%s\t%s\t%s\t%s\t%s\t%s\t%s\t%s\t%s\t%s\t%s\t%s\t%s\n",c,b,t,fa,fl,fc,u,l,lc,l128,l32,lp,kr,krp}' "$OUT/${cfg}_$b.txt" >> "$OUT/summary.tsv"
    done
done
python3 - "$OUT/summary.tsv" <<'PY'
import math, sys
rows = [l.rstrip("\n").split("\t") for l in open(sys.argv[1])][1:]
for cfg in ("wf_O0", "clang_O2"):
    for col, name in ((6, "upper"), (7, "lower"), (8, "lower_cand"), (9, "lower_cost128"), (10, "lower_cost32"), (11, "lower_cost8"), (12, "lower_keep_rbp"), (13, "lower_keep_rbp_cost8")):
        v = [float(r[col]) for r in rows if r[0] == cfg]
        g = math.exp(sum(math.log(max(x, 1e-9)) for x in v) / len(v))
        print("geomean\t%s\t%s\t%.3f%%" % (cfg, name, g))
PY
