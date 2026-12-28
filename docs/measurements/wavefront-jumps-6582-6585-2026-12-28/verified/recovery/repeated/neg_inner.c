int id(int);
int f(int n) {
    return id(n)+({
        int k=id(1)+({ goto x; x: 2; });
        x: k;
    });
}
