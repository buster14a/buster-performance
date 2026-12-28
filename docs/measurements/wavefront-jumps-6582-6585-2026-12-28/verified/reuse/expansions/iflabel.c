static inline __attribute__((always_inline)) int g(int n) { if (n) lab: n++; return n; }
int f(int k) { lab: ; int tmp=g(k); return tmp; }
int main(void) { return f(4)!=5; }
