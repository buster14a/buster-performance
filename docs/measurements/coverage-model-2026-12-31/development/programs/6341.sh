# issue: 6341
# on: cc O2
# what: sizeof of a keywordless builtin call is refused as an unknown builtin
. "$LIB"
cat > a.c <<'E'
#include <stdio.h>
int f(int x) { return (int)sizeof(__builtin_popcount(x)); }
int main(void) { printf("%d\n", f(3)); return 0; }
E
same a.c
