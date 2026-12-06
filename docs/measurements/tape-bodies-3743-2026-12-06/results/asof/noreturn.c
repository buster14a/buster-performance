void f(int);
int g(int x) { if (x) { f(x); } return x + 1; }
void f(int) __attribute__((noreturn));
int h(int x) { f(x); }
