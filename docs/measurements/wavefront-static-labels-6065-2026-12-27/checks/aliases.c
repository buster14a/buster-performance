int printf(const char *,...);
static int noinline_run(int n);
static int early(int n)
{
    return noinline_run(n);
}
struct __attribute__((packed)) Entry { char tag; void* ptr; unsigned short marker; };
static int noinline_run(int n)
{
    static struct Entry jump[] = { [1] = { 'x', &&x, 22 }, [4] = { .ptr=&&bad, .ptr=&&y, .marker=33 } };
    static void *t[2][2] = { { (void*)(long)&&x, 0 }, { [1] = &&z, [0] = &&y } };
    static unsigned long q = (unsigned long)&&x;
    static void *zero[3] = { [2]=&&bad, [2]=0 };
    if (jump[4].ptr != &&y || jump[1].ptr != &&x || zero[2] || (void*)q != t[0][0]) return -1;
    if (n==3) goto *jump[4].ptr;
    if (n==4) goto *jump[1].ptr;
    if (n==5) goto *(void*)q;
    if (n==6) goto x;
    goto *t[n>0][n==2];
bad: return -2;
x: return jump[1].marker + n;
y: return jump[4].marker + n;
z: return n + 4;
}
int main(void)
{
    for (int i=0; i!=7; ++i) printf("%d\n",early(i));
    return 0;
}
