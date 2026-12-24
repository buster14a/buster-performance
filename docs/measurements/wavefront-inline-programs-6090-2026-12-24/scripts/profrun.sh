#!/bin/bash
# profrun.sh ARM...: where radlink's and radbin's user cycles go, by function
export LC_ALL=C; D=$(cd "$(dirname "$0")" && pwd); W=/dev/shm/6090u; mkdir -p "$W" "$D/prof"
for a in "$@"; do
    cp "$D/prog/$a.link.0" "$D/prog/$a.rad.0" "$W/"
    (cd "$D/coff" && taskset -c 2 perf record -q -e cycles:u -c 1000003 -o "$W/p" "$W/$a.link.0" /BREPRO /NODEFAULTLIB /ENTRY:mainCRTStartup /SUBSYSTEM:CONSOLE /DEBUG:FULL /RAD_DEBUG /RAD_WORKERS:1 "/OUT:$W/out.exe" "/PDB:$W/out.pdb" @objs.rsp > /dev/null 2>&1)
    perf script -i "$W/p" -F ip,sym 2> /dev/null | awk '{print $2}' | sort | uniq -c | sort -rn > "$D/prof/link.$a.txt"
    perf script -i "$W/p" -F ip,sym 2> /dev/null | sort | uniq -c | sort -rn | head -400 > "$D/prof/link.$a.ips"
    for i in 1 2 3 4 5 6; do taskset -c 2 perf record -q -e cycles:u -c 250007 -o "$W/q$i" "$W/$a.rad.0" --rdi "$D/radbin_c0g" --out:"$W/x.rdi" --thread_count:1 > /dev/null 2>&1; done
    for i in 1 2 3 4 5 6; do perf script -i "$W/q$i" -F ip,sym 2> /dev/null; done | tee "$W/all" | awk '{print $2}' | sort | uniq -c | sort -rn > "$D/prof/rad.$a.txt"
    sort "$W/all" | uniq -c | sort -rn | head -400 > "$D/prof/rad.$a.ips"
done
rm -rf "$W"
