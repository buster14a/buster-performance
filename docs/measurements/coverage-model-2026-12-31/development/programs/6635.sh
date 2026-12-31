# issue: 6635
# on: cc
# what: a macro's hide set wrongly suppresses a call formed by rescanning its own expansion
. "$LIB"
cat > a.c <<'E'
#include <stdio.h>
int F(int n) { return n + 1000; }
int G(int n) { return n * 10; }
#define ID(x) x
#define ARGS (2)
#define F(n) G ARGS
#define G(a) (a + F(0))
int f(void) { return ID(F(1)); }
int main(void) { printf("%d\n", f()); return 0; }
E
same a.c
