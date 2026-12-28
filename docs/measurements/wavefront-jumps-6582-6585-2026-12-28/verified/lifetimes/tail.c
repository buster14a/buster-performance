int f(int k, int x)
{
    int sum = 0;
    int *p = 0;
    return ({
    again:;
        int a[4] = { p ? p[3] + x : 1, 0, 0, 7 };
        p = a;
        sum = 10 * sum + p[0];
        --k ? ({ goto again; 0; }) : sum;
    });
}
int main(void)
{
    return f(3, 1) != 188;
}
