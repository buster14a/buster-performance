void use(char *p, int *q);
int after_array(int n)
{
    char buf[4096];
    int x = n;
    int y = n + 1;
    use(buf, &x);
    return x + y;
}
int before_array(int n)
{
    int x = n;
    int y = n + 1;
    char buf[4096];
    use(buf, &x);
    return x + y;
}
