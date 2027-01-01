#!/bin/bash
# packs what the two compiles read into root/, so that they run from any place; checks the objects
. ~/wf-exp/design/w/args.sh
R=$PWD/root; rm -rf $R; mkdir -p $R
cat d.out | tr " \\" "\n\n" | grep "^/" | sort -u > dep.list
grep raddebugger w/../deps.txt dep.list 2>/dev/null | sed 's/^[^:]*://' | sort -u > dep2
cat dep.list dep2 | sort -u | while read f; do [ -f "$f" ] && mkdir -p "$R$(dirname $f)" && cp -L "$f" "$R$f"; done
mkdir -p $R/sq; cp $SQ/sqlite3.c $R/sq/; cp cc $R/cc
cat > $R/args.sh <<A
IN=$IN; CLANG_RES=$CLANG_RES; RT=\$(cd \$(dirname \${BASH_SOURCE[0]}) && pwd)
args_for() { case \$1 in
sqlite3) ARGS=(-O0 -c -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION \$RT/sq/sqlite3.c -o "\$2") ;;
raddbg|lnk) local f=raddbg/raddbg_main.c; [ \$1 = lnk ] && f=linker/lnk.c; ARGS=(-c -w -O0 -mcx16 -DBUILD_DEBUG=1 -D_GNU_SOURCE -D_USE_MATH_DEFINES -Dstrdup=_strdup -Dgnu_printf=printf -DLNX_WM_ICON=1 '-DBUILD_GIT_HASH="5b0d5f6"' -DBUILD_GIT_HASH_FULL=5b0d5f67a46af5fffa52322e95a116dabf393103 -nostdinc -I\$RT\$IN/raddebugger/src -I\$RT/usr/include/freetype2 -I\$RT/usr/include/libpng16 -isystem \$RT\$CLANG_RES/include -isystem \$RT/usr/include/x86_64-linux-gnu -isystem \$RT/usr/include \$RT\$IN/raddebugger/src/\$f -o "\$2") ;;
esac; }
A
