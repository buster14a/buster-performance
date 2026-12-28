int f(int k) {
    goto out;
    int a[k];
out: return a[0];
}
int g(int x) {
    goto lost;
    int a[x];
    return 0;
}
int h(int x) {
    goto there;
    int z[x];
there: return 0;
}
