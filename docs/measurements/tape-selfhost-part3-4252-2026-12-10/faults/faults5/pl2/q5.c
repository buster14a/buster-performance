typedef int F(int);
const F foo;
int run(int x) { return foo(x); }
