# issue: 6260
# on: cc
# what: if on a 52-bit bit-field tests only its low 32 bits
. "$LIB"
cat > a.c <<'E'
#include <stdio.h>

struct S { unsigned long low : 12; unsigned long pages : 52; };

__attribute__((noinline)) int used(struct S* s)
{
    if (s->pages)
    {
        return 1;
    }
    return 0;
}

int main(void)
{
    struct S s = { 0, 1ul << 40 };
    printf("%d\n", used(&s));
    return 0;
}
E
same a.c
