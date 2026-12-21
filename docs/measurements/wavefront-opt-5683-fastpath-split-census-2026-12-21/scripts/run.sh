#!/usr/bin/env bash
# Runs #5521's Suite 1 under callgrind (per-instruction counts, --dump-instr=yes) for each build.
# usage: run.sh PROG_DIR LUA_SCRIPTS_DIR OUT [native]
set -euo pipefail
P=$1; LS=$2; OUT=$3; MODE=${4:-callgrind}
mkdir -p "$OUT"
ST_ARGS=(--verify --shrink-memory --reprepare --stats --journal wal --size 5 --heap 40000000 64 --testset mix1)
run() { # tag outfile cmd...
    local tag=$1 out=$2; shift 2
    if [ "$MODE" = native ]; then "$@" > "$out"; else
        valgrind --tool=callgrind --dump-instr=yes --callgrind-out-file="$OUT/$tag.cg" "$@" > "$out" 2> "$OUT/$tag.vg"; fi
}
for cfg in wf_O0 clang_O2; do
    db=/dev/shm/st5683_$cfg.db; rm -f "$db" "$db-wal" "$db-shm" "$db-journal"
    run "${cfg}_speedtest1" "$OUT/${cfg}_speedtest1.out" "$P/$cfg/speedtest1" "${ST_ARGS[@]}" "$db" &
    for s in arithmetic calls closures strings tables; do
        run "${cfg}_lua_$s" "$OUT/${cfg}_lua_$s.out" "$P/$cfg/lua" "$LS/$s.lua" &
    done
done
wait
rm -f /dev/shm/st5683_*
