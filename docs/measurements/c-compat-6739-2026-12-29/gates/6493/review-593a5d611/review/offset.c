struct Record { int a[3]; };
unsigned f(void)
{
    return __builtin_offsetof(struct Record, a[sizeof(void)]);
}
