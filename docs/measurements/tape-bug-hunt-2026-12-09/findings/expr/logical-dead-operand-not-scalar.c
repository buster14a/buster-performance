struct S { int a; };
void v(void);
int f(struct S s)
{
    return 1 || s;
}
int g(void)
{
    return 0 && v();
}
