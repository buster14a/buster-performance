#!/bin/bash
# count.sh OUT REPEATS: counters of five builds at four places on three links, interleaved. Run it under exclusive.sh.
ulimit -c 0; set -u; H=~/buster-fast-bench; D=$H/6363-claude/diag; I=$H/linker-inputs/f5cf1c344517031c; OUT=$1; N=$2
for v in $(env | sed -n 's/^\(BUSTER_[A-Z_]*\)=.*/\1/p'); do unset "$v"; done
R=/dev/shm/claude-6363-diag; mkdir -p $R; cd $I || exit 1; : > "$OUT"
for r in $(seq 1 "$N"); do for l in synth_o synth_g synthcpp_o; do
    mapfile -t W < $l.line
    W=("${W[@]/#@OUT@/$R/out}")
    for b in $(printf '%s\n' main options 6408 fixes three | shuf); do for p in p0 p1 p2 p3; do
        perf stat -x, -o $R/s -r 5 -e duration_time,instructions:u,instructions:k,cycles:u,cycles:k,page-faults,context-switches,task-clock "$D/bin/$b-$p" "${W[@]}" > /dev/null 2> $R/err || { echo "$b-$p fails on $l: $(head -c 300 $R/err)"; exit 1; }
        awk -F, -v k="$r $l $b $p" '/^[0-9]/{print k,$3,$1}' $R/s >> "$OUT"
    done; done; done; done
rm -f $R/s $R/out $R/err; rmdir $R; echo complete >> "$OUT"
