#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")"
root=$PWD
export EXCLUSIVE_OWNER=codex-2553 EXCLUSIVE_TITLE="Qualify spill-home retention with native tagged SQLite and Lua traces" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/2553
scripts=$(realpath ../2826/scripts)
refs=$(realpath ../2553-qualification)
vg="$root/../2553/package/usr/bin/valgrind"
export LC_ALL=C DEBUGINFOD_URLS= VALGRIND_LIB="$root/../2553/package/usr/lib/valgrind"
test -x "$vg" && test -d "$VALGRIND_LIB"
mkdir -p captures
if (( $# == 0 )); then
  for pad in 0 16; do
    "$HOME/buster-fast-bench/exclusive.sh" timeout 420 taskset -c 2 bash "$root/grouped-capture.sh" "$pad"
  done
  exit 0
fi
pads=("$1")
if [[ $1 == 16 ]]; then
  pads=(16 32 48)
elif [[ $1 == 32 ]]; then
  pads=(32 48)
fi
for pad in "${pads[@]}"; do
 for name in tables speedtest1 strings arithmetic calls closures; do
  key=$pad-$name; dir="$root/captures/$key"; mkdir -p "$dir"
  if [[ -s "$dir/totals.tsv.gz" ]]; then continue; fi
  app=lua; args=("$scripts/$name.lua")
  if [[ $name == speedtest1 ]]; then
   app=speedtest1; args=(--shrink-memory --reprepare --stats --journal wal --size 5 --heap 40000000 64 --testset mix1)
  fi
  exe="$root/probe/$app-$pad"
  bash -c '
   set -eu; dir=$1; name=$2; vg=$3; exe=$4; shift 4
   cd "$dir"; if [[ $name == speedtest1 ]]; then "$exe" "$@" --verify verify.db > verify.out; grep -Fqx "Verification Hash: 1248168 a7fa3957840af6d608d53fcdd57a125b35385b9d1e813739" verify.out; set -- "$@" counts.db; fi
   "$vg" --tool=callgrind --dump-instr=yes --compress-pos=no --callgrind-out-file=timing.cg "$exe" "$@" > output 2> diagnostic.log
  ' bash "$dir" "$name" "$vg" "$exe" "${args[@]}"
  if [[ $app == lua ]]; then cmp "$refs/captures/head-$pad-$name.out" "$dir/output"; fi
  ../2553/gap count "$root/probe/$app-$pad.dis" "$dir/timing.cg" "$exe" 0 "$root/probe/$app.kinds" > "$dir/totals.tsv"
  grep -Fqx $'#check\tunmatched\t0' "$dir/totals.tsv"
  gzip -1 "$dir/timing.cg" "$dir/totals.tsv"
 done
done
