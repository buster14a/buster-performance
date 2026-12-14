#!/usr/bin/env bash
# advice.sh OUT BUILD: inside one hold, the build's musl command by 1 and 8 lanes under `strace -f` of its memory calls;
# each call's name, advice and length to OUT (counts only: strace slows the calls it traces).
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
mapfile -t munits < $D/musl.txt
work=/dev/shm/1213-claude/advice
mkdir -p "$out"
for lanes in 1 8; do
    cpus=2; [ $lanes = 8 ] && cpus=0-7
    rm -rf "$work"; mkdir -p "$work"
    (cd "$work" && strace -f -e trace=madvise,process_madvise,munmap,mprotect -o "$work/trace.txt" -- taskset -c $cpus "$D/bin/$b" --lanes $lanes -c "${mopts[@]}" "${munits[@]}" > /dev/null 2>&1)
    echo "$b musl$lanes $?" >> "$out/status.txt"
    gzip -c "$work/trace.txt" > "$out/trace-$b-musl$lanes.txt.gz"
done
rm -rf "$work"
