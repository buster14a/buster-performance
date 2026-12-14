typedef void (*NR)(void) __attribute__((noreturn));
typedef void (*FP)(void);
void g(NR);
NR f(FP v)
{
    NR x = v;
    g(v);
    x = v;
    return v;
}
