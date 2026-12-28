static int g;
static void clean(int *v) { g = 10 * g + *v; }
int f(int k, int n) {
    k += ({ int a[n]; if(!k) goto out; 0; });
    L: k--;
    {
        int b __attribute__((cleanup(clean))) = 3;
        if (k) goto L;
    }
out: return g;
}
int main(void) { return f(2, 1) != 33; }
