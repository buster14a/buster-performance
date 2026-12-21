void take(int* p);
int f(int n)
{
    int s = 0;
    if (n > 0)
    {
        int x = n;
        take(&x);
        s += x;
    }
    else
    {
        int x = n * 3;
        for (int i = 0; i < n; i++)
            x += i;
        s += x;
    }
    return s;
}
int g(int n)
{
    int s = 0;
    {
        int y = n * 3;
        for (int i = 0; i < n; i++)
            y += i;
        s += y;
    }
    return s;
}
