#!/usr/bin/env bash
# benchpress side: lineprof.sh BIN CORPUS EVENT PERIOD REPS FUNCTION...: one event by source line (innermost inline) within the named functions.
D="$HOME/buster-fast-bench/4961-ceiling-claude"; cd "$D"; bin="$1"; c="$2"; e="$3"; per="$4"; reps="$5"; shift 5
. scripts/corp.sh
args_for "$c" "$T/lp_$c.o"; n=${#ARGS[@]}; in="${ARGS[$((n-3))]}"; fl=("${ARGS[@]:0:$((n-3))}")
taskset -c 2 perf record -q -e "$e" -c "$per" -o "$T/lp.data" -- "$bin" --perf-stages "$reps" "$in" "$T/lp_$c.o" "${fl[@]}" >/dev/null 2>"$T/lp.err" || head -2 "$T/lp.err"
map=$(perf script -i "$T/lp.data" --show-mmap-events 2>/dev/null | grep -m1 "r-xp.*$(basename "$bin")" | sed 's/.*\[\(0x[0-9a-f]*\)(\(0x[0-9a-f]*\)) @ \([0-9a-fx]*\).*/\1 \3/')
set -- "$map" "$@"; read base off <<< "$1"; shift
perf script -i "$T/lp.data" -F ip,sym 2>/dev/null | awk '{print $1, $2}' > "$T/lp.txt"
tot=$(wc -l < "$T/lp.txt")
for f in "$@"; do
  awk -v f="$f" '$2==f || index($2,f"+")==1 {print $1}' "$T/lp.txt" | sort | uniq -c | awk '{print $1, "0x"$2}' > "$T/lp.a"
  while read cnt a; do printf "%d 0x%x\n" "$cnt" $(( a - base + off )); done < "$T/lp.a" > "$T/lp.b"
  addr2line -e "$bin" $(awk '{print $2}' "$T/lp.b") | sed 's/ (discriminator.*//; s#.*/##' > "$T/lp.c"
  m=$(awk '{s+=$1} END{print s+0}' "$T/lp.b"); echo "== $f: $m of $tot samples"
  paste -d' ' "$T/lp.b" "$T/lp.c" | awk -v t="$m" '{s[$3]+=$1} END{for (k in s) printf "%5.1f%% %s\n", 100*s[k]/t, k}' | sort -rn | head -${TOP:-30}
done
rm -f "$T"/lp.* "$T"/lp_*
