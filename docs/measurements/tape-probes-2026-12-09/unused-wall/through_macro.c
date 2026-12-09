#define UNUSED __attribute__((unused))
int f(int x)
{
    UNUSED int v = x;
    return x;
}
