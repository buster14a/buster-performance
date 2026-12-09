int x; int *p = &++x;
int f(int a, int b) { (a = b) = 7; return a; }
int g(int a) { ++a = 5; return a; }
int h(int y) { ({ y; }) = 9; return y; }
int main(void) { return f(1, 2) * 100 + g(1) * 10 + h(3) + (p == &x) * 1000 + x * 10000; }
