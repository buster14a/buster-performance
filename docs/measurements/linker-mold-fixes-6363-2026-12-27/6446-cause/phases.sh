#!/bin/bash
# phases.sh OUT ROUNDS ARMS...: buster-ld --time of builds at four places on three links, interleaved.
ulimit -c 0; H=~/buster-fast-bench; D=$H/6363-claude/diag; I=$H/linker-inputs/f5cf1c344517031c; OUT=$1; N=$2; shift 2; A=("$@")
for v in $(env | sed -n 's/^\(BUSTER_[A-Z_]*\)=.*/\1/p'); do unset "$v"; done
R=/dev/shm/claude-6363-diag; mkdir -p $R; cd $I || exit 1; : > "$OUT"
for r in $(seq 1 "$N"); do for l in synth_o synth_g synthcpp_o; do
    mapfile -t W < $l.line; W=("${W[@]/#@OUT@/$R/out}")
    for b in $(printf '%s\n' "${A[@]}" | shuf); do for p in p0 p1 p2 p3; do
        "$D/bin/$b-$p" --time "${W[@]}" > $R/t 2>&1 || { echo "$b-$p fails on $l"; head -c 300 $R/t; exit 1; }
        sed "s/^/$r $l $b $p | /" $R/t >> "$OUT"
    done; done; done; done
rm -f $R/out $R/t; rmdir $R; echo complete >> "$OUT"
