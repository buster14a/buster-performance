static inline __attribute__((always_inline)) int g(int n) { int a[n]; a[0]=n; return a[0]; }
int f(int k) { int c=0; lab: ; int a[2]={k}; c+=g(a[0]); if (--k>0) goto lab; return c; }
int main(void) { return f(4)!=10; }
