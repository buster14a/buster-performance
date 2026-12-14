#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")"
root=$PWD
historic=$HOME/buster-fast-bench/pr-numbers-codex-6b0809fc
scripts=$historic/program-inputs/scripts/docs/measurements/tier1-reciprocal-141-2026-11-01/9700x/lua
refs=$HOME/buster-fast-bench/2553-claude-slots/inputs/ref
lock=$HOME/buster-fast-bench/exclusive.sh
export EXCLUSIVE_OWNER=codex-2553 EXCLUSIVE_TITLE="Count tagged edge and spill instructions at four code placements" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/2553
export LC_ALL=C VALGRIND_LIB=$root/../2553/package/usr/lib/valgrind DEBUGINFOD_URLS=
vg=$root/../2553/package/usr/bin/valgrind
mkdir -p repeat-16 run bin
cd run
if [[ ! -f "$root/head/speedtest1-48.dis" ]]; then exit 2; fi
for trial in 1 2; do
for pad in 16; do
 for side in base head; do
  for binary in speedtest1; do
   cp "$root/$side/$binary-$pad" "$root/bin/$binary"
   args=(--shrink-memory --reprepare --stats --journal wal --size 5 --heap 40000000 64 --testset mix1)
   names=(speedtest1); if [[ $binary == lua ]]; then names=(arithmetic calls tables strings closures); fi
   for name in "${names[@]}"; do
    stem=$root/repeat-16/$trial-$side-$pad-$name
    [[ ! -s $stem.tsv.gz ]] || continue
    cli=("${args[@]}" count.db)
    if [[ $binary == lua ]]; then cli=("$scripts/$name.lua"); else
      rm -f verify.db verify.db-wal verify.db-shm count.db count.db-wal count.db-shm
      "$lock" timeout 90 taskset -c 2 "$root/bin/$binary" "${args[@]}" --verify verify.db > "$stem.verify"
      grep -qx 'Verification Hash: 1248168 a7fa3957840af6d608d53fcdd57a125b35385b9d1e813739' "$stem.verify"
    fi
    "$lock" timeout 360 taskset -c 2 "$vg" --tool=callgrind --dump-instr=yes --compress-pos=no --callgrind-out-file="$stem.cg" "$root/bin/$binary" "${cli[@]}" > "$stem.out" 2> "$stem.log"
    if [[ $binary == lua ]]; then cmp "$stem.out" "$refs/$name-clang0.out"; fi
    "$root/../2553/gap" count "$root/$side/$binary-$pad.dis" "$stem.cg" "$root/bin/$binary" 0 "$root/$side/$binary.kinds" > "$stem.tsv"
    awk -F '\t' '$1=="#total"{total=$2} $1=="#check" && $2=="unmatched"{miss=$3} END{exit !(total>10000000 && miss==0)}' "$stem.tsv"
    gzip -1 "$stem.cg" "$stem.tsv"
   done
  done
 done
done
done
