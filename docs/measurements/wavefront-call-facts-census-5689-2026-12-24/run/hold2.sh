#!/bin/bash
# hold2.sh PROGRAM ROUNDS TAG: base (b) against constants substituted (s), at 0, 16, 32 and 48 bytes, two fresh files of each, on CPU 2
export LC_ALL=C; D=$(cd "$(dirname "$0")" && pwd); name=$1; rounds=$2; tag=$3; W=/dev/shm/5689c; rm -rf "$W"; mkdir -p "$W" "$D/out2"; o=$D/out2/$name.$tag.txt
EV=cycles:u,instructions:u,branch-misses:u,cycles:k; arms=()
for c in 1 2; do for p in 0 16 32 48; do for a in $([ $(((p / 16 + c) % 2)) = 0 ] && echo b s || echo s b); do
    cp "$D/prog/$a.$name.$p" "$W/$a.$p.$c" && chmod +x "$W/$a.$p.$c" && arms+=("$a.$p.$c") || { echo "# FAIL $a.$name.$p" >> "$o"; exit 1; }
    echo "# $a.$p.$c $(sha256sum < "$W/$a.$p.$c" | cut -c1-16)" >> "$o"; done; done; done
A=${#arms[@]}; echo "# $name $rounds ${arms[*]} $(date -u +%FT%TZ) load $(cut -d' ' -f1-3 /proc/loadavg) $(uname -r)" >> "$o"
one() { local a=$1 r=$2 s; shift 2
    perf stat -x, -e $EV -o "$W/st" taskset -c 2 "$@" > "$W/out" 2>&1; s=$?
    echo "$a $r $s $(grep -E 'cycles|instr|branch' "$W/st" | cut -d, -f1 | tr '\n' ' ')" >> "$o"; }
for ((r = 0; r <= rounds; r += 1)); do for ((i = 0; i < A; i += 1)); do # round 0 isn't counted
    a=${arms[$(( ((r % 2 ? A - 1 - i : i) + r * 5) % A ))]}
    case $name in
        st) (cd "$W" && one "$a" $r "$W/$a" --size 25 --verify --testset main);;
        link) rm -f "$W"/x.*; (cd "$D/coff" && one "$a" $r "$W/$a" /BREPRO /NODEFAULTLIB /ENTRY:mainCRTStartup /SUBSYSTEM:CONSOLE /DEBUG:FULL /RAD_DEBUG /RAD_WORKERS:1 "/OUT:$W/x.exe" "/PDB:$W/x.pdb" @objs.rsp)
              [ $r = 0 ] && echo "# files $a $(sha256sum "$W"/x.exe "$W"/x.pdb | cut -c1-12 | tr '\n' ' ')" >> "$o";;
        rad) rm -f "$W/x.rdi"; one "$a" $r "$W/$a" --rdi "$D/in/radbin_c0g" --out:"$W/x.rdi" --thread_count:1
             [ $r = 0 ] && echo "# files $a $(sha256sum < "$W/x.rdi" | cut -c1-12)" >> "$o";;
    esac
done; done
echo "# end $(date -u +%FT%TZ) load $(cut -d' ' -f1-3 /proc/loadavg)" >> "$o"; rm -rf "$W"
