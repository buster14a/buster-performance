#!/bin/bash
# hold-gaps.sh ROUNDS "SEEDS" ARM...: the four programs of each arm at the placements of these seeds, on CPU 2, arms rotated, in one hold.
# Appends "program arm round exit cycles:u cycles:k instructions:u branch-misses:u output seed" to out/gaps.txt.
export LC_ALL=C; D=$(cd "$(dirname "$0")" && pwd); dir=$1; rounds=$2; seeds=$3; shift 3; arms=("$@"); A=$#
W=/dev/shm/6075g; rm -rf "$W"; mkdir -p "$W" "$D/out"; o=$D/out/$dir.txt; EV=cycles:u,cycles:k,instructions:u,branch-misses:u
echo "# rounds $rounds seeds $seeds ${arms[*]} $(date -u +%FT%TZ) load $(cut -d' ' -f1-3 /proc/loadavg) $(uname -r)" >> "$o"
for s in $seeds; do for a in "${arms[@]}"; do for p in st lua rad link; do cp "$D/$dir/$a.$p.$s" "$W/" || { echo "# FAIL no $a.$p.$s" >> "$o"; exit 1; }; done; done; done
one() { local p=$1 a=$2 r=$3 k=$4 s; shift 4; ${PERF:-perf stat -x, -e $EV -o "$W/s"} taskset -c 2 "$@" > "$W/t" 2>&1; s=$?; echo "$p $a $r $s $(grep -E 'cycles|instr|branch' "$W/s" 2>/dev/null | cut -d, -f1 | tr '\n' ' ')$(grep -v 'TOTAL\|\.[0-9][0-9][0-9]s$' "$W/t" | md5sum | cut -c1-8) $k" >> "$o"; }
for ((r = 1; r <= rounds; r += 1)); do for k in $seeds; do for ((i = 0; i < A; i += 1)); do
    a=${arms[$(( ((r % 2 ? A - 1 - i : i) + r + k) % A ))]}
    (cd "$W" && one st $a $r $k "$W/$a.st.$k" --size 25 --verify --testset main)
    for s in arithmetic calls closures strings tables; do (cd "$D/lua" && one lua.$s $a $r $k "$W/$a.lua.$k" $s.lua); done
    rm -f "$W/x.rdi"; one rad $a $r $k "$W/$a.rad.$k" --rdi "$D/radbin_c0g" --out:"$W/x.rdi" --thread_count:1
    rm -f "$W"/out.*; (cd "$D/coff" && one link $a $r $k "$W/$a.link.$k" /BREPRO /NODEFAULTLIB /ENTRY:mainCRTStartup /SUBSYSTEM:CONSOLE /DEBUG:FULL /RAD_DEBUG /RAD_WORKERS:1 "/OUT:$W/out.exe" "/PDB:$W/out.pdb" @objs.rsp)
    [ $r != 1 ] || echo "# files $a $k $(sha256sum "$W"/out.exe "$W"/out.pdb "$W/x.rdi" | cut -c1-12 | tr '\n' ' ')" >> "$o"
done; done; done
echo "# end $(date -u +%FT%TZ) load $(cut -d' ' -f1-3 /proc/loadavg)" >> "$o"; rm -rf "$W"
