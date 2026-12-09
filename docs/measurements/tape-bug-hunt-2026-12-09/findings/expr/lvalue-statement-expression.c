struct S { int a; };
int h(int y)
{
    ({ y; }) = 9;
    return y;
}
void k(int y)
{
    int *p = &({ y; });
    (void)p;
}
void m(void)
{
    ({ struct S s = { 1 }; s; }).a = 1;
    ({ int x = 1; x; })++;
}
