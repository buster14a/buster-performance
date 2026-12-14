#!/bin/bash
# gate.sh OUT ROUNDS VARIANT...: the verifier's ticks per size bin (compiler-tVARIANT, the timing patch) over -c --tier1
# of sqlite3.c, Lua and musl on one lane, and benchmark-ir / benchmark-ir-source --only verify (compiler-VARIANT), the
# variants' order turning each round. Run under the lock, on CPU 2.
set -uo pipefail
cd ~/buster-fast-bench/4317-claude-fable || exit 1
D=$PWD
out=$D/$1; rounds=$2; shift 2
variants=("$@")
mkdir -p "$out"
corpus=/var/lib/buster-9700x/corpora/preprocessor-391e729af658
sqlite=$corpus/sqlite
musl=$corpus/libc/musl
lua=$HOME/buster-fast-bench/3449-claude-fable/lua-5.4.8/src
export LC_ALL=C
files=()
declare -A seen
for f in "$musl"/src/*/*.c "$musl"/src/*/x86_64/*.c; do
    b=${f##*/}
    if [[ -z ${seen[$b]:-} ]]; then seen[$b]=1; files+=("$f"); fi
done
S=(-DSQLITE_OMIT_LOAD_EXTENSION -DSQLITE_THREADSAFE=0 -DSQLITE_ENABLE_MEMSYS5 -DSQLITE_ENABLE_RTREE -I"$sqlite" "$sqlite/sqlite3.c")
M=(-std=c99 -nostdinc -ffreestanding -D_XOPEN_SOURCE=700 -I "$musl/arch/x86_64" -I "$musl/arch/generic" -I "$corpus/musl-generated/obj/src/internal" -I "$musl/src/include" -I "$musl/src/internal" -I "$corpus/musl-generated/obj/include" -I "$musl/include")
source_options=(--predefines $corpus/provenance/gnu17-pinned-predefines.txt --no-default-config --target=x86_64-linux-gnu -march=znver5 -std=gnu17 -nostdinc -isystem $corpus/headers/usr/lib/clang/23/include -isystem $corpus/headers/usr/local/include -isystem $corpus/headers/usr/include $corpus/sqlite/sqlite3.c)
work=/dev/shm/claude-fable-4317
rm -rf "$work"; mkdir -p "$work"
n=${#variants[@]}
date -u +%FT%TZ > "$out/start"
for ((r = 0; r < rounds; r++)); do
    for ((k = 0; k < n; k++)); do
        v=${variants[$(((k + r) % n))]}
        for input in sqlite lua musl; do
            for mode in tier1 all; do
                [ "$mode" = all ] && [ "$input" != sqlite ] && continue
                [ "$mode" = all ] && opt=(--tier1 --tier1-passes=+all) || opt=(--tier1)
                rm -rf "$work/o"; mkdir -p "$work/o"
                t=$out/ticks-$v-$input-$mode-$r.bin
                rm -f "$t"
                case $input in
                    sqlite) (cd "$work/o" && BUSTER_VERIFY_TICKS=$t taskset -c 2 "$D/compiler-t$v" -c "${opt[@]}" --lanes 1 "${S[@]}" -o sqlite3.o > /dev/null 2>> "$out/stderr.txt") ;;
                    lua) (cd "$work/o" && BUSTER_VERIFY_TICKS=$t taskset -c 2 "$D/compiler-t$v" -c "${opt[@]}" --lanes 1 "$lua"/*.c > /dev/null 2>> "$out/stderr.txt") ;;
                    musl) (cd "$work/o" && BUSTER_VERIFY_TICKS=$t taskset -c 2 "$D/compiler-t$v" -c "${opt[@]}" --lanes 1 "${M[@]}" "${files[@]}" > /dev/null 2>> "$out/stderr.txt") ;;
                esac
                echo "$v $input $mode $r: $?" >> "$out/status.txt"
            done
        done
        : > "$out/benchmark-ir-$v-$r.txt"
        for size in 32 128 512 2048 8192 32768 262144; do
            taskset -c 2 "$D/compiler-$v" benchmark-ir --only verify --instructions $size >> "$out/benchmark-ir-$v-$r.txt" 2>&1; echo "$v benchmark-ir $size $r: $?" >> "$out/status.txt"
        done
        taskset -c 2 "$D/compiler-$v" benchmark-ir-source --only verify "${source_options[@]}" > "$out/benchmark-ir-source-$v-$r.txt" 2>&1; echo "$v benchmark-ir-source $r: $?" >> "$out/status.txt"
    done
done
rm -rf "$work"
date -u +%FT%TZ > "$out/end"
echo done > "$out/done"
