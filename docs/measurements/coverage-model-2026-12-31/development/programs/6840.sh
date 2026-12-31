# issue: 6840
# on: cc O2
# what: compiling two units in one run replays a header with another unit's macro state
. "$LIB"
mkdir -p u/sub
cat > u/h0.h <<'E'
#ifndef G0
#define G0
#define F(b) x+y
#endif
E
cat > u/sub/h1.h <<'E'
#undef F
#include <h0.h>
#ifndef F
#define F(a) 7
#endif
#include <h0.h>
E
cat > t0.c <<'E'
#include <h0.h>
#include "u/sub/h1.h"
int v0;
E
cat > t1.c <<'E'
#include <sub/h1.h>
int x = 1, y = 2;
int v1(void) { return F(1); }
E
cat > main.c <<'E'
#include <stdio.h>
int v1(void);
int main(void) { printf("%d\n", v1()); return 0; }
E
limited $T -Iu -c t0.c t1.c > batch.log 2>&1 || wrong "batch compile failed: $(head -1 batch.log)"
[ -s t0.o ] && [ -s t1.o ] || wrong "batch compile did not make both objects"
$CLANG -O0 -w -c main.c -o main.o > main.log 2>&1 || unsure "clang can't build driver: $(head -1 main.log)"
$CLANG main.o t0.o t1.o -o prog >> main.log 2>&1 || wrong "link failed: $(head -1 main.log)"
answer prog
printf '3\nstatus 0\n' > expected
cmp -s prog.out expected || wrong "$(tr '\n' ' ' < prog.out | cut -c1-120) instead of 3"
right "prints 3"
