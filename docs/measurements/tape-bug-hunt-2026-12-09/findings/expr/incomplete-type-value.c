struct I;
extern struct I gi;
void f(struct I *p)
{
    (void)*p;
}
void g(void)
{
    (void)gi;
}
