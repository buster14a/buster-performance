#!/bin/bash
# hold.sh PAD ROUNDS ARM...: one hold of the 9700X's lock (through exclusive.sh): speedtest1, Lua's five scripts, radbin and radlink of each arm,
# on CPU 2, arms rotated, every second round backwards. Appends "program arm round exit cycles:u cycles:k instructions:u branch-misses:u output".
export LC_ALL=C; D=$(cd "$(dirname "$0")" && pwd); pad=$1; rounds=$2; shift 2; arms=("$@"); A=$#
W=/dev/shm/5620r; rm -rf "$W"; mkdir -p "$W" "$D/out"; o=$D/out/run.p$pad.txt; EV=cycles:u,cycles:k,instructions:u,branch-misses:u
{ echo "# pad $pad rounds $rounds ${arms[*]} $(date -u +%FT%TZ) load $(cut -d' ' -f1-3 /proc/loadavg) $(uname -r)"; ps -eo psr,pcpu,etimes,comm --sort=-pcpu | sed -n 2,4p | sed 's/^/# /'; } >> "$o"
for a in "${arms[@]}"; do for p in st lua rad link; do cp "$D/prog/$a.$p.$pad" "$W/$a.$p" && chmod +x "$W/$a.$p" || { echo "# FAIL no $a.$p.$pad" >> "$o"; exit 1; }; echo "# $a.$p $(sha256sum < "$W/$a.$p" | cut -c1-16)" >> "$o"; done; done
one() { local p=$1 a=$2 r=$3 s; shift 3; perf stat -x, -e $EV -o "$W/s" taskset -c 2 "$@" > "$W/t" 2>&1; s=$?; echo "$p $a $r $s $(grep -E 'cycles|instr|branch' "$W/s" | cut -d, -f1 | tr '\n' ' ')$(grep -v 'TOTAL\|\.[0-9][0-9][0-9]s$' "$W/t" | md5sum | cut -c1-8)" >> "$o"; }
for ((r = 0; r <= rounds; r += 1)); do
    for ((i = 0; i < A; i += 1)); do
        a=${arms[$(( ((r % 2 ? A - 1 - i : i) + r) % A ))]}
        (cd "$W" && one st $a $r "$W/$a.st" --size 25 --verify --testset main)
        for s in arithmetic calls closures strings tables; do (cd "$D/lua" && one lua.$s $a $r "$W/$a.lua" $s.lua); done
        rm -f "$W/x.rdi"; one rad $a $r "$W/$a.rad" --rdi "$D/radbin_c0g" --out:"$W/x.rdi" --thread_count:1
        rm -f "$W"/out.*; (cd "$D/coff" && one link $a $r "$W/$a.link" /BREPRO /NODEFAULTLIB /ENTRY:mainCRTStartup /SUBSYSTEM:CONSOLE /DEBUG:FULL /RAD_DEBUG /RAD_WORKERS:1 "/OUT:$W/out.exe" "/PDB:$W/out.pdb" @objs.rsp)
        [ $r != 1 ] || echo "# files $a $(sha256sum "$W"/out.exe "$W"/out.pdb "$W/x.rdi" | cut -c1-12 | tr '\n' ' ')" >> "$o"
    done
done
echo "# end $(date -u +%FT%TZ) load $(cut -d' ' -f1-3 /proc/loadavg)" >> "$o"; rm -rf "$W"
