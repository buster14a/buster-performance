# issue: 6626
# on: ld
# what: in a -no-pie executable a library function reached directly and through the GOT has two addresses
. "$LIB"
cat > a.c <<'E'
#include <stdio.h>
#include <stdlib.h>
void (*other(void))(void*);
int main(void) { void (*own)(void*) = free; printf("%d\n", own == other()); return 0; }
E
cat > b.c <<'E'
#include <stdlib.h>
void (*other(void))(void*) { return free; }
E
$CLANG -O1 -fno-pie -c a.c -o a.o || unsure "clang can't compile a.c"
$CLANG -O1 -fPIC -c b.c -o b.o || unsure "clang can't compile b.c"
limited $CLANG -no-pie --ld-path="$LD" a.o b.o -o a > link.log 2>&1
st=$?
[ $st -eq 0 ] || wrong "link failed with status $st: $(head -1 link.log)"
limited ./a > run.out 2>&1
st=$?
[ $st -eq 0 ] || wrong "program exited with status $st"
out=$(cat run.out)
[ "$out" = "1" ] || wrong "equal function pointers printed $out instead of 1"
right "equal function pointers print 1"
