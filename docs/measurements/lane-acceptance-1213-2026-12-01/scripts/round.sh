#!/usr/bin/env bash
# round.sh OUT ROUND BUILD...: one round, inside one hold of the lock. Each cell (a workload by a lane count) runs every
# build in an order rotated by round and cell, each run under perf stat (user and kernel cycles, user instructions)
# around bin/rusage (wall, user, system, peak RSS, faults, the TLB shootdowns every CPU took). Rows to OUT/rows.tsv.
set -u
D=$HOME/buster-fast-bench/1213-claude
out=$1 round=$2; shift 2
builds=("$@")
n=${#builds[@]}
unset CPATH C_INCLUDE_PATH
export SOURCE_DATE_EPOCH=1792454400 LC_ALL=C
corpus=/var/lib/buster-9700x/corpora/preprocessor-391e729af658
musl=$corpus/libc/musl
mopts=(-std=c99 -nostdinc -ffreestanding -D_XOPEN_SOURCE=700 -I "$musl/arch/x86_64" -I "$musl/arch/generic"
    -I "$corpus/musl-generated/obj/src/internal" -I "$musl/src/include" -I "$musl/src/internal"
    -I "$corpus/musl-generated/obj/include" -I "$musl/include")
copts=(--predefines "$corpus/provenance/gnu17-pinned-predefines.txt" --target=x86_64-linux-gnu -march=znver5 -std=gnu17 -nostdinc
    -isystem "$corpus/headers/usr/lib/clang/23/include" -isystem "$corpus/headers/usr/local/include" -isystem "$corpus/headers/usr/include")
lopts=(-std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX -w)
mapfile -t munits < $D/musl.txt
mapfile -t lunits < $D/lua.txt
sunits=($D/synth/*.c)
work=/dev/shm/1213-claude
mkdir -p "$out" "$work"
{ echo "round $round $(date -u +%FT%TZ)"; cat /proc/loadavg; ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -8; } >> "$out/host.txt"
cpus_of() { case $1 in 1) echo 2 ;; 2) echo 2,3 ;; 4) echo 2-5 ;; 8) echo 0-7 ;; esac; }
run() { # CELL BUILD REP LANES ARGS...
    local cell=$1 build=$2 rep=$3 lanes=$4; shift 4
    rm -rf "$work/o"; mkdir -p "$work/o"
    rm -f "$work/ru.txt"
    (cd "$work/o" && perf stat -x, -e cycles:u,cycles:k,instructions:u -o "$work/perf.csv" -- \
        $D/bin/rusage "$work/ru.txt" -- taskset -c "$(cpus_of $lanes)" "$D/bin/$build" --lanes "$lanes" "$@" > /dev/null 2> "$work/err.txt")
    local ru perf
    ru=$(cat "$work/ru.txt" 2> /dev/null || echo "-")
    perf=$(awk -F, '$3 ~ /^cycles:u/ { u = $1 } $3 ~ /^cycles:k/ { k = $1 } $3 ~ /^instructions:u/ { i = $1 } END { printf "%s\t%s\t%s", u, k, i }' "$work/perf.csv")
    printf '%s\t%s\t%s\t%s\t%s\t%s\n' "$round" "$cell" "$build" "$rep" "$ru" "$perf" >> "$out/rows.tsv"
    if [ -s "$work/err.txt" ]; then { echo "== $round $cell $build $rep"; head -5 "$work/err.txt"; } >> "$out/stderr.txt"; fi
}
c=0
for lanes in 1 2 4 8; do
    for w in musl synth lua; do
        reps=1; [ $w != musl ] && reps=3
        for ((k = 0; k < n; k += 1)); do
            b=${builds[$(( (k + round + c) % n ))]}
            for ((r = 1; r <= reps; r += 1)); do
                case $w in
                    musl) run musl$lanes $b $r $lanes -c "${mopts[@]}" "${munits[@]}" ;;
                    synth) run synth$lanes $b $r $lanes -c "${copts[@]}" "${sunits[@]}" ;;
                    lua) run lua$lanes $b $r $lanes "${lopts[@]}" -o lua "${lunits[@]}" -lm -ldl ;;
                esac
            done
        done
        c=$((c + 1))
    done
done
for ((k = 0; k < n; k += 1)); do
    b=${builds[$(( (k + round + c) % n ))]}
    for ((r = 1; r <= 3; r += 1)); do
        run sqlite1 $b $r 1 -c "${copts[@]}" "$corpus/sqlite/sqlite3.c"
    done
done
{ echo "round $round end $(date -u +%FT%TZ)"; cat /proc/loadavg; } >> "$out/host.txt"
