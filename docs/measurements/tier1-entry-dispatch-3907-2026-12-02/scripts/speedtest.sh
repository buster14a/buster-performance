#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname -- "$0")"
source ../settings.sh
round=$1 base=$2 candidate=$3
out=$PWD/runs/current/speedtest1/r$round
mkdir -p "$out"
work=$(mktemp -d /dev/shm/st3907.XXXXXX)
trap 'rm -rf -- "$work"' EXIT
mkdir "$work/db" "$work/temp"
export SQLITE_TMPDIR=$work/temp
options=(--shrink-memory --reprepare --stats --journal wal --size 5 --heap 40000000 64 --testset mix1)
hash='Verification Hash: 1248168 a7fa3957840af6d608d53fcdd57a125b35385b9d1e813739'
snapshot_load
for ((order=0;order<32;order++)); do
    variants=("$base" "$candidate")
    if (( (round+order)%2 )); then variants=("$candidate" "$base"); fi
    for v in "${variants[@]}"; do
        binary=$PWD/exe/st-$v-o$order
        if (( round == 0 )); then
            (cd "$work/db" && taskset -c "$BENCH_CPU" "$binary" "${options[@]}" --verify speedtest1.db) > "$out/result.txt"
            grep -qxF "$hash" "$out/result.txt"
            printf '%s ok\n' "${binary##*/}"
            rm -f -- "$work/db/speedtest1.db" "$work/db/speedtest1.db-shm" "$work/db/speedtest1.db-wal"
        fi
        (cd "$work/db" && taskset -c "$BENCH_CPU" perf stat -x ';' --no-big-num -o "$out/$order-$v.perf" -e cycles:u,instructions:u -- \
            "$binary" "${options[@]}" speedtest1.db) > "$out/result.txt"
        rm -f -- "$work/db/speedtest1.db" "$work/db/speedtest1.db-shm" "$work/db/speedtest1.db-wal"
    done
done
snapshot_load
rm "$out/result.txt"
