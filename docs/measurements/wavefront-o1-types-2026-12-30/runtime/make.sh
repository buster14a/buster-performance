#!/bin/bash
# make.sh ARM DRIVER...: the run-time programs of one compiler at three placements, as steps.md of wavefront-opt-tail-merge-5763-2026-12-27 builds them
set -euo pipefail
W=$(cd "$(dirname "$0")" && pwd); cd "$W"; cc=$1; shift; driver=("$@")
o="$W/obj/$cc"; mkdir -p "$o/lua"; sql=inputs/corpus/sqlite
defs=(-w -DSQLITE_OMIT_LOAD_EXTENSION -DSQLITE_THREADSAFE=0 -I"$sql"); more=(-std=gnu17 -ffp-contract=off -fno-pie -w)
"${driver[@]}" -c "${defs[@]}" -DSQLITE_ENABLE_MEMSYS5 -DSQLITE_ENABLE_RTREE "$sql/sqlite3.c" -o "$o/mix-sqlite3.o"
"${driver[@]}" -c "${defs[@]}" -DSQLITE_ENABLE_MEMSYS5 -DSQLITE_ENABLE_RTREE speedtest1.c -o "$o/mix-speedtest1.o"
"${driver[@]}" -c "${more[@]}" -march=x86-64-v3 "${defs[@]}" "$sql/sqlite3.c" -o "$o/std-sqlite3.o"
"${driver[@]}" -c "${more[@]}" -march=x86-64-v3 "${defs[@]}" speedtest1.c -o "$o/std-speedtest1.o"
read -r -a names < kit/lua.order; files=(); for u in "${names[@]}"; do files+=("$W/inputs/lua/src/$u.c"); done
(cd "$o/lua"; "${driver[@]}" -c -w -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX "${files[@]}")
(cd inputs/raddebugger/build; "${driver[@]}" -c "${more[@]}" -march=x86-64 -fno-strict-aliasing -mcx16 -DBUILD_DEBUG=1 -D_GNU_SOURCE -D_USE_MATH_DEFINES -Dstrdup=_strdup -Dgnu_printf=printf -DLNX_WM_ICON=1 '-DBUILD_GIT_HASH="5b0d5f6"' -DBUILD_GIT_HASH_FULL=5b0d5f67a46af5fffa52322e95a116dabf393103 -I../src -I../local $(pkg-config --cflags freetype2) -isystem "$(clang -print-resource-dir)/include" -isystem /usr/include/x86_64-linux-gnu -isystem /usr/include ../src/radbin/radbin_main.c -o "$o/rad.o")
k=0
for p in 0 1040 2096; do
    for b in mix1 main lua rad; do
        libs=(-lm -ldl)
        case "$b" in
        mix1) objs=(common/pad$p.o "$o/mix-sqlite3.o" "$o/mix-speedtest1.o");;
        main) objs=(common/pad$p.o "$o/std-sqlite3.o" "$o/std-speedtest1.o");;
        lua) objs=(); read -ra names < <(sed -n "$((1+k))p" kit/lua.order); for u in "${names[@]}"; do objs+=("$o/lua/$u.o"); done;;
        rad) objs=(common/pad$p.o "$o/rad.o"); libs+=(-lpthread -lrt);;
        esac
        f="suite/$cc.$b.$k"; clang -no-pie "${objs[@]}" -o "$f" "${libs[@]}"
        printf '%s\t%s\t%s\t%s\t%s\n' "$cc" "$b" "$k" "$(size -A "$f" | awk '$1==".text"{print $2}')" "$(sha256sum < "$f" | cut -d' ' -f1)"
    done
    k=$((k+1))
done
