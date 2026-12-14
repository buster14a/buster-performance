float f(float x)
{
    return x + 16777217;
}
void g(float *x)
{
    *x += 16777217;
}
int h(double d)
{
    return d < 9007199254740993;
}
int k(float x)
{
    if (x != 2147483647)
    {
        return 1;
    }
    return 0;
}
