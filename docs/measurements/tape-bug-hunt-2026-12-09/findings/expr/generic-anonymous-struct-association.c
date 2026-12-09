int f(int x)
{
    return _Generic(x, struct { int a; }: 1, default: 3);
}
