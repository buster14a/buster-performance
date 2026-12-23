// The other half of many.c: shares a few of its inline functions, by address too.
#include <cstdio>
inline int many_0() { return 0; }
inline int many_69999() { return 69999; }
int many_64000();
int many_65535();
int many_65536();
long many_sum();
extern int (*const other_address)();
int (*const mine[])() = { many_0, many_69999 };
int main()
{
    long want = 0;
    for (long i = 0; i < 70000; i += 1000)
    {
        want += 2 * i;
    }
    const bool ok = mine[0]() == 0 && mine[1]() == 69999 && many_64000() == 64000 && many_65535() == 65535 && many_65536() == 65536 && many_sum() == want;
    printf("many: %s\n", ok ? "ok" : "WRONG");
    return !ok;
}
