void nr(void) __attribute__((noreturn));
extern int gi;
extern char gc;
void f(void)
{
    nr();
    gi + 1;
}
void g(void)
{
    __builtin_abort();
    gc = 300;
}
void h(void)
{
    nr();
    gi = gi << 40;
}
