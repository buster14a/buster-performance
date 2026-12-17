#!/bin/sh
# usage: digraph-pp.sh WF  -- the preprocessor's digraphs (%: and %:%:) in skipped groups, macro bodies, strings and
# comments, compiled with the wavefront driver WF and with clang (buster#5303).
set -u
wf="$1"
T=$(mktemp -d)
for f in digraph-skip digraph-skip2 digraph-paste digraph-str digraph-in-string digraph-in-comment; do
    echo "== $f.c"
    sed 's/^/    /' "$f.c"
    "$wf" -c "$f.c" -o "$T/wf_$f.o" > "$T/wf_$f.log" 2>&1
    st=$?
    sed 's/^/    wf: /' "$T/wf_$f.log"
    echo "    wf exit status: $st"
    clang -c "$f.c" -o "$T/cl_$f.o" 2>&1 | sed 's/^/    clang: /'
    for side in wf cl; do
        o="$T/${side}_$f.o"
        for sec in .data .rodata; do
            bytes=$(objdump -s -j $sec "$o" 2>/dev/null | sed -n '5,$p' | tr -s ' ' | tr '\n' ' ')
            [ -n "$bytes" ] && echo "    $side $sec: $bytes"
        done
        echo "    $side symbols: $(readelf -s -W "$o" | awk 'NR>3 && $4!="SECTION" && $4!="FILE" {printf "%s %s %s %s; ", $8, $4, $5, ($7=="UND"?"UND":"def")}')"
    done
done
echo "wf sha256 $(sha256sum "$wf" | cut -d' ' -f1); $(clang --version | head -1)"
rm -rf "$T"
