int f(int **v, const int **w)
{
    if (w != v)
    {
        return 1;
    }
    return 0;
}
int g(char **v, const char **w)
{
    while (w < v)
    {
        w++;
    }
    return 0;
}
