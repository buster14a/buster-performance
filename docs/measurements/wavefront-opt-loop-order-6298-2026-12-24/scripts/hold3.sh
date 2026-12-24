#!/bin/bash
# hold.sh PROGRAM PAD ROUNDS ARM...: one hold of the 9700X's lock, on CPU 2. An arm X=Y runs a second copy of Y.
export LC_ALL=C; D=$(cd "$(dirname "$0")" && pwd); name=$1; pad=$2; rounds=$3; shift 3; arms=("$@"); A=$#
W=/dev/shm/6298-three; mkdir -p "$W" "$D/res3"; o=$D/res3/$name.p$pad.txt
echo "# $name $pad $rounds $(date -u +%FT%TZ) load $(cut -d' ' -f1-3 /proc/loadavg) $(uname -r)" >> "$o"
for a in "${arms[@]}"; do cp "$D/out/${a#*=}.$name.$pad" "$W/${a%%=*}" && echo "# ${a%%=*} $(sha256sum < "$W/${a%%=*}" | cut -c1-16)" >> "$o" || exit 1; done
one() { local a=$1 r=$2 s; shift 2
    perf stat -x, -e cycles:u,instructions:u,branch-misses:u,ls_dispatch.ld_dispatch:u,ls_dispatch.store_dispatch:u -o "$W/st" taskset -c 2 "$@" > "$W/txt" 2>&1; s=$?
    echo "$a $r $s $(grep -E 'cycles|instr|branch|dispatch' "$W/st" | cut -d, -f1 | tr '\n' ' ')$(grep -v 'TOTAL\|\.[0-9][0-9][0-9]s$' "$W/txt" | md5sum | cut -c1-8)" >> "$o"; }
for ((r = 0; r <= rounds; r += 1)); do for ((i = 0; i < A; i += 1)); do
    a=${arms[$(( ((r % 2 ? A - 1 - i : i) + r) % A ))]}; a=${a%%=*}
    case $name in
        st) (cd "$W" && one "$a" $r "$W/$a" --size 25 --verify --testset main);;
        lua) for s in arithmetic calls closures strings tables; do (cd "$D/lua" && one "$s:$a" $r "$W/$a" $s.lua); done;;
        rad) rm -f "$W/x.rdi"; one "$a" $r "$W/$a" --rdi "$D/radbin_c0g" --out:"$W/x.rdi" --thread_count:1; echo "# rdi $a $(sha256sum < "$W/x.rdi" | cut -c1-12)" >> "$o";;
        loops) for n in 1 4 16 40; do one "$n:$a" $r "$W/$a" $n; done;;
    esac
done; done
echo "# end $(date -u +%FT%TZ)" >> "$o"; rm -rf "$W"
