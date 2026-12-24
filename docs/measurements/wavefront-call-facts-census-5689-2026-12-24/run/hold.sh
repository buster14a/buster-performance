#!/bin/bash
# hold.sh PROGRAM PAD ROUNDS ARM...: the runs of one hold of the 9700X's lock (call it through exclusive.sh), on CPU 2.
# Each arm's executable is a fresh file; X=Y is a second copy of Y. The arms are rotated, and every second round goes backwards.
export LC_ALL=C; D=$(cd "$(dirname "$0")" && pwd); name=$1; pad=$2; rounds=$3; shift 3; arms=("$@"); A=$#
W=/dev/shm/5689c; rm -rf "$W"; mkdir -p "$W" "$D/out"; o=$D/out/$name.${arms[0]}.p$pad.txt
EV=cycles:u,instructions:u,branch-misses:u,cycles:k
{ echo "# $name $pad $rounds ${arms[*]} $(date -u +%FT%TZ) load $(cut -d' ' -f1-3 /proc/loadavg) $(uname -r)"; } >> "$o"
for a in "${arms[@]}"; do
    src=$D/prog/${a#*=}.$name.$pad
    cp "$src" "$W/${a%%=*}" && chmod +x "$W/${a%%=*}" && echo "# ${a%%=*} $(sha256sum < "$src" | cut -c1-16)" >> "$o" || { echo "# FAIL no $src" >> "$o"; exit 1; }
done
one() { # ARM ROUND COMMAND...: arm, round, exit status, the counts
    local a=$1 r=$2 s; shift 2
    perf stat -x, -e $EV -o "$W/st" taskset -c 2 "$@" > "$W/out" 2>&1; s=$?
    echo "$a $r $s $(grep -E 'cycles|instr|branch' "$W/st" | cut -d, -f1 | tr '\n' ' ')$(grep -v 'TOTAL\|\.[0-9][0-9][0-9]s$' "$W/out" | md5sum | cut -c1-8)$HASH" >> "$o"
}
for ((r = 0; r <= rounds; r += 1)); do # round 0 isn't counted
    for ((i = 0; i < A; i += 1)); do
        a=${arms[$(( ((r % 2 ? A - 1 - i : i) + r) % A ))]}; a=${a%%=*}
        case $name in
            st) (cd "$W" && one "$a" $r "$W/$a" --size 25 --verify --testset main);;
            lua) for s in arithmetic calls closures strings tables; do (cd "$D/in/lua_scripts" && one "$s:$a" $r "$W/$a" $s.lua); done;;
            link) rm -f "$W"/x.*; (cd "$D/coff" && one "$a" $r "$W/$a" /BREPRO /NODEFAULTLIB /ENTRY:mainCRTStartup /SUBSYSTEM:CONSOLE /DEBUG:FULL /RAD_DEBUG /RAD_WORKERS:1 "/OUT:$W/x.exe" "/PDB:$W/x.pdb" @objs.rsp)
                  [ $r = 0 ] && echo "# files $a $(sha256sum "$W"/x.exe "$W"/x.pdb | cut -c1-12 | tr '\n' ' ')" >> "$o";;
            rad) rm -f "$W/x.rdi"; one "$a" $r "$W/$a" --rdi "$D/in/radbin_c0g" --out:"$W/x.rdi" --thread_count:1
                 [ $r = 0 ] && echo "# files $a $(sha256sum < "$W/x.rdi" | cut -c1-12)" >> "$o";;
        esac
    done
done
echo "# end $(date -u +%FT%TZ) load $(cut -d' ' -f1-3 /proc/loadavg)" >> "$o"; rm -rf "$W"
