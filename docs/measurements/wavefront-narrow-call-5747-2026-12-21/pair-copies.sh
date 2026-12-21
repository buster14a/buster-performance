#!/usr/bin/env bash
# Paired main-versus-head wf_bench runs for #5557/#5669 on the corpora of 9700x.yml's wavefront block, one lock grant
# per wf_bench run: fresh file copies main-a, head-a, main-b, head-b interleaved (a copy of the same binary in another file reads up to 1.5% apart on this host), CPU 2, two runs of each arm per round.
# usage: pair.sh OUTDIR
set -uo pipefail
W=$HOME/buster-fast-bench/5669-claude
out=$1
mkdir -p "$out"
export PATH=$HOME/.cache/buster/benchpress-clang/efdd1dbd089b99bfcfcde7b8eb1236163f2e88df5a981cca4f783ec9cb5e0378/bin:$PATH
inputs=$W/inputs
corpus=$inputs/corpus
lua_src=$inputs/lua/src
ctest=$inputs/c-testsuite/tests/single-exec
rad_root=$inputs
tmp="$(mktemp -d /dev/shm/wavefront-bench-5669.XXXXXX)"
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
run_bench() {
    local label=$1 pad=$2 reps=$3 bytes=$4 cwd=$5
    shift 5
    local cdir=$out/bin-$label-p$pad
    rm -rf $cdir && mkdir -p $cdir
    cp $W/bin/base/buster-wf-cc-p$pad $cdir/base-a; cp $W/bin/head/buster-wf-cc-p$pad $cdir/head-a
    cp $W/bin/base/buster-wf-cc-p$pad $cdir/base-b; cp $W/bin/head/buster-wf-cc-p$pad $cdir/head-b
    sync
    local base_cc=$cdir/base-a head_cc=$cdir/head-a base2_cc=$cdir/base-b head2_cc=$cdir/head-b
    printf 'wavefront-corpus %s pad %s\n' "$label" "$pad"
    "$W/lock.sh" timeout -k 5 500 "$W/bin/head/wf_bench" --cpu 2 --reps "$reps" --repeat 2 --sibling-max 2 --bytes "$bytes" -C "$cwd" --raw "$out/$label-p$pad.raw" --pair -- \
        main "$base_cc" "$@" ::: head "$head_cc" "$@" ::: main-b "$base2_cc" "$@" ::: head-b "$head2_cc" "$@" > "$out/$label-p$pad.txt" 2> "$out/$label-p$pad.err"
    echo "rc=$?"
    rm -rf $cdir
    grep -E 'ratio|median' "$out/$label-p$pad.txt" | tail -12
}
"$W/lock.sh" timeout -k 5 60 "$W/bin/head/wf_bench" --check-placements "$W"/bin/head/buster-wf-cc-p{0,16,32,48,1040} > "$out/placements-head.txt" 2>&1; echo "placements head rc=$?"
"$W/lock.sh" timeout -k 5 60 "$W/bin/head/wf_bench" --check-placements "$W"/bin/base/buster-wf-cc-p{0,16,32,48,1040} > "$out/placements-base.txt" 2>&1; echo "placements base rc=$?"
for pad in 0 16 32 48 1040; do
    run_bench sqlite3 $pad 31 9507037 "$tmp/sqlite" -w -c -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION "-I$corpus/sqlite" "$corpus/sqlite/sqlite3.c" -o "$tmp/sqlite/sqlite3.o"
done
for pad in 0 16 1040; do
    run_bench lua33 $pad 21 0 "$tmp/lua" -w -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX -c "${lua_files[@]}"
    run_bench musl1268 $pad 11 0 "$tmp/musl" -w -std=c99 -nostdinc -ffreestanding -D_XOPEN_SOURCE=700 "-I$corpus/libc/musl/arch/x86_64" "-I$corpus/libc/musl/arch/generic" "-I$corpus/musl-generated/obj/src/internal" "-I$corpus/libc/musl/src/include" "-I$corpus/libc/musl/src/internal" "-I$corpus/musl-generated/obj/include" "-I$corpus/libc/musl/include" -c "${musl_files[@]}"
    run_bench ctest220 $pad 21 0 "$tmp/ctest" -w -c "${ct_files[@]}"
    run_bench raddbg $pad 11 0 "$rad_build" "${rad_flags[@]}" ../src/raddbg/raddbg_main.c -o "$tmp/rad/raddbg.o"
    run_bench radbin $pad 21 0 "$rad_build" "${rad_flags[@]}" ../src/radbin/radbin_main.c -o "$tmp/rad/radbin.o"
    run_bench lnk $pad 21 0 "$rad_build" "${rad_flags[@]}" ../src/linker/lnk.c -o "$tmp/rad/lnk.o"
done
echo PAIR-DONE
