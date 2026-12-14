int g(void) __attribute__((warn_unused_result));
void f(int c)
{
    c ? g() : 0;
}
void h(int c)
{
    c ? 0 : g();
}
void k(int c)
{
    c && g();
}
void m(int c)
{
    c || g();
}
