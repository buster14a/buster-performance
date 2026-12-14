int f(int c)
{
    return __builtin_isalpha(c) + __builtin_toupper(c);
}
long g(const char *s)
{
    return __builtin_strtol(s, 0, 10);
}
