int id(int);
int f(int n) {
    x: ;
    return id(n)+({ goto x; x: n; });
x: return n;
}
