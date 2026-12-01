#!/usr/bin/env bash
# profile.sh OUT BUILD: inside one hold, the build's musl command by 8 lanes once and synth's by 8 lanes five times, each
# under `perf record -e cycles` of the process (its threads inherit it); the report by symbol to OUT.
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
work=/dev/shm/1213-claude/profile
mkdir -p "$out" "$work"
{ cat /proc/loadavg; ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -6; } > "$out/host-$b.txt"
cd "$work"
perf record -q -e cycles -c 100003 -o "$work/musl8.data" -- taskset -c 0-7 "$D/bin/$b" --lanes 8 -c "${mopts[@]}" "${munits[@]}" > /dev/null 2>&1
echo "musl8 $?" >> "$out/status-$b.txt"
perf record -q -e cycles -c 100003 -o "$work/synth8.data" -- bash -c 'for i in 1 2 3 4 5; do taskset -c 0-7 "$@" > /dev/null 2>&1; done' x "$D/bin/$b" --lanes 8 -c "${copts[@]}" "${sunits[@]}"
echo "synth8 $?" >> "$out/status-$b.txt"
for w in musl8 synth8; do
    perf report -i "$work/$w.data" --stdio --no-children --sort sym -F period,sym -g none --percent-limit 0 2> /dev/null | gzip -c > "$out/report-$b-$w.txt.gz"
    perf report -i "$work/$w.data" --stats 2> /dev/null | grep -E 'SAMPLE|LOST|THROTTLE' > "$out/stats-$b-$w.txt"
done
rm -rf "$work"
