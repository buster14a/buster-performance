int f(int n)
{
    int i = 0;
    typedef int (*P)[n + i++] __attribute__((aligned(64)));
    P a = 0;
    typeof_unqual(a) b = 0;
    typeof_unqual((int (* __attribute__((aligned(64))))[n + i++]){0}) p = 0;
    return i == 2 && sizeof(*b) == n*sizeof(int) && sizeof(*p) == (n+1)*sizeof(int) && __alignof__(b) == 64;
}
