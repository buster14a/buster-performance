int f(int p)
{
    typedef int T; int T = 1;
    enum { A }; int A = 2;
    int v; typedef int v;
    static int s; static long s;
    enum { p };
    return T + A;
}
