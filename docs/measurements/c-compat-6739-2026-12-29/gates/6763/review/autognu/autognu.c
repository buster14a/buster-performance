/* Only GNU23 uses statement expressions. */
int main(void)
{
#if BUSTER_CASE == 1
    volatile int n = 3;
    int k = 0;
    auto x = ({ int a[++k + n]; (int)sizeof(a); });
    return k != 1 || x != 4 * (int)sizeof(int);
#elif BUSTER_CASE == 2
    int a = sizeof(({ auto y = 3L; y; }));
    int b = 1, (c) = sizeof(c);
    return a != sizeof(long) || b != 1 || c != sizeof(int);
#elif BUSTER_CASE == 3
    int a = sizeof(({ auto y = 3L; y; }));
    int b = 1, c[2] = { sizeof(c), 0 };
    return a != sizeof(long) || b != 1 || c[0] != 2 * sizeof(int);
#elif BUSTER_CASE == 4
    auto x = ({ for (int x = 0; x < 3; x++) {} 1L; });
    return x != 1 || sizeof(x) != sizeof(long);
#elif BUSTER_CASE == 5
    auto x = ({ typedef int T; T x = 1; x; });
    return x != 1 || sizeof(x) != sizeof(int);
#else
#error case
#endif
}
