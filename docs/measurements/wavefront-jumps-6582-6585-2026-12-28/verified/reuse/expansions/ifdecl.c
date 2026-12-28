static inline __attribute__((always_inline)) int g(int n) { if(n) lab: n++; return n; }
int f(int k) { lab: ; int a[k]; a[0]=g(k); return a[0]; }
int main(void) { return f(4)!=5; }
