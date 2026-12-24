#!/usr/bin/env bash
# counters.sh DRIVER CORPUS: user instructions, cycles and branch misses on shipping p0, 9 interleaved rounds, checking exit 0.
set -euo pipefail
. "$HOME/buster-fast-bench/5965-agy/scripts/corp.sh"
drv="$1"; c="$2"
args_for "$c" "$T/cnt_${drv}_${c}.o"
EXTRA=()
if [ "$drv" = "buster-wf-opt" ]; then
  EXTRA=(--wf-opt -O2)
  A=()
  for a in "${ARGS[@]}"; do
    case "$a" in -O0|-c|*.c) ;; *) A+=("$a") ;; esac
  done
  mapfile -t F < "$ROOT/out/opt_ok_${c}.list"
  ARGS=("${A[@]}" -c "${F[@]}")
fi
cd "$RUNDIR"
# Verify both exit 0 first
for v in noipra ipra; do
  "$ROOT/bin-$v/${drv}-p0" "${EXTRA[@]}" "${ARGS[@]}" >/dev/null
done
tmp="$T/cnt_${drv}_${c}.tsv"
: > "$tmp"
for r in $(seq 1 9); do
  for v in noipra ipra; do
    taskset -c 2 perf stat -x, -e instructions:u,cycles:u,branch-misses:u -- \
      "$ROOT/bin-$v/${drv}-p0" "${EXTRA[@]}" "${ARGS[@]}" >/dev/null 2>"$T/perf.err"
    awk -F, -v v="$v" '/:[uk]/{print v, $3, $1}' "$T/perf.err" >> "$tmp"
  done
done
python3 - "$drv" "$c" "$tmp" <<'PY'
import sys, statistics, collections
drv, c, path = sys.argv[1], sys.argv[2], sys.argv[3]
d = collections.defaultdict(list)
for line in open(path):
    v, ev, val = line.split()
    d[(v, ev)].append(int(val))
for ev in ("instructions:u", "cycles:u", "branch-misses:u"):
    b = statistics.median(d[("noipra", ev)])
    h = statistics.median(d[("ipra", ev)])
    print(f"{drv} {c:8s} {ev:16s} noipra {b:12.0f} ipra {h:12.0f} ratio {h/b:.4f}")
PY
rm -f "$tmp" "$T/perf.err" "$T/cnt_${drv}_${c}.o"
