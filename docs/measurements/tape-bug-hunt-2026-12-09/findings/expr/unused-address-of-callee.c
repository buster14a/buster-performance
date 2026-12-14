int p(int) __attribute__((pure));
int g(void) __attribute__((warn_unused_result));
void f(void)
{
    (&g)();
}
void h(void)
{
    (&p)(1);
}
