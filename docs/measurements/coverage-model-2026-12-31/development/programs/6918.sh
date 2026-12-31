# issue: 6918
# on: cc O2
# what: a range designator followed by another struct initializer loses earlier elements and copies the wrong one
. "$LIB"
cat > a.c <<'E'
#include <stdio.h>
struct F { int n; char c[]; };
struct F g[] = { [0 ... 2] = { 3 }, { 3 } };
int main(void) {
    static struct F ls[] = { [0 ... 2] = { 3 }, { 3 } };
    static _Thread_local struct F lt[] = { [0 ... 2] = { 3 }, { 3 } };
    printf("g=%d %d %d %d ls=%d %d %d %d lt=%d %d %d %d\n",
        g[0].n, g[1].n, g[2].n, g[3].n,
        ls[0].n, ls[1].n, ls[2].n, ls[3].n,
        lt[0].n, lt[1].n, lt[2].n, lt[3].n);
}
E
same a.c
