extern int n;
int ga[1 ? 2 : n];
int gb[1 + (0 && n)];
int gc[(long)(char *)1];
int f(int x)
{
    static int s[1 ? 2 : n];
    return s[0] + x;
}
