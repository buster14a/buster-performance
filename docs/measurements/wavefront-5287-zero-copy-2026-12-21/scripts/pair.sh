#!/usr/bin/env bash
# Paired main-versus-head wf_bench runs for #5287, one lock grant per wf_bench run: main, head and main again (the
# A/A control) interleaved, CPU 2, two runs of each arm per round. usage: pair.sh OUTDIR PAD...
set -uo pipefail
W=$HOME/buster-fast-bench/5287-claude
out=$(realpath -m "$1"); shift
mkdir -p "$out"
export PATH=$HOME/.cache/buster/benchpress-clang/efdd1dbd089b99bfcfcde7b8eb1236163f2e88df5a981cca4f783ec9cb5e0378/bin:$PATH
inputs=$W/inputs
corpus=$inputs/corpus
tmp="$(mktemp -d /dev/shm/wavefront-bench-5287.XXXXXX)"
trap 'rm -rf -- "$tmp"' EXIT
mkdir -p "$tmp/sqlite" "$tmp/rad"
rad_tree="$inputs/raddebugger"
rad_build="$rad_tree/build"
mkdir -p "$rad_build"
rad_inc=(-nostdinc -I../src -I../local)
for flag in $(pkg-config --cflags freetype2 2>/dev/null || true); do rad_inc+=("$flag"); done
rad_inc+=(-isystem "$(clang -print-resource-dir)/include" -isystem /usr/include/x86_64-linux-gnu -isystem /usr/include)
rad_flags=(-c -w -O0 -mcx16 -DBUILD_DEBUG=1 -D_GNU_SOURCE -D_USE_MATH_DEFINES -Dstrdup=_strdup -Dgnu_printf=printf -DLNX_WM_ICON=1 '-DBUILD_GIT_HASH="5b0d5f6"' -DBUILD_GIT_HASH_FULL=5b0d5f67a46af5fffa52322e95a116dabf393103 "${rad_inc[@]}")
run_bench() {
    local label=$1 pad=$2 reps=$3 bytes=$4 cwd=$5
    shift 5
    local base_cc=$W/bin/base/buster-wf-cc-p$pad head_cc=$W/bin/head/buster-wf-cc-p$pad
    printf 'wavefront-corpus %s pad %s\n' "$label" "$pad"
    "$W/lock.sh" timeout -k 5 500 "$W/bin/head/wf_bench" --cpu 2 --reps "$reps" --repeat 2 --sibling-max 2 --bytes "$bytes" -C "$cwd" --raw "$out/$label-p$pad.raw" --pair -- \
        main "$base_cc" "$@" ::: head "$head_cc" "$@" ::: main-again "$base_cc" "$@" > "$out/$label-p$pad.txt" 2> "$out/$label-p$pad.err"
    echo "rc=$?"
    grep -E 'ratio|median' "$out/$label-p$pad.txt" | tail -12
}
for pad in "$@"; do
    run_bench raddbg $pad 11 0 "$rad_build" "${rad_flags[@]}" ../src/raddbg/raddbg_main.c -o "$tmp/rad/raddbg.o"
    run_bench radbin $pad 21 0 "$rad_build" "${rad_flags[@]}" ../src/radbin/radbin_main.c -o "$tmp/rad/radbin.o"
    run_bench lnk $pad 21 0 "$rad_build" "${rad_flags[@]}" ../src/linker/lnk.c -o "$tmp/rad/lnk.o"
    run_bench sqlite3 $pad 31 9507037 "$tmp/sqlite" -w -c -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION "-I$corpus/sqlite" "$corpus/sqlite/sqlite3.c" -o "$tmp/sqlite/sqlite3.o"
done
echo PAIR-DONE
