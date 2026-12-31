# issue: 6326
# on: cc O2
# what: in a batch, stringizing a header's 64-bit integer constants loses their source spelling
. "$LIB"
cat > h.h <<'E'
#define B 10000000000
#define X 0xffffffffffLL
#define S1(x) #x
#define S(x) S1(x)
E
cat > b1.c <<'E'
#include "h.h"
#include <stdio.h>
const char *s1 = S(B) "|" S(X);
E
cat > b2.c <<'E'
#include "h.h"
#include <stdio.h>
const char *s2 = S(B) "|" S(X);
E
cat > b3.c <<'E'
#include "h.h"
#include <stdio.h>
const char *s3 = S(B) "|" S(X);
E
$CLANG -O0 -w -c b3.c -o ref_clang.o || unsure "clang cannot compile b3.c"
$GCC -O0 -w -c b3.c -o ref_gcc.o || unsure "gcc cannot compile b3.c"
expected='10000000000|0xffffffffffLL'
if ! LC_ALL=C grep -a -F -q "$expected" ref_clang.o || ! LC_ALL=C grep -a -F -q "$expected" ref_gcc.o; then
    unsure "reference objects do not contain $expected"
fi
if ! limited $T -c b1.c b2.c b3.c > ours.log 2>&1; then
    wrong "batch compile failed: $(head -1 ours.log | cut -c1-120)"
fi
[ -s b3.o ] || wrong "no b3.o"
if LC_ALL=C grep -a -F -q "$expected" b3.o; then
    right "b3.o spells the constants as written"
fi
wrong "b3.o does not contain $expected"
