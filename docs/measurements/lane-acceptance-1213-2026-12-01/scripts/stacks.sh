#!/usr/bin/env bash
# stacks.sh OUT BUILD: inside one hold, the build's musl and synth commands by 8 lanes under `perf record -g` of kernel
# cycles; the call chains that reach compaction (isolate_migratepages_block, compact_zone, migrate_pages) and the huge
# page clears (clear_page_erms), folded by caller, to OUT.
set -u
D=$HOME/buster-fast-bench/1213-claude
out=$1 b=$2
unset CPATH C_INCLUDE_PATH
export SOURCE_DATE_EPOCH=1792454400 LC_ALL=C
corpus=/var/lib/buster-9700x/corpora/preprocessor-391e729af658
musl=$corpus/libc/musl
mopts=(-std=c99 -nostdinc -ffreestanding -D_XOPEN_SOURCE=700 -I "$musl/arch/x86_64" -I "$musl/arch/generic"
    -I "$corpus/musl-generated/obj/src/internal" -I "$musl/src/include" -I "$musl/src/internal"
    -I "$corpus/musl-generated/obj/include" -I "$musl/include")
copts=(--predefines "$corpus/provenance/gnu17-pinned-predefines.txt" --target=x86_64-linux-gnu -march=znver5 -std=gnu17 -nostdinc
    -isystem "$corpus/headers/usr/lib/clang/23/include" -isystem "$corpus/headers/usr/local/include" -isystem "$corpus/headers/usr/include")
mapfile -t munits < $D/musl.txt
sunits=($D/synth/*.c)
work=/dev/shm/1213-claude/stacks
mkdir -p "$out" "$work"
cd "$work"
{ date -u +%FT%TZ; free -m; cat /proc/buddyinfo; } > "$out/host-$b.txt"
perf record -q -g -e cycles:k -c 50021 -o "$work/musl8.data" -- taskset -c 0-7 "$D/bin/$b" --lanes 8 -c "${mopts[@]}" "${munits[@]}" > /dev/null 2>&1
perf record -q -g -e cycles:k -c 50021 -o "$work/synth8.data" -- bash -c 'for i in 1 2 3; do taskset -c 0-7 "$@" > /dev/null 2>&1; done' x "$D/bin/$b" --lanes 8 -c "${copts[@]}" "${sunits[@]}"
for w in musl8 synth8; do
    perf script -i "$work/$w.data" -F period,ip,sym 2> /dev/null | gzip -1 -c > "$out/script-$b-$w.txt.gz"
done
rm -rf "$work"
