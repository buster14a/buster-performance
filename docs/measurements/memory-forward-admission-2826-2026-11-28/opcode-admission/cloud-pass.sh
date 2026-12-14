#!/usr/bin/env bash
set -euo pipefail
cd /tmp/buster-2553-cloud
root=$PWD
side=/workspace/scratch/bench-2826-cost/objects-head
h=/home/david/buster-fast-bench/pr-numbers-codex-6b0809fc
sq=/var/lib/buster-9700x/corpora/preprocessor-391e729af658/sqlite
clangroot=/home/david/.cache/buster/benchpress-clang/efdd1dbd089b99bfcfcde7b8eb1236163f2e88df5a981cca4f783ec9cb5e0378
cd "$root"
resource=$(find headers/home -type d -name include | head -1)
resource=/${resource#headers/}
resource=${resource%/include}
mkdir -p inputs/sqlite "$side" receipts
cp -n sqlite3{,ext}.h sqlite3.c inputs/sqlite/
mkdir -p inputs/program-inputs
cp -n program-inputs/speedtest1.c inputs/program-inputs/
cc=/workspace/scratch/bench-2826-cost/transfer/compiler-base
wrapper=(bwrap --ro-bind / / --bind /tmp /tmp --bind /workspace/scratch/bench-2826-cost /workspace/scratch/bench-2826-cost --dev /dev --proc /proc --tmpfs /home --ro-bind /home/agent /home/agent --tmpfs /var/lib
 --ro-bind "$root/headers/usr/include" /usr/include --ro-bind "$root/headers$resource" "$resource"
 --ro-bind "$root/inputs/program-inputs" "$h/program-inputs" --ro-bind "$root/lua-5.4.8" "$h/program-inputs/lua-5.4.8"
 --ro-bind "$root/dispatch-programs" "$h/dispatch-programs" --ro-bind "$root/inputs/sqlite" "$sq" --setenv BUSTER_CLANG_RESOURCE_DIR "$resource")
for name in sqlite lua; do
 args=(-std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX '-Dluai_makeseed(L)=0x2768u' "$h/program-inputs/lua-5.4.8/src/lvm.c")
 if [[ $name == sqlite ]]; then args=(-DSQLITE_OMIT_LOAD_EXTENSION -DSQLITE_THREADSAFE=0 "-I$sq" "$sq/sqlite3.c");fi
 for round in 1 2 3 4; do
  sides=(base 2826)
  if (( round%2 == 0 )); then sides=(2826 base); fi
  for side in "${sides[@]}"; do
   cc=/workspace/scratch/bench-2826-cost/transfer/compiler-$side
   taskset -c 2 "${wrapper[@]}" "$cc" benchmark-ir-source --passes --only memory "${args[@]}" > "/workspace/scratch/bench-2826-cost/pass-$name-$round-$side.log" 2>&1
  done
 done
done
