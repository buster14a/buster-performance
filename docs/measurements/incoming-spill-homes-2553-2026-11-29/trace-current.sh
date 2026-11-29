#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")"
root=$PWD
export LC_ALL=C DEBUGINFOD_URLS=
export EXCLUSIVE_OWNER=codex-2553 EXCLUSIVE_TITLE="Count executed spill traffic for unmodified main and the proposed allocator at identical placements" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/2553
export VALGRIND_LIB="$root/../2553/package/usr/lib/valgrind"
vg="$root/../2553/package/usr/bin/valgrind"
scripts="$root/../2826/scripts"
refs="$root/../2553-qualification/captures"
if [[ $# == 0 ]]; then
  sha256sum -c manifest.sha256 > image-verification.log
  for pad in 0 16 32 48; do
    "$HOME/buster-fast-bench/exclusive.sh" timeout 570 taskset -c 2 bash "$root/trace-current.sh" "$pad"
  done
  exit 0
fi
pad=$1
mkdir -p "$root/bin" "$root/run"
cd "$root/run"
for side in base head; do
  for app in lua speedtest1; do
    names=(tables arithmetic calls strings closures)
    if [[ $app == speedtest1 ]]; then names=(speedtest1); fi
    cp "$root/$side/$app-$pad" "$root/bin/$app"
    for work in "${names[@]}"; do
      dir="$root/captures/$side-$pad-$work"; mkdir -p "$dir"
      if [[ -s $dir/totals.tsv.gz ]]; then continue; fi
      if [[ $app == speedtest1 ]]; then
        params=(--shrink-memory --reprepare --stats --journal wal --size 5 --heap 40000000 64 --testset mix1)
        "$root/bin/$app" "${params[@]}" --verify verify.db > "$dir/verify.out"
        grep -Fxq 'Verification Hash: 1248168 a7fa3957840af6d608d53fcdd57a125b35385b9d1e813739' "$dir/verify.out"
        params+=(counts.db)
      else params=("$scripts/$work.lua"); fi
      "$vg" --tool=callgrind --dump-instr=yes --compress-pos=no --callgrind-out-file="$dir/timing.cg" "$root/bin/$app" "${params[@]}" > "$dir/output" 2> "$dir/diagnostic.log"
      if [[ $app == lua ]]; then cmp "$refs/head-$pad-$work.out" "$dir/output"; fi
      "$root/../2553/gap" count "$root/$side/$app-$pad.dis" "$dir/timing.cg" "$root/bin/$app" 0 "$root/$side/$app.kinds" > "$dir/totals.tsv"
      awk -F '\t' '$1=="#total"{total=$2} $1=="#check" && $2=="unmatched"{miss=$3;checks++} END{exit !(total>10000000 && checks==1 && miss==0)}' "$dir/totals.tsv"
      gzip -1f "$dir/timing.cg" "$dir/totals.tsv"
    done
  done
done
