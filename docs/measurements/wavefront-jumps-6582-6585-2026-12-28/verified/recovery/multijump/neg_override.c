int check(int x) {
    void *p = &&L;
    { int a[x]; if(x) goto *p;
    L: x++;
    }
L: return x;
}
int two(int x) {
    if(x) goto M;
    int (*p)[x];
M: return x;
}
int three(int x) {
    struct { unsigned field : 1; } s = { x };
    if (x) goto missing;
    return s.field;
}
