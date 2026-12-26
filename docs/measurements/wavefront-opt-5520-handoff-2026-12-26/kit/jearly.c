int printf(const char*, ...);
static int run(int which, int delta);
int get(int q) { int a = run(q & 3, 5); return a + 10*run(0, 3); }
struct Store { void *p; long n; void *q; };
static int run(int which, int delta)
{
    static void *t[4] = { [2] = &&bad, [1] = &&b, [0] = &&a, [3] = 0, [2] = &&both };
    static struct Store s = { .p = &&a, .n = 8, .q = &&b };
    static void *extra = &&both;
    int x = 20;
    if (which == 3) { t[0] = s.q; goto both; }
    x += delta;
    if (which == 0 && t[0] != s.p) goto *extra;
    goto *t[which];
b:  return 2;
a:  return 1;
bad:return 4;
both: return x;
}
int main(void)
{
    for(int k = 0; k < 12; ++k) printf("%d\n", get(k));
    return 0;
}
