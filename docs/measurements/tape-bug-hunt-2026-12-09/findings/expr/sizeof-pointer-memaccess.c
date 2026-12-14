#include <string.h>
struct S { char *p; };
void f(struct S *s)
{
    memset(s->p, 0, sizeof(s->p));
}
void g(struct S s)
{
    memset(&s, 0, sizeof(&s));
}
void h(char *a, char *b)
{
    __builtin_memcpy(a, b, sizeof(a));
}
