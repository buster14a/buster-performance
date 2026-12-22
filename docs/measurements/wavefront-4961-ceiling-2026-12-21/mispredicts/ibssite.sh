#!/usr/bin/env bash
# benchpress side: ibssite.sh BIN CORPUS PERIOD REPS OUT: per-address op, branch and mispredict samples (ibsread.c), and the source line of each branch.
D="$HOME/buster-fast-bench/4961-ceiling-claude"; cd "$D"; bin="$1"; c="$2"; per="$3"; reps="$4"; o="$5"
. scripts/corp.sh
[ proto/ibsread -nt proto/src/ibsread.c ] || "$CLANG" -O2 -o proto/ibsread proto/src/ibsread.c || exit 1
args_for "$c" "$T/is_$c.o"; n=${#ARGS[@]}; in="${ARGS[$((n-3))]}"; fl=("${ARGS[@]:0:$((n-3))}")
taskset -c 2 perf record -q -R -m 4096 -e ibs_op/cnt_ctl=1,swfilt=1/u -c "$per" -o "$T/is.data" -- "$bin" --perf-stages "$reps" "$in" "$T/is_$c.o" "${fl[@]}" >/dev/null 2>"$T/is.err" || head -3 "$T/is.err"
proto/ibsread "$T/is.data" "$(basename "$bin")" > "$o"
rm -f "$T"/is.data "$T"/is_* "$T"/is.err
awk '$5>0{print "0x"$1}' "$o" > "$o.a"
"$CLANG_DIR/bin/llvm-symbolizer" --version >/dev/null 2>&1 && S="$CLANG_DIR/bin/llvm-symbolizer" || S=""
delta=$(readelf -lW "$bin" | awk '$1=="LOAD" && $0 ~ /R E/ {print $2, $3; exit}')
echo "segment $delta"
addr2line -i -f -e "$bin" < "$o.a" -a > "$o.lines"
ls -la "$o" "$o.lines"
