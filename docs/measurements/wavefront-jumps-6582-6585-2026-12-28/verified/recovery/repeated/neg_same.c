int id(int);
int f(int n) {
    return id(n)+({
        goto x;
        x: x: n;
    });
}
