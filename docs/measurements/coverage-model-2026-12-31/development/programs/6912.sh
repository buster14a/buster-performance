# issue: 6912
# on: cc O2
# what: a unbraced union initializer starts with unnamed bit-fields does not swallow later members
. "$LIB"
cat > a.c <<'E'
#include <stdio.h>
union Reg { unsigned raw; struct { unsigned : 4; unsigned mode : 3; unsigned : 9; unsigned rate : 4; }; };
struct Dev { union Reg r; int next; int last; };
struct Dev d = { 5, 7, 9 };
int main(void) { printf("%u %d %d\n", d.r.raw, d.next, d.last); return 0; }
E
same a.c
