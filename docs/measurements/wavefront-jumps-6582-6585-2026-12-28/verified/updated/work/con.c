int f(int k, int x)
{
    int sum = 0;
again:;
    int a[1024] = {1}, b[1024] = {x};
    sum += a[0] + b[0];
    if (--k > 0) goto again;
    return sum;
}
int main(void) { return f(4, 2) != 12; }
