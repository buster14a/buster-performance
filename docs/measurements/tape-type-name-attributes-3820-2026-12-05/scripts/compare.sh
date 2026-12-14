#!/bin/bash
# compare.sh A B: sqlite3.c and the RAD Debugger's units (with and without -g) by the trees A's and B's compilers, each
# unit by one then the other within a second (radlink embeds __TIME__), and the objects compared byte for byte.
set -uo pipefail
. "$(dirname "$0")/common.sh"
D=$W/objects
mkdir -p $D
A=$W/$1/build/compiler
B=$W/$2/build/compiler
snapshot before
same=0; differ=0
for g in "" -g; do
    for t in a b; do
        C=$A; [ $t = b ] && C=$B
        if [ -n "$g" ]; then $C -c --tape -g $SQLFLAGS $SQLITE/sqlite3.c -o $D/sqlite3$g.$t.o; else $C -c $SQLFLAGS $SQLITE/sqlite3.c -o $D/sqlite3$g.$t.o; fi
    done
    readelf -p .comment $D/sqlite3$g.a.o | grep -q 'buster tape' || echo "sqlite3$g: not the tape path's"
    if cmp -s $D/sqlite3$g.a.o $D/sqlite3$g.b.o; then same=$((same + 1)); echo "sqlite3$g same $(stat -c %s $D/sqlite3$g.a.o)"; else differ=$((differ + 1)); echo "sqlite3$g DIFFERS"; fi
    for u in metagen raddbg_server radbin radlink raddbg assets; do
        $RAD/compile.sh $A $u $D/$u$g.a.o $g > /dev/null 2>&1 || echo "$u$g: A failed"
        $RAD/compile.sh $B $u $D/$u$g.b.o $g > /dev/null 2>&1 || echo "$u$g: B failed"
        if cmp -s $D/$u$g.a.o $D/$u$g.b.o; then same=$((same + 1)); echo "$u$g same $(stat -c %s $D/$u$g.a.o)"; else differ=$((differ + 1)); echo "$u$g DIFFERS"; fi
    done
done
snapshot after
echo "same $same differ $differ"
