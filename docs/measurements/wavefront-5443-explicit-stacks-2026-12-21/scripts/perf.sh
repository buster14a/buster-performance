#!/usr/bin/env bash
# perf stat counters (instructions, branches, cycles), not wf_bench: one lock grant per perf stat. Paired wf_bench runs for #5443 on the corpora of 9700x.yml's wavefront block, one lock grant per wf_bench run:
# (musl without src/complex, which main refuses: 1,268 units) main, the inline-flush head, the global-initializer head and main again (the A/A control) interleaved, CPU 2.
# usage: pair.sh OUTDIR
set -uo pipefail
W=$HOME/buster-fast-bench/5443-claude
out=$1
mkdir -p "$out"
export PATH=$HOME/.cache/buster/benchpress-clang/efdd1dbd089b99bfcfcde7b8eb1236163f2e88df5a981cca4f783ec9cb5e0378/bin:$PATH
inputs=$W/inputs
corpus=$inputs/corpus
lua_src=$inputs/lua/src
ctest=$inputs/c-testsuite/tests/single-exec
rad_root=$inputs
tmp="$(mktemp -d /dev/shm/wavefront-bench-5443.XXXXXX)"
trap 'rm -rf -- "$tmp"' EXIT
mkdir -p "$tmp/lua" "$tmp/musl" "$tmp/ctest" "$tmp/sqlite" "$tmp/rad"
lua_files=()
while IFS= read -r file; do lua_files+=("$file"); done < <(find "$lua_src" -maxdepth 1 -type f -name '*.c' ! -name 'luac.c' | LC_ALL=C sort)
[ "${#lua_files[@]}" -eq 33 ] || { echo "expected 33 Lua units, got ${#lua_files[@]}" >&2; exit 1; }
musl_files=()
declare -A musl_seen=()
for pass in 0 1; do
    while IFS= read -r sub; do
        dir="$sub"
        if [ "$pass" -eq 0 ]; then dir="$sub/x86_64"; fi
        [ -d "$dir" ] || continue
        while IFS= read -r file; do
            base="${file##*/}"
            if [ -z "${musl_seen[$base]:-}" ]; then musl_seen[$base]=1; musl_files+=("$file"); fi
        done < <(find "$dir" -maxdepth 1 -type f -name '*.c' | LC_ALL=C sort)
    done < <(find "$corpus/libc/musl/src" -mindepth 1 -maxdepth 1 -type d ! -name complex | LC_ALL=C sort)
done
[ "${#musl_files[@]}" -eq 1268 ] || { echo "expected 1268 musl units, got ${#musl_files[@]}" >&2; exit 1; }
ct_files=()
while IFS= read -r file; do ct_files+=("$file"); done < <(find "$ctest" -maxdepth 1 -type f -name '*.c' | LC_ALL=C sort)
[ "${#ct_files[@]}" -eq 220 ] || { echo "expected 220 c-testsuite units, got ${#ct_files[@]}" >&2; exit 1; }
rad_tree="$rad_root/raddebugger"
rad_build="$rad_tree/build"
mkdir -p "$rad_build"
rad_inc=(-nostdinc -I../src -I../local)
if [ -d "$rad_root/headers/gui" ]; then
    rad_inc+=(-I../../headers/gui/freetype2 -I../../headers/gui/libpng16 -isystem ../../headers/gui -isystem ../../headers/clang -isystem ../../headers/system)
else
    for flag in $(pkg-config --cflags freetype2 2>/dev/null || true); do rad_inc+=("$flag"); done
    rad_inc+=(-isystem "$(clang -print-resource-dir)/include" -isystem /usr/include/x86_64-linux-gnu -isystem /usr/include)
fi
rad_flags=(-c -w -O0 -mcx16 -DBUILD_DEBUG=1 -D_GNU_SOURCE -D_USE_MATH_DEFINES -Dstrdup=_strdup -Dgnu_printf=printf -DLNX_WM_ICON=1 '-DBUILD_GIT_HASH="5b0d5f6"' -DBUILD_GIT_HASH_FULL=5b0d5f67a46af5fffa52322e95a116dabf393103 "${rad_inc[@]}")
count() {
    local label=$1 cwd=$2
    shift 2
    for arm in base inline g5 base inline g5; do
        echo "== $label $arm p0"
        (cd "$cwd" && "$W/lock.sh" timeout -k 5 300 taskset -c 2 perf stat -r 10 -e instructions:u,branches:u,branch-misses:u,cycles:u "$W/bin/$arm/buster-wf-cc-p0" "$@") 2>&1 | grep -E ":u|elapsed"
    done
}
count sqlite3 "$tmp/sqlite" -w -c -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION "-I$corpus/sqlite" "$corpus/sqlite/sqlite3.c" -o "$tmp/sqlite/sqlite3.o"
count musl1268 "$tmp/musl" -w -std=c99 -nostdinc -ffreestanding -D_XOPEN_SOURCE=700 "-I$corpus/libc/musl/arch/x86_64" "-I$corpus/libc/musl/arch/generic" "-I$corpus/musl-generated/obj/src/internal" "-I$corpus/libc/musl/src/include" "-I$corpus/libc/musl/src/internal" "-I$corpus/musl-generated/obj/include" "-I$corpus/libc/musl/include" -c "${musl_files[@]}"
count lua33 "$tmp/lua" -w -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX -c "${lua_files[@]}"
echo PERF-DONE
