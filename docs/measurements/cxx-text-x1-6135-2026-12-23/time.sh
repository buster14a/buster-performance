#!/bin/bash
# Times buster-wf-cxx on the 9700X, whole fresh processes under perf stat. usage: time.sh text | index | tiny | pages
# Run from the work directory, which holds corpus/ (X0's), scripts/flags.sh (X0's), bin1/ (build.sh's output), bin8/ and gen/
# (X0's prototype, X0's text/build.sh and gen.py). Each call is one hold of the machine's lock (exclusive.sh time.sh ...).
#   text     --text of X0's 17 units at 8 placements, with X0's prototype at the same ones
#   index    --index and --text of the same units at 8 placements
#   tiny     three small units, and the containers unit, with --text and --index
#   pages    2 MiB pages that a process of each of those takes, from the kernel's own count over 100 processes
set -euo pipefail
export LC_ALL=C
here=$(pwd); export X0=$here/corpus GEN=$here/gen
. scripts/flags.sh
: "${R:=9}" "${CPU:=2}" "${PADS:=0 528 1056 1584 2112 2640 3168 3696}"
mkdir -p out1
ev=cycles:u,cycles:k,instructions:u,branch-misses:u,page-faults
busy() { echo "# $1 load $(cat /proc/loadavg)"; ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | sed -n 2,4p | sed 's/^/# /'; }
stat() { taskset -c "$CPU" "$@" > /dev/null 2>&1 || true; taskset -c "$CPU" perf stat -x, -r "$R" -e $ev "$@" 2>&1 > /dev/null; }
small() { # label, flags and file of the small units
    mkdir -p tiny
    : > tiny/none.cpp
    printf '#include <cstdio>\nint main() { puts("hello"); }\n' > tiny/cstdio.cpp
    printf '#include <vector>\nstd::vector<int> v;\n' > tiny/vector.cpp
    for u in none cstdio vector; do echo "$u $(x0_flags containers) tiny/$u.cpp"; done
    echo "containers $(x0_flags containers) $(x0_src containers)"
}
case $1 in
text)
    for n in $PADS; do
        [ "$n" = 0 ] && p= || p=-p$n
        out=out1/text-$n.txt
        busy before > "$out"
        for u in $(x0_units); do
            std=$(x0_row "$u" | cut -f2)
            echo "= $u x1"
            stat bin1/cxx$p $(x0_flags "$u") --text $(x0_src "$u")
            echo "= $u x0"
            export X0_STD=$std
            stat bin8/x0-cxx$p -nostdinc $(x0_flags "$u" | sed 's/-std=[^ ]*//; s/-nostdinc++//; s/-nostdinc//') -include $GEN/delta-$std.h -c $(x0_src "$u") -o /dev/null
        done >> "$out"
        busy after >> "$out"
    done
    ;;
index)
    for n in $PADS; do
        [ "$n" = 0 ] && p= || p=-p$n
        out=out1/index-$n.txt
        busy before > "$out"
        for u in $(x0_units); do
            for m in text index; do
                echo "= $u $m"
                stat bin1/cxx$p $(x0_flags "$u") --$m $(x0_src "$u")
            done
        done >> "$out"
        busy after >> "$out"
    done
    ;;
tiny)
    out=out1/tiny.txt
    busy before > "$out"
    small | while read -r u args; do
        for m in text index; do
            echo "= $u $m"
            R=200 stat bin1/cxx --$m $args
        done
    done >> "$out"
    busy after >> "$out"
    ;;
pages)
    out=out1/pages.txt
    { echo "# $(cat /sys/kernel/mm/transparent_hugepage/enabled) $(cat /sys/kernel/mm/transparent_hugepage/defrag)"
      small | while read -r u args; do
        for m in text index; do
            a=$(awk '$1 == "thp_fault_alloc" {print $2}' /proc/vmstat)
            for ((i = 0; i < 100; i++)); do taskset -c "$CPU" bin1/cxx --$m $args > /dev/null; done
            b=$(awk '$1 == "thp_fault_alloc" {print $2}' /proc/vmstat)
            echo "$u $m $((b - a)) 2 MiB pages in 100 processes"
        done
      done; } > "$out"
    ;;
esac
