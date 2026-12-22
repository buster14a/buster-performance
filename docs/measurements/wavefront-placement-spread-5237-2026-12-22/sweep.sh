#!/usr/bin/env bash
# One tree at eight pads, all eight interleaved in one wf_bench --pair run a corpus, four fresh copies a pad, one lock
# grant a corpus. The command lines are 9700x.yml's wavefront block's. usage: sweep.sh OUTDIR
set -uo pipefail
W=$HOME/buster-fast-bench/5237-claude
out=$1; mkdir -p "$out"
export PATH=$HOME/.cache/buster/benchpress-clang/efdd1dbd089b99bfcfcde7b8eb1236163f2e88df5a981cca4f783ec9cb5e0378/bin:$PATH
inputs=$W/inputs corpus=$W/inputs/corpus
tmp="$(mktemp -d /dev/shm/wavefront-bench-5237.XXXXXX)"
trap 'rm -rf -- "$tmp"' EXIT
mkdir -p "$tmp/lua" "$tmp/musl" "$tmp/ctest" "$tmp/sqlite" "$tmp/rad" "$tmp/copies"
lua_files=()
while IFS= read -r file; do lua_files+=("$file"); done < <(find "$inputs/lua/src" -maxdepth 1 -type f -name '*.c' ! -name 'luac.c' | LC_ALL=C sort)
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
    done < <(find "$corpus/libc/musl/src" -mindepth 1 -maxdepth 1 -type d | LC_ALL=C sort)
done
[ "${#musl_files[@]}" -eq 1336 ] || { echo "expected 1336 musl units, got ${#musl_files[@]}" >&2; exit 1; }
ct_files=()
while IFS= read -r file; do ct_files+=("$file"); done < <(find "$inputs/c-testsuite/tests/single-exec" -maxdepth 1 -type f -name '*.c' | LC_ALL=C sort)
[ "${#ct_files[@]}" -eq 220 ] || { echo "expected 220 c-testsuite units, got ${#ct_files[@]}" >&2; exit 1; }
rad_build="$inputs/raddebugger/build"; mkdir -p "$rad_build"
rad_inc=(-nostdinc -I../src -I../local)
if [ -d "$inputs/headers/gui" ]; then
    rad_inc+=(-I../../headers/gui/freetype2 -I../../headers/gui/libpng16 -isystem ../../headers/gui -isystem ../../headers/clang -isystem ../../headers/system)
else
    for flag in $(pkg-config --cflags freetype2 2>/dev/null || true); do rad_inc+=("$flag"); done
    rad_inc+=(-isystem "$(clang -print-resource-dir)/include" -isystem /usr/include/x86_64-linux-gnu -isystem /usr/include)
fi
rad_flags=(-c -w -O0 -mcx16 -DBUILD_DEBUG=1 -D_GNU_SOURCE -D_USE_MATH_DEFINES -Dstrdup=_strdup -Dgnu_printf=printf -DLNX_WM_ICON=1 '-DBUILD_GIT_HASH="5b0d5f6"' -DBUILD_GIT_HASH_FULL=5b0d5f67a46af5fffa52322e95a116dabf393103 "${rad_inc[@]}")
run_bench() {
    local label=$1 bytes=$2 cwd=$3; shift 3
    local arms=() n
    for n in 0 528 1056 1584 2112 2640 3168 3696; do
        [ ${#arms[@]} -gt 0 ] && arms+=(:::)
        arms+=("p$n" "$W/bin/cc-p$n" "$@")
    done
    "$W/lock.sh" timeout -k 5 118 "$W/bin/wf_bench" --cpu 2 --reps 31 --repeat 2 --sibling-max 2 --bytes "$bytes" -C "$cwd" --copies 4 --copy-dir "$tmp/copies" --raw "$out/$label.raw" --pair -- "${arms[@]}" > "$out/$label.txt" 2> "$out/$label.err"
    local rc=$?
    echo "$label rc=$rc $(date -u +%H:%M:%S)"
}
run_bench sqlite3 9507037 "$tmp/sqlite" -w -c -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION "-I$corpus/sqlite" "$corpus/sqlite/sqlite3.c" -o "$tmp/sqlite/sqlite3.o"
run_bench lua33 0 "$tmp/lua" -w -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX -c "${lua_files[@]}"
run_bench musl1336 0 "$tmp/musl" -w -std=c99 -nostdinc -ffreestanding -D_XOPEN_SOURCE=700 "-I$corpus/libc/musl/arch/x86_64" "-I$corpus/libc/musl/arch/generic" "-I$corpus/musl-generated/obj/src/internal" "-I$corpus/libc/musl/src/include" "-I$corpus/libc/musl/src/internal" "-I$corpus/musl-generated/obj/include" "-I$corpus/libc/musl/include" -c "${musl_files[@]}"
run_bench ctest220 0 "$tmp/ctest" -w -c "${ct_files[@]}"
run_bench raddbg 0 "$rad_build" "${rad_flags[@]}" ../src/raddbg/raddbg_main.c -o "$tmp/rad/raddbg.o"
run_bench radbin 0 "$rad_build" "${rad_flags[@]}" ../src/radbin/radbin_main.c -o "$tmp/rad/radbin.o"
run_bench lnk 0 "$rad_build" "${rad_flags[@]}" ../src/linker/lnk.c -o "$tmp/rad/lnk.o"
echo SWEEP-DONE
