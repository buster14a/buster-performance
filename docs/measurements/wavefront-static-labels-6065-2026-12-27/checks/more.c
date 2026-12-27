int printf(const char *, ...);
static int global = 51;
int before(int a)
{
    if (a == 2) goto here;
    if (a < 0) return 34;
here:;
    static void *t[4] = { [3] = &&bad, [3] = &&end, [0] = &&here, [1] = &global };
    if (t[1] != &global || t[2] || t[0] != &&here || t[3] != &&end) return -1;
    goto *t[3];
bad: return -2;
end: return 23;
}
int complex_init(int i)
{
    static int n = 333;
    static struct {
        void *first;
        void *end;
        int *data;
        const char *name;
    } p[] = {
        { &&start, &&end, &n, "test" },
        [3] = { &&end, &&end, &global, "abc" },
        [2] = { .data = &global, .first = 0, .end = &&end }
    };
    static void *t[] = { [4 ... 6] = &&end, [1] = &&start, [3] = &&end, [0] = &&start, [2] = &&start, [5] = 0 };
    if (p[3].data != &global || *p[0].data != 333 || p[0].name[2] != 's' || p[2].first || p[1].first || t[5] != 0) return -3;
    if (i == 6) goto *p[0].first;
    if (i == 5) goto *p[2].end;
    goto *t[i];
start: return i + 10;
end: return i + 40;
}
int main(void)
{
    printf("%d %d %d\n", before(0), before(-1), before(2));
    for (int i=0; i<7; ++i) printf("%d ",complex_init(i));
    printf("\n");
    return 0;
}
