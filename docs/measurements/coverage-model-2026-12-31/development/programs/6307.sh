# issue: 6307
# on: cc O2
# what: a braced range initializer keeps old union notes of all but its last element
. "$LIB"
cat > a.c <<'E'
#include <stdio.h>
struct U { int k; union { struct { int a, b; }; struct { struct { int c; } q; int d; }; }; };
struct U v[2] = { [0].d = 1, [0 ... 1] = { 7, 8, 9 }, [0].a = 3 };
int main(void) {
    printf("%d %d %d\n", v[0].k, v[0].a, v[0].d);
    return 0;
}
E
same a.c
