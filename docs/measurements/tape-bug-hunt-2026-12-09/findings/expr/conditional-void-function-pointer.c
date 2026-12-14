typedef void Fn(void);
void *f(void *p, Fn *c, int q)
{
    return q ? p : c;
}
