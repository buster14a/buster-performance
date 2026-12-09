void g(void);
void f(int c)
{
    while (c);
        g();
}
void h(int c)
{
    for (; c;); g();
}
