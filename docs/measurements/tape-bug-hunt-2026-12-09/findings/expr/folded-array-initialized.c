extern int n;
int f(int x)
{
    int s[1 ? 2 : n] = { 1 };
    return s[0] + x;
}
