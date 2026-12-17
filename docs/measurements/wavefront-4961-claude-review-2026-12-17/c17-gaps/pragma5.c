int f(int x)
{
    _Pragma("GCC diagnostic push")
    int y = x + 1;
    _Pragma("GCC diagnostic pop")
    return y;
}
