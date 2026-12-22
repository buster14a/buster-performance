#!/bin/bash
set -euo pipefail
H=$HOME/buster-fast-bench; D=$H/5880-claude; cd $D
corpus=/var/lib/buster-9700x/corpora/preprocessor-391e729af658; [ -d $corpus/libc ] || corpus=$H/wf-corpus
I=$D/inputs; lua_src=$I/lua/src; ctest=$I/c-testsuite/tests/single-exec; rad_build=$I/raddebugger/build; mkdir -p $rad_build; res=$(clang -print-resource-dir)
tmp=$(mktemp -d /dev/shm/pd5880.XXXXXX); trap 'rm -rf -- "$tmp"' EXIT; mkdir -p $tmp/{lua,musl,ctest,rad,sqlite,hello}
printf '#include <stdio.h>\nint main(void){printf("hi\\n");return 0;}\n' > $tmp/hello.c
rad_flags=(-c -w -O0 -mcx16 -DBUILD_DEBUG=1 -D_GNU_SOURCE -D_USE_MATH_DEFINES -Dstrdup=_strdup -Dgnu_printf=printf -DLNX_WM_ICON=1 '-DBUILD_GIT_HASH="5b0d5f6"' -DBUILD_GIT_HASH_FULL=5b0d5f67a46af5fffa52322e95a116dabf393103 -nostdinc -I../src -I../local $(pkg-config --cflags freetype2) -isystem $res/include -isystem /usr/include/x86_64-linux-gnu -isystem /usr/include)
lua_files=()
while IFS= read -r file; do lua_files+=("$file"); done < <(find "$lua_src" -maxdepth 1 -type f -name '*.c' ! -name 'luac.c' | LC_ALL=C sort)
[ "${#lua_files[@]}" -eq 33 ] || { echo "wavefront bench: expected 33 Lua units, got ${#lua_files[@]}" >&2; exit 1; }
musl_files=()
declare -A musl_seen=()
for pass in 0 1; do
    while IFS= read -r sub; do
        dir="$sub"
        if [ "$pass" -eq 0 ]; then
            dir="$sub/x86_64"
        fi
        [ -d "$dir" ] || continue
        while IFS= read -r file; do
            base="${file##*/}"
            if [ -z "${musl_seen[$base]:-}" ]; then
                musl_seen[$base]=1
                musl_files+=("$file")
            fi
        done < <(find "$dir" -maxdepth 1 -type f -name '*.c' | LC_ALL=C sort)
    done < <(find "$corpus/libc/musl/src" -mindepth 1 -maxdepth 1 -type d | LC_ALL=C sort)
done
[ "${#musl_files[@]}" -eq 1336 ] || { echo "wavefront bench: expected 1336 musl units, got ${#musl_files[@]}" >&2; exit 1; }
ct_files=()
while IFS= read -r file; do ct_files+=("$file"); done < <(find "$ctest" -maxdepth 1 -type f -name '*.c' | LC_ALL=C sort)
[ "${#ct_files[@]}" -eq 220 ] || { echo "wavefront bench: expected 220 c-testsuite units, got ${#ct_files[@]}" >&2; exit 1; }

run_bench(){ local l=$1 cwd=$3; shift 3; echo "== $l"; ./wf_bench --cpu 2 --reps $reps --repeat 2 --sibling-max 2 -C $cwd --copies 4 --copy-dir $tmp --raw $D/$l.raw --pair -- main $D/base-cc "$@" ::: head $D/head-cc "$@" | grep -E 'copies \||control \|'; }
[ "$1" != dry ] || { shift; run_bench(){ local cwd=$3; shift 3; for a in base head; do (cd $cwd; $D/$a-cc "$@") && echo "$a ok"; done; }; }
for c in "$@"; do case $c in
 hello) reps=201; run_bench hello 0 "$tmp/hello" -w -c "$tmp/hello.c" -o "$tmp/hello.o";;
 sqlite3) reps=41; run_bench sqlite3 9507037 "$tmp/sqlite" -w -c -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION "-I$corpus/sqlite" "$corpus/sqlite/sqlite3.c" -o "$tmp/sqlite/sqlite3.o";;
 shell) reps=41; run_bench shell 0 "$tmp/sqlite" -w -c "-I$corpus/sqlite" "$corpus/sqlite/shell.c" -o "$tmp/sqlite/shell.o";;
 lua33) reps=41; run_bench lua33 0 "$tmp/lua" -w -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX -c "${lua_files[@]}";;
 musl1336) reps=15; run_bench musl1336 0 "$tmp/musl" -w -std=c99 -nostdinc -ffreestanding -D_XOPEN_SOURCE=700 "-I$corpus/libc/musl/arch/x86_64" "-I$corpus/libc/musl/arch/generic" "-I$corpus/musl-generated/obj/src/internal" "-I$corpus/libc/musl/src/include" "-I$corpus/libc/musl/src/internal" "-I$corpus/musl-generated/obj/include" "-I$corpus/libc/musl/include" -c "${musl_files[@]}";;
 ctest220) reps=21; run_bench ctest220 0 "$tmp/ctest" -w -c "${ct_files[@]}";;
 raddbg) reps=15; run_bench raddbg 0 "$rad_build" "${rad_flags[@]}" ../src/raddbg/raddbg_main.c -o "$tmp/rad/raddbg.o";;
 radbin) reps=41; run_bench radbin 0 "$rad_build" "${rad_flags[@]}" ../src/radbin/radbin_main.c -o "$tmp/rad/radbin.o";;
 lnk) reps=41; run_bench lnk 0 "$rad_build" "${rad_flags[@]}" ../src/linker/lnk.c -o "$tmp/rad/lnk.o";;
esac; done
