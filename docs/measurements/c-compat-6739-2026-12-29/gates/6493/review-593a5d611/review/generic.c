unsigned f(void)
{
    return _Generic(0, int: 0u, default: (unsigned)sizeof(void));
}
