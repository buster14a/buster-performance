int printf(const char *, ...);
int leaf(int x){ return x + 1; }
int mid(int x){ return leaf(x) * 2; }
int main(void){ printf("%d\n", mid(3)); return 0; }
