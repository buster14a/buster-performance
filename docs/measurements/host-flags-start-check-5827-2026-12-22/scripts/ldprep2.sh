#!/usr/bin/env bash
# ldprep.sh: buster-ld's inputs with the pinned clang: a trivial program, SQLite's shell at -O2 -g, 200 generated units of 60
# functions at -O1 -g, and the RAD Debugger's raddbg unit at -O0 -g. Then each link's command line (clang -###'s).
set -euo pipefail
. "$HOME/buster-fast-bench/5827-claude/scripts/corp.sh"
I="$ROOT/ldin"; mkdir -p "$I/synth"; cd "$I"
echo 'int main(void) { return 0; }' > hello.c
python3 - <<'P'
import random
random.seed(5827)
for u in range(200):
    with open('synth/u%d.c'%u,'w') as f:
        f.write('#include <stdio.h>\n#include <string.h>\nstruct S%d { int a; long b; char c[%d]; struct S%d *n; };\n'%(u,u%13+3,u))
        for k in range(60):
            t=random.randrange(200); g=random.randrange(60)
            if t==u: f.write('long f%d_%d(void *v, long x) { struct S%d *s = v; return s->b * x + %d; }\n'%(u,k,u,k))
            else: f.write('extern long f%d_%d(void *v, long x);\nlong f%d_%d(void *v, long x) { static const char m[] = "unit %d function %d value"; struct S%d *s = v; if (x <= 0) return (long)strlen(m) + s->a; s->b += x * %d; return s->b + f%d_%d(v, x - %d); }\n'%(t,g,u,k,u,k,u,random.randrange(1000),t,g,random.randrange(1,9)))
with open('synth/main.c','w') as f: f.write('#include <stdio.h>\nextern long f0_0(void *s, long x);\nint main(void) { char b[256] = {0}; printf("%ld\\n", f0_0(b, 40)); return 0; }\n')
P
"$CLANG" -O2 -c hello.c -o hello.o
"$CLANG" -O2 -g -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION -c "$CORP/sqlite/sqlite3.c" -o sqlite3.o &
"$CLANG" -O2 -g -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION -I"$CORP/sqlite" -c "$CORP/sqlite/shell.c" -o shell.o &
( cd "$IN/raddebugger"; mkdir -p build local; cd build; "$CLANG" -g -O0 -w -mcx16 -I../src -I../local -DBUILD_DEBUG=1 -D_GNU_SOURCE -D_USE_MATH_DEFINES -Dstrdup=_strdup -Dgnu_printf=printf -DLNX_WM_ICON=1 '-DBUILD_GIT_HASH="5b0d5f6"' -DBUILD_GIT_HASH_FULL=5b0d5f67a46af5fffa52322e95a116dabf393103 -I/usr/include/freetype2 -I/usr/include/libpng16 -c ../src/raddbg/raddbg_main.c -o "$I/raddbg.o" ) &
ls synth/*.c | xargs -P 8 -n 8 bash -c 'for f; do "$0" -O1 -g -w -c "$f" -o "${f%.c}.o"; done' "$CLANG"
wait
RADL=(); for f in ../inputs/raddebugger/src/third_party/blake3/*_unix.S; do o="$I/$(basename "${f%.S}").o"; "$CLANG" -c "$f" -o "$o"; RADL+=("$o"); done
line() { n=$1; shift; "$CLANG" -### "$@" -o OUT 2>&1 | tail -1 > "$n.cmd"; }
line hello -static hello.o; line sqlite -static shell.o sqlite3.o -lm; line synth -no-pie synth/*.o
line raddbg -no-pie raddbg.o "${RADL[@]}" -lm -lpthread -ldl -lrt -lX11 -lXext -lXfixes -lXrandr -lGL -lEGL -lfreetype
ls -la *.o | awk '{print $5,$9}'; cat synth/*.o | wc -c
