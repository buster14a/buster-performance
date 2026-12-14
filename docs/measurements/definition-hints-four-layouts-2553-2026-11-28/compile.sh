#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")"
root=$PWD
side=$1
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
cc=$root/compiler; if [[ $side == head ]]; then cc=$root/head-compiler; fi
wrapper=(bwrap --ro-bind / / --bind /tmp /tmp --dev /dev --proc /proc --tmpfs /home --ro-bind /home/agent /home/agent --tmpfs /var/lib
 --ro-bind "$root/headers/usr/include" /usr/include --ro-bind "$root/headers$resource" "$resource"
 --ro-bind "$root/inputs/program-inputs" "$h/program-inputs" --ro-bind "$root/lua-5.4.8" "$h/program-inputs/lua-5.4.8"
 --ro-bind "$root/dispatch-programs" "$h/dispatch-programs" --ro-bind "$root/inputs/sqlite" "$sq" --setenv BUSTER_CLANG_RESOURCE_DIR "$resource")
for name in speedtest1 lapi lcode lctype ldebug ldo ldump lfunc lgc llex lmem lobject lopcodes lparser lstate lstring ltable ltm lundump lvm lzio lauxlib lbaselib lcorolib ldblib liolib lmathlib loadlib loslib lstrlib ltablib lutf8lib linit lua; do
 args=(-std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX '-Dluai_makeseed(L)=0x2768u' "$h/program-inputs/lua-5.4.8/src/$name.c")
 if [[ $name == speedtest1 ]]; then args=(-DSQLITE_OMIT_LOAD_EXTENSION -DSQLITE_THREADSAFE=0 -DSQLITE_ENABLE_MEMSYS5 -DSQLITE_ENABLE_RTREE "-I$sq" "-I$h/program-inputs" "$h/dispatch-programs/speedtest1-unity.c"); fi
 common=(--tier1 --lanes 1 -fno-asynchronous-unwind-tables -march=x86-64 -c)
 tag="$root/$side/$name.tags"
 rm -f "$tag"
 "${wrapper[@]}" --setenv BUSTER_TIER1_KINDS "$tag" "$cc" "${common[@]}" "${args[@]}" -o "$side/$name.o" > "receipts/$side-$name.log" 2>&1
 "${wrapper[@]}" "$root/$side-control" "${common[@]}" "${args[@]}" -o "$side/$name.control" > "receipts/$side-$name-control.log" 2>&1
 cmp "$side/$name.o" "$side/$name.control"
 if [[ ! -s $tag ]]; then
  if readelf -Ws "$side/$name.o" | awk '$4=="FUNC" && $7!="UND"{n++} END{exit !n}'; then
    echo "missing tags for a function-bearing unit: $name" >&2
    exit 1
  fi
  : > "$tag"
 fi
 sha256sum "$side/$name.o" "$tag"
done
