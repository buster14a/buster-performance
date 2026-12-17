#!/bin/sh
# usage: run.sh WF  -- compiles each test with the wavefront driver WF and with clang, and prints what differs.
set -u
wf="$1"
for f in pragma pragma2 pragma3 pragma4 pragma5 pragma6 pragma7 weak digraph digraph2; do
    echo "== $f.c"
    sed 's/^/    /' "$f.c"
    "$wf" -c "$f.c" -o "/tmp/wf_$f.o" > "/tmp/wf_$f.log" 2>&1
    st=$?
    sed 's/^/    wf: /' "/tmp/wf_$f.log"
    echo "    wf exit status: $st"
    clang -c "$f.c" -o "/tmp/cl_$f.o" 2>&1 | sed 's/^/    clang: /'
    for side in wf cl; do
        o="/tmp/${side}_$f.o"
        echo "    $side .data: $(objdump -s -j .data "$o" 2>/dev/null | sed -n '5,$p' | tr -s ' ' | tr '\n' ' ')"
        echo "    $side symbols: $(readelf -s -W "$o" | awk 'NR>3 && $4!="SECTION" && $4!="FILE" {printf "%s %s %s %s %s; ", $8, $4, $5, $6, ($7=="UND"?"UND":"def")}')"
    done
done
