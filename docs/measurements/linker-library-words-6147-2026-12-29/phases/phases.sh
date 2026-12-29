#!/bin/bash
# phases.sh BINARIES OUT ROUNDS LINKS ARMS...: buster-ld --time of builds at four places (BINARIES/ARM/pN/buster-ld), interleaved.
ulimit -c 0; D=$1; I=~/buster-fast-bench/linker-inputs/f5cf1c344517031c; OUT=$2; N=$3; LINKS=$4; shift 4
for v in $(env | sed -n 's/^\(BUSTER_[A-Z_]*\)=.*/\1/p'); do unset "$v"; done
R=$(mktemp -d /dev/shm/claude-6147-phases.XXXXXX); trap 'rm -rf "$R"' EXIT; cd $I || exit 1; : > "$OUT"
for b in "$@"; do for p in p0 p1 p2 p3; do mkdir -p "$R/$b"; cp "$D/$b/$p/buster-ld" "$R/$b/$p" || exit 1; done; done
for r in $(seq 1 "$N"); do for l in $LINKS; do
    mapfile -t W < $l.line; W=("${W[@]/#@OUT@/$R/out}")
    for bp in $(for b in "$@"; do for p in p0 p1 p2 p3; do echo "$b/$p"; done; done | shuf); do
        "$R/$bp" --time "${W[@]}" > $R/t 2>&1 || { echo "$bp fails on $l"; head -c 300 $R/t; exit 1; }
        sed "s|^|$r $l ${bp%/*} ${bp#*/} \| |" $R/t >> "$OUT"
    done; done; done
echo complete >> "$OUT"
