#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")"
root=$PWD
export LC_ALL=C VALGRIND_LIB=$root/valgrind/usr/libexec/valgrind DEBUGINFOD_URLS=
vg=$root/valgrind/usr/bin/valgrind
scripts=/tmp/buster-2826-inputs/scripts
mkdir -p captures run bin
cd run
for pad in 0 16 32 48; do
 for side in base head; do
  for name in arithmetic calls tables strings closures speedtest1; do
   stem=$root/captures/$side-$pad-$name
   [[ ! -s $stem.tsv.gz ]] || continue
   binary=lua; args=("$scripts/$name.lua")
   if [[ $name == speedtest1 ]]; then
    binary=speedtest1; args=(--shrink-memory --reprepare --stats --journal wal --size 5 --heap 40000000 64 --testset mix1)
   fi
   cp "$root/images/$side/$binary-$pad" "$root/bin/$binary"
   if [[ $binary == speedtest1 ]]; then
    rm -f verify.db{,-wal,-shm} count.db{,-wal,-shm}
    "$root/bin/$binary" "${args[@]}" --verify verify.db > "$stem.verify"
    grep -qx 'Verification Hash: 1248168 a7fa3957840af6d608d53fcdd57a125b35385b9d1e813739' "$stem.verify"
    args+=(count.db)
   fi
   "$vg" --tool=callgrind --dump-instr=yes --compress-pos=no --callgrind-out-file="$stem.cg" "$root/bin/$binary" "${args[@]}" > "$stem.out" 2> "$stem.log"
   if [[ $binary == lua ]]; then cmp "$stem.out" "$root/ref/$name-clang0.out"; fi
   "$root/gap" count "$root/images/$side/$binary-$pad.dis" "$stem.cg" "$root/bin/$binary" 0 "$root/images/$side/$binary.kinds" > "$stem.tsv"
   awk -F '\t' '$1=="#total"{total=$2} $1=="#check" && $2=="unmatched"{miss=$3; seen=1} END{exit !(total>10000000 && seen && miss==0)}' "$stem.tsv"
   gzip -1 "$stem.cg" "$stem.tsv"
   echo "$side $pad $name"
  done
 done
done
