# issue: 6263
# on: cc
# what: a float literal is rounded twice through double
. "$LIB"
cat > a.c <<'E'
#include <stdio.h>
#include <string.h>
static unsigned bits(float f) { unsigned u; memcpy(&u, &f, 4); return u; }
int main(void)
{
    printf("%08x %08x %08x\n", bits(0.5000000298023224f), bits(1.00000017881393432617187499f), bits(0x1.000002fffffffffffp0f));
    return 0;
}
E
same a.c
