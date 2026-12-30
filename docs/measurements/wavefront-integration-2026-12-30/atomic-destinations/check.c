extern _Atomic(__int128) a;
extern _Atomic(long double) b;
extern _Atomic(long) c;
void f(void);
void g(void);
int h(void);
int main(void)
{
    a = (((__int128)5) << 64) - 1;
    b = 1.5L;
    c = 7;
    f();
    g();
    int ok = h();
    return !(a == ((__int128)5 << 64) && b == 2.5L && c == 10 && ok);
}
