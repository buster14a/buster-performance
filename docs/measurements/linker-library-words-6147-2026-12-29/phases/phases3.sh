#!/bin/bash
# phases2.sh BINARIES OUT SECONDS LINKS ARMS...: as phases.sh, with fresh copies of the executables every five rounds.
ulimit -c 0; D=$1; I=~/buster-fast-bench/linker-inputs/f5cf1c344517031c; OUT=$2; N=$3; LINKS=$4; shift 4
for v in $(env | sed -n 's/^\(BUSTER_[A-Z_]*\)=.*/\1/p'); do unset "$v"; done
R=$(mktemp -d /dev/shm/claude-6147-phases.XXXXXX); trap 'rm -rf "$R"' EXIT; cd $I || exit 1; : > "$OUT"
r=0; SECONDS=0
while [ $SECONDS -lt $N ]; do
    if [ $((r % 5)) = 0 ]; then
        rm -rf "$R/bin"
        for bp in $(for b in "$@"; do for p in p0 p1 p2 p3; do echo "$b/$p"; done; done | shuf); do mkdir -p "$R/bin/${bp%/*}"; cp "$D/$bp/buster-ld" "$R/bin/$bp" || exit 1; done
    fi
    r=$((r + 1))
    for l in $LINKS; do
        mapfile -t W < $l.line; W=("${W[@]/#@OUT@/$R/out}")
        for bp in $(for b in "$@"; do for p in p0 p1 p2 p3; do echo "$b/$p"; done; done | shuf); do
            sleep 0.008
            "$R/bin/$bp" --time "${W[@]}" > $R/t 2>&1 || { echo "$bp fails on $l"; head -c 300 $R/t; exit 1; }
            sed "s|^|$r $l ${bp%/*} ${bp#*/} \| |" $R/t >> "$OUT"
        done
    done
done
echo complete >> "$OUT"
