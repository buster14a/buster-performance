#!/bin/bash
# arms.sh DIR LINK SECONDS OUT ARMS...: run it under exclusive.sh.
set -eu; ulimit -c 0; D=$1; L=$2; S=$3; OUT=$4; shift 4
R=/dev/shm/claude-6363-arms; mkdir -p $R; cd ~/buster-fast-bench/linker-inputs/f5cf1c344517031c
mapfile -t W < $L.line; W=("${W[@]/#@OUT@/$R/out}")
"$D/arms" "$S" "$D/bin" "$R/out" "$@" -- "${W[@]}" > "$OUT"
rm -f $R/out; rmdir $R
