# issue: 6261
# on: cc
# what: a pointer passed for a transparent union parameter is not dereferenced
. "$LIB"
cat > a.c <<'E'
#include <stdio.h>
struct a { long x; };
typedef union { struct a* p; void* v; } arg __attribute__((transparent_union));
int take(arg u);
int f(struct a* p) { return take(p); }
int take(arg u) { return u.p != 0; }
int main(void) { struct a x = { 0 }; printf("%d\n", f(&x)); return 0; }
E
same a.c
