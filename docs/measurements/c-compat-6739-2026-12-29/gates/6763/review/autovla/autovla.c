/* C23 inferred declarations. Return a failing value rather than relying on diagnostics. */
#if BUSTER_CASE >= 1 && BUSTER_CASE <= 5
static int test(int n)
{
    int k = 0;
#if BUSTER_CASE == 1
    auto p = (int (*)[++k + n])0;
    (void)p;
    return k != 1;
#elif BUSTER_CASE == 2
    auto x = 0 && (int (*)[++k + n])0;
    return k != 0 || x != 0;
#elif BUSTER_CASE == 3
    auto p = 0 ? (int (*)[++k + n])0 : (int (*)[n])0;
    return k != 0 || p != 0;
#elif BUSTER_CASE == 4
    auto x = 1 || (int (*)[++k + n])0;
    return k != 0 || x != 1;
#else
    int a[n];
    auto p = (int (*)[n])&a;
    n += 1;
    return sizeof(*p) != sizeof(a) || sizeof(*p) != 3 * sizeof(int);
#endif
}
int main(void)
{
    volatile int n = 3;
    return test(n);
}
#elif BUSTER_CASE == 6
int main(void)
{
    auto y = sizeof(int (*)(_Atomic(int) y));
    return y != sizeof(int (*)(int));
}
#elif BUSTER_CASE == 7
int main(void)
{
    auto y = sizeof(int (*)(typeof(int) y));
    return y != sizeof(int (*)(int));
}
#elif BUSTER_CASE == 8
int main(void)
{
    auto y = sizeof(int (*)(int __attribute__((unused)) y));
    return y != sizeof(int (*)(int));
}
#elif BUSTER_CASE == 9
static void store(int *p) { *p = 6; }
auto fp = store;
int main(void)
{
    int k = 0;
    volatile int ok = 1;
    ok ? fp(&k) : (void)0;
    return k != 6;
}
#elif BUSTER_CASE == 10
volatile int value = 5;
volatile int *p = &value;
auto pp = &p;
int main(void)
{
    **pp = 6;
    return value != 6 || !_Generic(pp, volatile int **: 1, default: 0);
}
#elif BUSTER_CASE == 11
volatile int mat[2][3] = { { 1, 2, 3 }, { 4, 5, 6 } };
auto pm = mat;
int main(void)
{
    return pm[1][2] != 6 || !_Generic(pm, volatile int (*)[3]: 1, default: 0);
}
#elif BUSTER_CASE == 12
static void store(int *p) { *p = 6; }
volatile auto fp = store;
int main(void)
{
    int k = 0;
    fp(&k);
    return k != 6;
}
#else
#error case
#endif
