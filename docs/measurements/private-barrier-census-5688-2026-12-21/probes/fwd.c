void ext(void);
int gv;
int a_call(int n)       /* tier-only, call between, same block */
{
    int arr[4];
    arr[1] = n;
    ext();
    return arr[1];
}
int b_foreign(int* p, int n)  /* tier-only, foreign store between */
{
    int arr[4];
    arr[2] = n;
    *p = 7;
    return arr[2];
}
int c_plan(int n)       /* plan as written: nothing between */
{
    int arr[4];
    arr[3] = n;
    return arr[3];
}
int d_cross(int n, int c)  /* tier-only across blocks */
{
    int arr[4];
    arr[0] = n;
    if (c)
        ext();
    return arr[0];
}
void e_dead(int n)       /* dead store to private object */
{
    int arr[4];
    arr[0] = n;
    ext();
}
int f_esc(int n)        /* escaping: passed to a call */
{
    int arr[4];
    arr[0] = n;
    ext();
    void use(int*);
    use(arr);
    return arr[0];
}
