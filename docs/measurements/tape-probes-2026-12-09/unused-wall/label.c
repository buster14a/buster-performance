int f(int x)
{
    goto done;
done: __attribute__((unused));
    return x;
}
