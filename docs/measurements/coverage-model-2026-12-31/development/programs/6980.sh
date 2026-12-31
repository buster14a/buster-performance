# issue: 6980
# on: cc
# what: comma-paste __VA_ARGS__ expands macros inside its argument before rescanning
. "$LIB"
cat > a.c <<'E'
#include <stdio.h>
#define S_(...) #__VA_ARGS__
#define S(...) S_(__VA_ARGS__)
#define f(a, ...) f(a, 1, ## __VA_ARGS__)
#define g(a, ...) [a, ## __VA_ARGS__]
const char t1[] = S(f(x, f(y)));
const char t2[] = S(g(z, g(1, 2)));
int main(void) { printf("%s\n%s\n", t1, t2); return 0; }
E
same a.c
